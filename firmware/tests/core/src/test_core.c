/*
 * Host tests for the pure measurement core (no hardware, no SDK drivers).
 * Run on native_sim/native/64 with ztest.
 */
#include <math.h>
#include <zephyr/ztest.h>

#include "core.h"

#define TOL_NS 1.0e-3f
#define TOL_PF 1.0e-3f
#define TOL_EPS 1.0e-4f
#define TOL_PCT 1.0e-3f

static const core_ref_point_t ref_low = {.capacitance_pf = 10.0f, .period_ns = 1000.0f};
static const core_ref_point_t ref_high = {.capacitance_pf = 100.0f, .period_ns = 1900.0f};

ZTEST_SUITE(core_period, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(core_normalize, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(core_osc_cal, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(core_eps, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(core_moisture, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(core_average, NULL, NULL, NULL, NULL, NULL);

/* period from a gated count */
ZTEST(core_period, test_one_megahertz_in_twenty_milliseconds)
{
	float period_ns = 0.0f;

	/* 20000 counts in 20 ms = 1 MHz = 1000 ns */
	zassert_equal(core_period_ns_from_count(20000U, 20000000U, &period_ns), CORE_OK);
	zassert_within(period_ns, 1000.0f, TOL_NS);
}

ZTEST(core_period, test_zero_count_is_a_range_error)
{
	float period_ns = -1.0f;

	zassert_equal(core_period_ns_from_count(0U, 20000000U, &period_ns), CORE_ERR_RANGE);
}

ZTEST(core_period, test_null_output_is_an_argument_error)
{
	zassert_equal(core_period_ns_from_count(10U, 1000U, NULL), CORE_ERR_ARG);
}

ZTEST(core_period, test_zero_gate_is_an_argument_error)
{
	float period_ns = 0.0f;

	zassert_equal(core_period_ns_from_count(10U, 0U, &period_ns), CORE_ERR_ARG);
}

/* ratiometric normalization with the reference oscillator */
ZTEST(core_normalize, test_unchanged_reference_leaves_probe_period_untouched)
{
	float out_ns = 0.0f;

	zassert_equal(core_normalize_period_ns(1500.0f, 800.0f, 800.0f, &out_ns), CORE_OK);
	zassert_within(out_ns, 1500.0f, TOL_NS);
}

ZTEST(core_normalize, test_common_drift_is_cancelled)
{
	float out_ns = 0.0f;

	/* both oscillators slow down by 2 percent: the normalized probe period returns to 1500 ns */
	zassert_equal(core_normalize_period_ns(1500.0f * 1.02f, 800.0f * 1.02f, 800.0f, &out_ns),
		      CORE_OK);
	zassert_within(out_ns, 1500.0f, TOL_NS);
}

ZTEST(core_normalize, test_non_positive_period_is_an_argument_error)
{
	float out_ns = 0.0f;

	zassert_equal(core_normalize_period_ns(1500.0f, 0.0f, 800.0f, &out_ns), CORE_ERR_ARG);
	zassert_equal(core_normalize_period_ns(-1.0f, 800.0f, 800.0f, &out_ns), CORE_ERR_ARG);
	zassert_equal(core_normalize_period_ns(1500.0f, 800.0f, 0.0f, &out_ns), CORE_ERR_ARG);
}

/* two-point oscillator calibration: T = slope * C + offset */
ZTEST(core_osc_cal, test_two_points_give_slope_and_offset)
{
	core_osc_cal_t cal = {0};

	zassert_equal(core_osc_calibrate(&ref_low, &ref_high, &cal), CORE_OK);
	zassert_within(cal.slope_ns_per_pf, 10.0f, TOL_NS);
	zassert_within(cal.offset_ns, 900.0f, TOL_NS);
}

ZTEST(core_osc_cal, test_capacitance_is_recovered_from_period)
{
	core_osc_cal_t cal = {0};
	float c_pf = 0.0f;

	zassert_equal(core_osc_calibrate(&ref_low, &ref_high, &cal), CORE_OK);
	zassert_equal(core_capacitance_pf(1450.0f, &cal, &c_pf), CORE_OK);
	zassert_within(c_pf, 55.0f, TOL_PF);
	zassert_equal(core_capacitance_pf(ref_low.period_ns, &cal, &c_pf), CORE_OK);
	zassert_within(c_pf, ref_low.capacitance_pf, TOL_PF);
}

ZTEST(core_osc_cal, test_equal_reference_capacitors_are_rejected)
{
	core_osc_cal_t cal = {0};
	const core_ref_point_t same = {.capacitance_pf = 10.0f, .period_ns = 1200.0f};

	zassert_equal(core_osc_calibrate(&ref_low, &same, &cal), CORE_ERR_ARG);
}

ZTEST(core_osc_cal, test_period_that_falls_with_capacitance_is_rejected)
{
	core_osc_cal_t cal = {0};
	const core_ref_point_t inverted = {.capacitance_pf = 100.0f, .period_ns = 900.0f};

	zassert_equal(core_osc_calibrate(&ref_low, &inverted, &cal), CORE_ERR_RANGE);
}

ZTEST(core_osc_cal, test_uncalibrated_slope_is_rejected)
{
	const core_osc_cal_t empty = {0};
	float c_pf = 0.0f;

	zassert_equal(core_capacitance_pf(1000.0f, &empty, &c_pf), CORE_ERR_NO_CALIBRATION);
}

/* capacitance to relative permittivity (linear CPS half-space model) */
ZTEST(core_eps, test_air_capacitance_gives_unit_permittivity)
{
	float eps_r = 0.0f;

	zassert_equal(core_eps_r(10.841f, 10.841f, 0.841f, &eps_r), CORE_OK);
	zassert_within(eps_r, 1.0f, TOL_EPS);
}

ZTEST(core_eps, test_added_capacitance_scales_with_pf_per_unit_eps)
{
	float eps_r = 0.0f;

	/* 2 x 0.841 pF above air = 2 more permittivity units */
	zassert_equal(core_eps_r(10.841f + 1.682f, 10.841f, 0.841f, &eps_r), CORE_OK);
	zassert_within(eps_r, 3.0f, TOL_EPS);
}

ZTEST(core_eps, test_non_positive_pf_per_unit_eps_is_an_argument_error)
{
	float eps_r = 0.0f;

	zassert_equal(core_eps_r(11.0f, 10.0f, 0.0f, &eps_r), CORE_ERR_ARG);
}

/* permittivity to moisture: refused without a stated calibration source */
ZTEST(core_moisture, test_no_calibration_source_gives_no_moisture_value)
{
	const core_moisture_cal_t no_source = {
		.slope_pct_per_eps = 2.0f, .intercept_pct = 1.0f, .source = NULL};
	float pct = -1.0f;

	zassert_equal(core_moisture_pct(3.0f, &no_source, &pct), CORE_ERR_NO_CALIBRATION);
	zassert_within(pct, -1.0f, TOL_PCT, "output must not be written on error");
}

ZTEST(core_moisture, test_empty_source_string_is_not_a_source)
{
	const core_moisture_cal_t empty_source = {
		.slope_pct_per_eps = 2.0f, .intercept_pct = 1.0f, .source = ""};
	float pct = 0.0f;

	zassert_equal(core_moisture_pct(3.0f, &empty_source, &pct), CORE_ERR_NO_CALIBRATION);
}

ZTEST(core_moisture, test_linear_model_with_source_gives_moisture)
{
	const core_moisture_cal_t cal = {
		.slope_pct_per_eps = 2.0f, .intercept_pct = 1.0f, .source = "synthetic test fixture"};
	float pct = 0.0f;

	zassert_equal(core_moisture_pct(3.0f, &cal, &pct), CORE_OK);
	zassert_within(pct, 7.0f, TOL_PCT);
}

/* moving average over the last N measurements */
ZTEST(core_average, test_mean_of_a_partially_filled_window)
{
	core_avg_t avg;

	zassert_equal(core_avg_init(&avg, 4U), CORE_OK);
	core_avg_push(&avg, 10.0f);
	core_avg_push(&avg, 20.0f);
	zassert_within(core_avg_mean(&avg), 15.0f, TOL_NS);
}

ZTEST(core_average, test_old_samples_leave_the_window)
{
	core_avg_t avg;

	zassert_equal(core_avg_init(&avg, 2U), CORE_OK);
	core_avg_push(&avg, 100.0f);
	core_avg_push(&avg, 10.0f);
	core_avg_push(&avg, 20.0f);
	zassert_within(core_avg_mean(&avg), 15.0f, TOL_NS);
}

ZTEST(core_average, test_empty_window_has_zero_mean)
{
	core_avg_t avg;

	zassert_equal(core_avg_init(&avg, 3U), CORE_OK);
	zassert_within(core_avg_mean(&avg), 0.0f, TOL_NS);
}

ZTEST(core_average, test_window_longer_than_capacity_is_rejected)
{
	core_avg_t avg;

	zassert_equal(core_avg_init(&avg, CORE_AVG_MAX_WINDOW + 1U), CORE_ERR_ARG);
	zassert_equal(core_avg_init(&avg, 0U), CORE_ERR_ARG);
}
