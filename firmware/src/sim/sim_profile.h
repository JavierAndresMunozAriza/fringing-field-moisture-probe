/*
 * Stimulus profile for the oscillator simulation (loopback bench test): the
 * ESP32-S3 generates the frequencies an oscillator would give for known
 * capacitors. SYNTHETIC: derived from the model below, never a calibration
 * source. Pure C, no SDK. These are test stimuli, not calibration constants.
 */
#ifndef SIM_PROFILE_H_
#define SIM_PROFILE_H_

#include <stdint.h>

#define SIM_STEP_COUNT 4U
#define SIM_STEP_DURATION_MS 6000U
/*
 * SYNTHETIC oscillator model T = slope * C + offset. Order of magnitude of
 * R = 98 kohm and 10 pF of fixed capacitance in docs/calculos/oscillator.py.
 */
#define SIM_SLOPE_NS_PER_PF 92.3f
#define SIM_OFFSET_NS 923.0f
#define SIM_REF_FREQ_HZ 1000000U

typedef struct {
	float c_equiv_pf;
	uint32_t probe_hz;
	uint32_t ref_hz;
} sim_step_t;

/* Fill step i (0..SIM_STEP_COUNT-1). -EINVAL for NULL or an index out of range. */
int sim_step_get(uint8_t index, sim_step_t *step);

#endif /* SIM_PROFILE_H_ */
