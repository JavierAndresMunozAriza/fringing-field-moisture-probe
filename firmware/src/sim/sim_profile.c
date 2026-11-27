#include <errno.h>
#include <stddef.h>

#include "sim_profile.h"

#define NS_PER_SECOND 1.0e9
#define ROUND_HALF 0.5

/* Reference capacitors emulated by the steps (pF); the user calibrates with the same values. */
static const float step_c_pf[SIM_STEP_COUNT] = {22.0f, 44.0f, 66.0f, 88.0f};

int sim_step_get(uint8_t index, sim_step_t *step)
{
	double period_ns;

	if (step == NULL || index >= SIM_STEP_COUNT) {
		return -EINVAL;
	}
	period_ns = (double)SIM_SLOPE_NS_PER_PF * (double)step_c_pf[index] + (double)SIM_OFFSET_NS;
	step->c_equiv_pf = step_c_pf[index];
	step->probe_hz = (uint32_t)(NS_PER_SECOND / period_ns + ROUND_HALF);
	step->ref_hz = SIM_REF_FREQ_HZ;
	return 0;
}
