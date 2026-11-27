/*
 * P4 spike: count a known PWM frequency with the Zephyr PCNT sensor driver.
 * Throwaway measurement code, not project firmware.
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/pcnt_esp32.h>
#include <zephyr/logging/log.h>

#define NSEC_PER_SEC_U64     1000000000ULL
#define USEC_PER_SEC_U32     1000000U
#define PWM_CHANNEL          0
#define PCNT_UNIT            0
#define SETTLE_MS            5
#define REPEATS              5
#define MAX_GATE_US          100000U
/* PCNT counter is 16-bit signed: keep each gate below this many counts. */
#define MAX_COUNTS_PER_GATE  20000ULL
#define PPM_PER_UNIT         1000000LL

static const uint32_t test_freq_hz[] = {
	10000U, 100000U, 1000000U, 10000000U, 20000000U, 40000000U,
};

LOG_MODULE_REGISTER(pcnt_freq, LOG_LEVEL_INF);

static const struct device *const pwm_dev = DEVICE_DT_GET(DT_ALIAS(pwm_0));
static const struct device *const pcnt_dev = DEVICE_DT_GET(DT_ALIAS(pcnt0));

static int read_count(int32_t *count, uint32_t *stamp)
{
	struct sensor_value val;
	int rc = sensor_sample_fetch(pcnt_dev);

	*stamp = k_cycle_get_32();
	if (rc != 0) {
		return rc;
	}
	rc = sensor_channel_get(pcnt_dev, SENSOR_CHAN_ENCODER_COUNT, &val);
	*count = val.val1;
	return rc;
}

static void measure(uint32_t freq_hz)
{
	uint32_t period_ns = (uint32_t)(NSEC_PER_SEC_U64 / freq_hz);
	uint32_t gate_us = (uint32_t)((MAX_COUNTS_PER_GATE * USEC_PER_SEC_U32) / freq_hz);
	int rc;

	if (gate_us > MAX_GATE_US) {
		gate_us = MAX_GATE_US;
	}

	rc = pwm_set(pwm_dev, PWM_CHANNEL, period_ns, period_ns / 2U, PWM_POLARITY_NORMAL);
	if (rc != 0) {
		LOG_ERR("f_set=%u Hz: pwm_set failed rc=%d", freq_hz, rc);
		return;
	}
	k_msleep(SETTLE_MS);

	for (int i = 0; i < REPEATS; i++) {
		int32_t c1 = 0;
		int32_t c2 = 0;
		uint32_t t1 = 0;
		uint32_t t2 = 0;

		rc = read_count(&c1, &t1);
		if (rc == 0) {
			/* Busy-wait on purpose: the real gate is measured with the cycle counter. */
			k_busy_wait(gate_us);
			rc = read_count(&c2, &t2);
		}
		if (rc != 0) {
			LOG_ERR("f_set=%u Hz: read failed rc=%d", freq_hz, rc);
			return;
		}

		int64_t dcounts = (int64_t)c2 - c1;
		uint64_t dcycles = (uint32_t)(t2 - t1);
		uint64_t f_meas = (uint64_t)(dcounts < 0 ? 0 : dcounts) *
				  sys_clock_hw_cycles_per_sec() / dcycles;
		int64_t err_ppm = ((int64_t)f_meas - (int64_t)freq_hz) * PPM_PER_UNIT / freq_hz;

		LOG_INF("f_set=%u Hz gate=%u us counts=%d f_meas=%u Hz err=%d ppm",
		       freq_hz, gate_us, (int)dcounts, (uint32_t)f_meas, (int)err_ppm);
	}
}

int main(void)
{
	if (!device_is_ready(pwm_dev) || !device_is_ready(pcnt_dev)) {
		LOG_ERR("device not ready: pwm=%d pcnt=%d", device_is_ready(pwm_dev),
		       device_is_ready(pcnt_dev));
		return 0;
	}
	LOG_INF("P4 start, cycles/s=%u", sys_clock_hw_cycles_per_sec());
	for (size_t i = 0; i < ARRAY_SIZE(test_freq_hz); i++) {
		measure(test_freq_hz[i]);
	}
	LOG_INF("P4 done");
	return 0;
}
