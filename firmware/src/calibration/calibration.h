/*
 * The single place for every calibration and measurement constant.
 * Nothing here is calibrated yet: the core refuses to produce capacitance or
 * moisture values until the structures below hold real, sourced numbers.
 */
#ifndef CALIBRATION_H_
#define CALIBRATION_H_

#include "core.h"

/* Gate over which the PCNT edges are counted. 20 ms keeps 1 MHz below the 16-bit counter limit. */
#define CAL_GATE_US 20000U
/* Number of gated measurements averaged before reporting. */
#define CAL_AVG_WINDOW 8U
/* Pause between reports, in ms. */
#define CAL_REPORT_PERIOD_MS 500U

/* Probe model: capacitance in pF added per unit of relative permittivity (CPS half-space). */
#define CAL_PROBE_PF_PER_UNIT_EPS 0.841f

/* Oscillator model T = slope * C + offset, fitted from two C0G references (week 3). {0, 0} = not calibrated. */
extern const core_osc_cal_t CAL_PROBE_OSC;

/* Reference oscillator period (ns) when the probe oscillator was calibrated. 0 = not set, no normalization. */
extern const float CAL_REF_PERIOD_AT_CAL_NS;

/* Probe capacitance in pF with nothing on the electrodes (air). 0 = not measured. */
extern const float CAL_PROBE_AIR_PF;

/* eps_r -> moisture model; source NULL until calibrated against known samples (week 4). */
extern const core_moisture_cal_t CAL_MOISTURE;

#endif /* CALIBRATION_H_ */
