/*
 * Oscillator simulation (bench test, CONFIG_OSC_SIM): square waves from the
 * LEDC PWM that a pair of jumpers feeds to the PCNT inputs. SYNTHETIC data.
 * The pins and timers live in firmware/dts/sim_oscillators.overlay.
 */
#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/time_units.h>

#include "hal.h"

LOG_MODULE_REGISTER(hal_sim, LOG_LEVEL_INF);

#define SIM_PWM_NODE DT_NODELABEL(ledc0)
#define PROBE_PWM_CHANNEL 0U
#define REF_PWM_CHANNEL 1U
/* Square wave: the high time is half of the period. */
#define DUTY_DIVISOR 2U

BUILD_ASSERT(DT_NODE_HAS_STATUS(SIM_PWM_NODE, okay), "dts/sim_oscillators.overlay must enable ledc0");

static const struct device *const pwm_dev = DEVICE_DT_GET(SIM_PWM_NODE);

static int set_channel(uint32_t channel, uint32_t freq_hz)
{
	uint32_t period_ns;

	if (freq_hz == 0U) {
		return -EINVAL;
	}
	period_ns = (uint32_t)(NSEC_PER_SEC / freq_hz);
	return pwm_set(pwm_dev, channel, period_ns, period_ns / DUTY_DIVISOR, PWM_POLARITY_NORMAL);
}

int hal_sim_osc_set(uint32_t probe_hz, uint32_t ref_hz)
{
	int rc;

	if (!device_is_ready(pwm_dev)) {
		LOG_ERR("LEDC PWM device not ready");
		return -ENODEV;
	}
	rc = set_channel(PROBE_PWM_CHANNEL, probe_hz);
	if (rc != 0) {
		LOG_ERR("probe PWM %u Hz failed (%d)", probe_hz, rc);
		return rc;
	}
	rc = set_channel(REF_PWM_CHANNEL, ref_hz);
	if (rc != 0) {
		LOG_ERR("reference PWM %u Hz failed (%d)", ref_hz, rc);
	}
	return rc;
}
