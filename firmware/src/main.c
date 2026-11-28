/*
 * Wires the hardware layer to the pure core. Capacitance and moisture are only
 * reported when the calibration block holds real numbers.
 */
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "calibration.h"
#include "core.h"
#include "csv_line.h"
#include "hal.h"
#include "ui_screen.h"
#ifdef CONFIG_OSC_SIM
#include "sim_profile.h"
#endif

LOG_MODULE_REGISTER(app, LOG_LEVEL_INF);

#define NS_PER_SECOND 1.0e9f

BUILD_ASSERT(UI_ROWS <= HAL_DISPLAY_MAX_ROWS, "the LCD must hold every screen row");

typedef struct {
	core_avg_t probe_period_ns;
	core_avg_t ref_period_ns;
} app_state_t;

static void log_report(const ui_report_t *report, float probe_ns, float ref_ns,
		       core_status_t cap_status)
{
	LOG_INF("probe %.1f ns (%.0f Hz), ref %.1f ns", (double)probe_ns,
		(double)report->probe_freq_hz, (double)ref_ns);
	if (report->capacitance_valid) {
		LOG_INF("capacitance %.3f pF", (double)report->capacitance_pf);
	} else {
		LOG_WRN("capacitance: NOT CALIBRATED (status %d)", cap_status);
	}
	if (report->eps_r_valid) {
		LOG_INF("eps_r %.3f", (double)report->eps_r);
	}
	if (report->moisture_valid) {
		LOG_INF("moisture %.2f %% (source: %s)", (double)report->moisture_pct,
			CAL_MOISTURE.source);
	} else {
		LOG_WRN("moisture: NOT CALIBRATED (no calibration source)");
	}
}

static void show_screen(const ui_report_t *report)
{
	ui_screen_t screen;
	const char *lines[UI_ROWS];
	/* Absent display (0 columns): the HAL logs the rows, use the widest layout. */
	const uint8_t cols = hal_display_columns();
	const ui_layout_t *layout = ui_layout_for_columns(cols != 0U ? cols : UI_COLS);
	int rc = 0;
	ui_status_t ui_status = UI_ERR_ARG;

	if (layout != NULL) {
		ui_status = ui_screen_render_layout(report, layout, &screen);
	}

	if (ui_status != UI_OK) {
		LOG_ERR("screen render failed (%d)", ui_status);
		return;
	}
	for (uint8_t row = 0U; row < UI_ROWS; row++) {
		lines[row] = screen.rows[row];
	}
	rc = hal_display_show(lines, (uint8_t)UI_ROWS);
	/* -ENODEV: no display, the HAL already sent the lines to the log. */
	if (rc != 0 && rc != -ENODEV) {
		LOG_WRN("display update failed (%d)", rc);
	}
}

/* One raw measurement as a CSV line for the calibration tool (see docs/calculos). */
static void log_csv(const hal_osc_sample_t *sample, float probe_ns, float ref_ns)
{
	char line[CSV_LINE_SIZE];
	const csv_row_t row = {
		.time_ms = k_uptime_get_32(),
		.probe_count = sample->probe_count,
		.ref_count = sample->ref_count,
		.gate_ns = sample->gate_ns,
		.probe_period_ns = probe_ns,
		.ref_period_ns = ref_ns,
		.probe_freq_hz = NS_PER_SECOND / probe_ns,
	};

	if (csv_format_row(&row, line, sizeof(line)) == 0) {
		LOG_INF("%s", line);
	}
}

static void log_csv_header(void)
{
	char line[CSV_LINE_SIZE];

	if (csv_header(line, sizeof(line)) == 0) {
		LOG_INF("%s", line);
	}
}

#ifdef CONFIG_OSC_SIM
typedef struct {
	uint8_t step;
	int64_t next_change_ms;
} sim_state_t;

/* Move to the next stimulus step when its time is up; the averages restart with it. */
static int sim_advance(sim_state_t *sim, app_state_t *state, int64_t now_ms)
{
	sim_step_t step;
	int rc;

	if (now_ms < sim->next_change_ms) {
		return 0;
	}
	rc = sim_step_get(sim->step, &step);
	if (rc == 0) {
		rc = hal_sim_osc_set(step.probe_hz, step.ref_hz);
	}
	if (rc != 0) {
		LOG_ERR("simulation step %u failed (%d)", sim->step, rc);
		sim->next_change_ms = now_ms + SIM_STEP_DURATION_MS;
		return rc;
	}
	if (core_avg_init(&state->probe_period_ns, CAL_AVG_WINDOW) != CORE_OK ||
	    core_avg_init(&state->ref_period_ns, CAL_AVG_WINDOW) != CORE_OK) {
		return -EINVAL;
	}
	LOG_INF("SIM,step=%u,c_equiv_pf=%.3f,probe_hz=%u,ref_hz=%u", sim->step,
		(double)step.c_equiv_pf, step.probe_hz, step.ref_hz);
	sim->step = (uint8_t)((sim->step + 1U) % SIM_STEP_COUNT);
	sim->next_change_ms = now_ms + SIM_STEP_DURATION_MS;
	return 0;
}
#endif /* CONFIG_OSC_SIM */

