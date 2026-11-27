#include "core.h"

#include <math.h>

#define CORE_MIN_REFERENCE_SPACING_PF 1.0e-6f

core_status_t core_period_ns_from_count(uint32_t count, uint32_t gate_ns, float *period_ns)
{
	if (period_ns == NULL || gate_ns == 0U) {
		return CORE_ERR_ARG;
	}
	if (count == 0U) {
		return CORE_ERR_RANGE;
	}
	*period_ns = (float)gate_ns / (float)count;
	return CORE_OK;
}

core_status_t core_normalize_period_ns(float probe_ns, float ref_ns, float ref_cal_ns,
				       float *normalized_ns)
{
	if (normalized_ns == NULL || probe_ns <= 0.0f || ref_ns <= 0.0f || ref_cal_ns <= 0.0f) {
		return CORE_ERR_ARG;
	}
	*normalized_ns = probe_ns * ref_cal_ns / ref_ns;
	return CORE_OK;
}

core_status_t core_osc_calibrate(const core_ref_point_t *first, const core_ref_point_t *second,
				 core_osc_cal_t *cal)
{
	if (first == NULL || second == NULL || cal == NULL) {
		return CORE_ERR_ARG;
	}
	const float spacing_pf = second->capacitance_pf - first->capacitance_pf;

	if (fabsf(spacing_pf) < CORE_MIN_REFERENCE_SPACING_PF) {
		return CORE_ERR_ARG;
	}
	const float slope = (second->period_ns - first->period_ns) / spacing_pf;

	if (slope <= 0.0f) {
		return CORE_ERR_RANGE;
	}
	cal->slope_ns_per_pf = slope;
	cal->offset_ns = first->period_ns - slope * first->capacitance_pf;
	return CORE_OK;
}

core_status_t core_capacitance_pf(float period_ns, const core_osc_cal_t *cal, float *capacitance_pf)
{
	if (cal == NULL || capacitance_pf == NULL) {
		return CORE_ERR_ARG;
	}
	if (cal->slope_ns_per_pf <= 0.0f) {
		return CORE_ERR_NO_CALIBRATION;
	}
	*capacitance_pf = (period_ns - cal->offset_ns) / cal->slope_ns_per_pf;
	return CORE_OK;
}

core_status_t core_eps_r(float capacitance_pf, float air_capacitance_pf, float pf_per_unit_eps,
			 float *eps_r)
{
	if (eps_r == NULL || pf_per_unit_eps <= 0.0f) {
		return CORE_ERR_ARG;
	}
	*eps_r = 1.0f + (capacitance_pf - air_capacitance_pf) / pf_per_unit_eps;
	return CORE_OK;
}

core_status_t core_moisture_pct(float eps_r, const core_moisture_cal_t *cal, float *moisture_pct)
{
	if (cal == NULL || moisture_pct == NULL) {
		return CORE_ERR_ARG;
	}
	if (cal->source == NULL || cal->source[0] == '\0') {
		return CORE_ERR_NO_CALIBRATION;
	}
	*moisture_pct = cal->slope_pct_per_eps * eps_r + cal->intercept_pct;
	return CORE_OK;
}

core_status_t core_avg_init(core_avg_t *avg, uint8_t window)
{
	if (avg == NULL || window == 0U || window > CORE_AVG_MAX_WINDOW) {
		return CORE_ERR_ARG;
	}
	*avg = (core_avg_t){.window = window};
	return CORE_OK;
}

void core_avg_push(core_avg_t *avg, float sample)
{
	avg->samples[avg->next] = sample;
	avg->next = (uint8_t)((avg->next + 1U) % avg->window);
	if (avg->count < avg->window) {
		avg->count++;
	}
}

float core_avg_mean(const core_avg_t *avg)
{
	if (avg->count == 0U) {
		return 0.0f;
	}
	float sum = 0.0f;

	for (uint8_t i = 0U; i < avg->count; i++) {
		sum += avg->samples[i];
	}
	return sum / (float)avg->count;
}
