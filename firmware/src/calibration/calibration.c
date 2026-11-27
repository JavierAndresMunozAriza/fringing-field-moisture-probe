#include "calibration.h"

const core_osc_cal_t CAL_PROBE_OSC = {.slope_ns_per_pf = 0.0f, .offset_ns = 0.0f};

const float CAL_REF_PERIOD_AT_CAL_NS = 0.0f;

const float CAL_PROBE_AIR_PF = 0.0f;

const core_moisture_cal_t CAL_MOISTURE = {
	.slope_pct_per_eps = 0.0f,
	.intercept_pct = 0.0f,
	.source = NULL,
};
