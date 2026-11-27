/*
 * Zephyr implementation of the hardware layer. Counts both oscillators with
 * the PCNT sensor driver (two units, read together through RTIO).
 */
#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/pcnt_esp32.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/rtio/rtio.h>
#include <zephyr/sys/time_units.h>

#include "hal.h"

LOG_MODULE_REGISTER(hal, LOG_LEVEL_INF);

#define PCNT_NODE DT_ALIAS(pcnt0)
#define PROBE_UNIT_IDX 0U
#define REF_UNIT_IDX 1U
/* The PCNT counter is 16-bit signed; refuse a gate that gets close to wrapping it. */
#define PCNT_SAFE_MAX_COUNT 30000
#define RTIO_SQE_COUNT 4
#define RTIO_CQE_COUNT 4
#define RTIO_BLOCK_COUNT 4
#define RTIO_BLOCK_SIZE 256U
#define SENSOR_BUFFER_SIZE 256U

BUILD_ASSERT(DT_NODE_EXISTS(PCNT_NODE), "The board overlay must provide the 'pcnt0' alias");

SENSOR_DT_READ_IODEV(osc_iodev, PCNT_NODE,
		     {.chan_type = SENSOR_CHAN_ENCODER_COUNT, .chan_idx = PROBE_UNIT_IDX},
		     {.chan_type = SENSOR_CHAN_ENCODER_COUNT, .chan_idx = REF_UNIT_IDX});

RTIO_DEFINE_WITH_MEMPOOL(osc_rtio, RTIO_SQE_COUNT, RTIO_CQE_COUNT, RTIO_BLOCK_COUNT,
			 RTIO_BLOCK_SIZE, sizeof(void *));

static const struct device *const pcnt_dev = DEVICE_DT_GET(PCNT_NODE);
static const struct sensor_decoder_api *decoder;

static int reset_unit(uint8_t unit_idx)
{
	const struct sensor_value ignored = {0};

	return sensor_attr_set(pcnt_dev, SENSOR_CHAN_PCNT_ESP32_UNIT(unit_idx),
			       SENSOR_ATTR_PCNT_ESP32_RESET, &ignored);
}

static int decode_count(const uint8_t *buffer, uint8_t unit_idx, int32_t *count)
{
	const struct sensor_chan_spec spec = {
		.chan_type = SENSOR_CHAN_ENCODER_COUNT,
		.chan_idx = unit_idx,
	};
	struct sensor_q31_data data = {0};
	uint32_t fit = 0U;

	if (decoder->decode(buffer, spec, &fit, 1U, &data) < 1) {
		return -EIO;
	}
	*count = data.readings[0].value;
	return 0;
}

/* Read both units at one instant; stamp is taken right after the read returns. */
static int read_both(int32_t *probe_count, int32_t *ref_count, uint32_t *stamp_cycles)
{
	uint8_t buffer[SENSOR_BUFFER_SIZE];
	int rc = sensor_read(&osc_iodev, &osc_rtio, buffer, sizeof(buffer));

	*stamp_cycles = k_cycle_get_32();
	if (rc != 0) {
		return rc;
	}
	rc = decode_count(buffer, PROBE_UNIT_IDX, probe_count);
	if (rc != 0) {
		return rc;
	}
	return decode_count(buffer, REF_UNIT_IDX, ref_count);
}

int hal_init(void)
{
	if (!device_is_ready(pcnt_dev)) {
		LOG_ERR("PCNT device not ready");
		return -ENODEV;
	}
	int rc = sensor_get_decoder(pcnt_dev, &decoder);

	if (rc != 0) {
		LOG_ERR("PCNT decoder not available (%d)", rc);
		return rc;
	}
	return 0;
}

int hal_osc_measure(uint32_t gate_us, hal_osc_sample_t *sample)
{
	int32_t probe_start = 0;
	int32_t ref_start = 0;
	int32_t probe_end = 0;
	int32_t ref_end = 0;
	uint32_t start_cycles = 0U;
	uint32_t end_cycles = 0U;
	int rc;

	if (sample == NULL || gate_us == 0U) {
		return -EINVAL;
	}
	rc = reset_unit(PROBE_UNIT_IDX);
	if (rc == 0) {
		rc = reset_unit(REF_UNIT_IDX);
	}
	if (rc == 0) {
		rc = read_both(&probe_start, &ref_start, &start_cycles);
	}
	if (rc == 0) {
		/*
		 * Busy-wait on purpose: the gate is short (CAL_GATE_US, 20 ms) and a sleep
		 * lets the scheduler wake the thread late and run other threads between
		 * the two counter reads. The real gate is measured with the cycle counter.
		 */
		k_busy_wait(gate_us);
		rc = read_both(&probe_end, &ref_end, &end_cycles);
	}
	if (rc != 0) {
		LOG_ERR("oscillator read failed (%d)", rc);
		return rc;
	}
	if (probe_end > PCNT_SAFE_MAX_COUNT || ref_end > PCNT_SAFE_MAX_COUNT) {
		LOG_WRN("count near 16-bit limit (probe %d, ref %d): shorten the gate", probe_end,
			ref_end);
		return -EOVERFLOW;
	}
	sample->probe_count = (uint32_t)(probe_end - probe_start);
	sample->ref_count = (uint32_t)(ref_end - ref_start);
	sample->gate_ns = (uint32_t)k_cyc_to_ns_floor64(end_cycles - start_cycles);
	return 0;
}

int hal_battery_read_mv(int32_t *millivolts)
{
	ARG_UNUSED(millivolts);
	return -ENOTSUP;
}