static void process(app_state_t *state, const hal_osc_sample_t *sample)
{
	ui_report_t report = {0};
	float probe_ns = 0.0f;
	float ref_ns = 0.0f;
	core_status_t cap_status = CORE_ERR_NO_CALIBRATION;
	core_status_t eps_status = CORE_ERR_NO_CALIBRATION;
	core_status_t moist_status = CORE_ERR_NO_CALIBRATION;

	if (core_period_ns_from_count(sample->probe_count, sample->gate_ns, &probe_ns) != CORE_OK ||
	    core_period_ns_from_count(sample->ref_count, sample->gate_ns, &ref_ns) != CORE_OK) {
		LOG_WRN("no edges counted (probe %u, ref %u): check the oscillators and the wiring",
			sample->probe_count, sample->ref_count);
		show_screen(&report);
		return;
	}
	log_csv(sample, probe_ns, ref_ns);
	core_avg_push(&state->probe_period_ns, probe_ns);
	core_avg_push(&state->ref_period_ns, ref_ns);
	probe_ns = core_avg_mean(&state->probe_period_ns);
	ref_ns = core_avg_mean(&state->ref_period_ns);

	if (CAL_REF_PERIOD_AT_CAL_NS > 0.0f) {
		if (core_normalize_period_ns(probe_ns, ref_ns, CAL_REF_PERIOD_AT_CAL_NS, &probe_ns) !=
		    CORE_OK) {
			LOG_WRN("ratiometric normalization failed: sample skipped");
			return;
		}
	}
	report.signal_present = true;
	report.probe_freq_hz = NS_PER_SECOND / probe_ns;

	cap_status = core_capacitance_pf(probe_ns, &CAL_PROBE_OSC, &report.capacitance_pf);
	if (cap_status == CORE_OK && CAL_PROBE_AIR_PF > 0.0f) {
		eps_status = core_eps_r(report.capacitance_pf, CAL_PROBE_AIR_PF,
					CAL_PROBE_PF_PER_UNIT_EPS, &report.eps_r);
	}
	if (eps_status == CORE_OK) {
		/* CORE_OK only when CAL_MOISTURE names its calibration source. */
		moist_status = core_moisture_pct(report.eps_r, &CAL_MOISTURE, &report.moisture_pct);
	}
	report.capacitance_valid = cap_status == CORE_OK;
	report.eps_r_valid = eps_status == CORE_OK;
	report.moisture_valid = moist_status == CORE_OK;

	log_report(&report, probe_ns, ref_ns, cap_status);
	show_screen(&report);
}

int main(void)
{
	app_state_t state;
	hal_osc_sample_t sample;
	int rc = hal_init();

	if (rc != 0) {
		LOG_ERR("hardware init failed (%d)", rc);
		return rc;
	}
	rc = hal_display_init();
	if (rc != 0) {
		LOG_WRN("display init failed (%d): the screen goes to the log only", rc);
	}
	if (core_avg_init(&state.probe_period_ns, CAL_AVG_WINDOW) != CORE_OK ||
	    core_avg_init(&state.ref_period_ns, CAL_AVG_WINDOW) != CORE_OK) {
		LOG_ERR("moving average init failed: check CAL_AVG_WINDOW");
		return -EINVAL;
	}

	log_csv_header();
#ifdef CONFIG_OSC_SIM
	sim_state_t sim = {0};

	LOG_INF("SIM,model,slope_ns_per_pf=%.3f,offset_ns=%.3f,SYNTHETIC",
		(double)SIM_SLOPE_NS_PER_PF, (double)SIM_OFFSET_NS);
#endif

	while (true) {
#ifdef CONFIG_OSC_SIM
		rc = sim_advance(&sim, &state, k_uptime_get());
		if (rc != 0) {
			LOG_WRN("oscillator simulation not running (%d)", rc);
		}
#endif
		rc = hal_osc_measure(CAL_GATE_US, &sample);
		if (rc == 0) {
			process(&state, &sample);
		}
		k_msleep(CAL_REPORT_PERIOD_MS);
	}
	return 0;
}
