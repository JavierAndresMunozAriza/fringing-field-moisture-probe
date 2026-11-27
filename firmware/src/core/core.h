/*
 * Pure measurement core: gated count -> period -> capacitance -> permittivity
 * -> moisture. No hardware, no SDK, no logging: every function is testable on
 * a host. Calibration data comes in through arguments, never from globals.
 */
#ifndef CORE_H_
#define CORE_H_

#include <stddef.h>
#include <stdint.h>

#define CORE_AVG_MAX_WINDOW 16U

typedef enum {
	CORE_OK = 0,
	CORE_ERR_ARG = -1,
	CORE_ERR_NO_CALIBRATION = -2,
	CORE_ERR_RANGE = -3,
} core_status_t;

/* One reference capacitor and the oscillator period measured with it. */
typedef struct {
	float capacitance_pf;
	float period_ns;
} core_ref_point_t;

/* Oscillator model T = slope * C + offset (offset holds delays and fixed strays). */
typedef struct {
	float slope_ns_per_pf;
	float offset_ns;
} core_osc_cal_t;

/*
 * Moisture model U[%] = slope * eps_r + intercept. A value is only produced
 * when source names where the coefficients come from (non-empty string).
 */
typedef struct {
	float slope_pct_per_eps;
	float intercept_pct;
	const char *source;
} core_moisture_cal_t;

typedef struct {
	float samples[CORE_AVG_MAX_WINDOW];
	uint8_t window;
	uint8_t count;
	uint8_t next;
} core_avg_t;

/* Period in ns of an oscillator that produced count edges in gate_ns. */
core_status_t core_period_ns_from_count(uint32_t count, uint32_t gate_ns, float *period_ns);

/*
 * Ratiometric correction: scale the probe period by the drift of the
 * reference oscillator relative to its value at calibration time.
 */
core_status_t core_normalize_period_ns(float probe_ns, float ref_ns, float ref_cal_ns,
				       float *normalized_ns);

/* Fit the oscillator model from two reference capacitors. */
core_status_t core_osc_calibrate(const core_ref_point_t *first, const core_ref_point_t *second,
				 core_osc_cal_t *cal);

core_status_t core_capacitance_pf(float period_ns, const core_osc_cal_t *cal, float *capacitance_pf);

/*
 * Linear half-space model: eps_r = 1 + (C - C_air) / (pF per unit eps_r).
 * ASSUMPTION: the model constant is not validated against measurements yet.
 */
core_status_t core_eps_r(float capacitance_pf, float air_capacitance_pf, float pf_per_unit_eps,
			 float *eps_r);

/* Refuses to produce a value when the calibration has no source. */
core_status_t core_moisture_pct(float eps_r, const core_moisture_cal_t *cal, float *moisture_pct);

core_status_t core_avg_init(core_avg_t *avg, uint8_t window);
void core_avg_push(core_avg_t *avg, float sample);
float core_avg_mean(const core_avg_t *avg);

#endif /* CORE_H_ */
