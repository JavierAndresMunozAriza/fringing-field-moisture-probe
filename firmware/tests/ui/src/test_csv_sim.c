/*
 * Host tests for the CSV line formatter and the oscillator simulation profile.
 */
#include <errno.h>
#include <math.h>
#include <string.h>
#include <zephyr/ztest.h>

#include "csv_line.h"
#include "sim_profile.h"

#define NS_PER_SECOND 1.0e9
#define FREQ_TOLERANCE_HZ 1.0

static const csv_row_t sample_row = {
	.time_ms = 8212U,
	.probe_count = 6771U,
	.ref_count = 20000U,
	.gate_ns = 20000123U,
	.probe_period_ns = 2953.6f,
	.ref_period_ns = 1000.0f,
	.probe_freq_hz = 338570.0f,
};

ZTEST_SUITE(csv_line, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(sim_profile, NULL, NULL, NULL, NULL, NULL);

ZTEST(csv_line, test_header_is_the_contract)
{
	char line[CSV_LINE_SIZE];

	zassert_equal(csv_header(line, sizeof(line)), 0);
	zassert_str_equal(line, "CSV_HEADER,time_ms,probe_count,ref_count,gate_ns,probe_period_ns,"
				"ref_period_ns,probe_freq_hz");
}

ZTEST(csv_line, test_row_is_the_contract)
{
	char line[CSV_LINE_SIZE];

	zassert_equal(csv_format_row(&sample_row, line, sizeof(line)), 0);
	zassert_str_equal(line, "CSV,8212,6771,20000,20000123,2953.600,1000.000,338570.0");
}

ZTEST(csv_line, test_zero_row)
{
	char line[CSV_LINE_SIZE];
	const csv_row_t zero = {0};

	zassert_equal(csv_format_row(&zero, line, sizeof(line)), 0);
	zassert_str_equal(line, "CSV,0,0,0,0,0.000,0.000,0.0");
}

ZTEST(csv_line, test_largest_row_fits_the_line_buffer)
{
	char line[CSV_LINE_SIZE];
	const csv_row_t big = {
		.time_ms = UINT32_MAX,
		.probe_count = UINT32_MAX,
		.ref_count = UINT32_MAX,
		.gate_ns = UINT32_MAX,
		.probe_period_ns = 1.0e9f,
		.ref_period_ns = 1.0e9f,
		.probe_freq_hz = 1.0e9f,
	};

	zassert_equal(csv_format_row(&big, line, sizeof(line)), 0);
	zassert_equal(line[0], 'C');
}

ZTEST(csv_line, test_small_buffer_is_refused)
{
	char line[8];

	zassert_equal(csv_format_row(&sample_row, line, sizeof(line)), -ENOSPC);
	zassert_equal(csv_header(line, sizeof(line)), -ENOSPC);
}

ZTEST(csv_line, test_non_finite_values_are_refused)
{
	char line[CSV_LINE_SIZE];
	csv_row_t row = sample_row;

	row.probe_period_ns = NAN;
	zassert_equal(csv_format_row(&row, line, sizeof(line)), -EINVAL);
	row = sample_row;
	row.probe_freq_hz = INFINITY;
	zassert_equal(csv_format_row(&row, line, sizeof(line)), -EINVAL);
}

ZTEST(csv_line, test_null_arguments_are_refused)
{
	char line[CSV_LINE_SIZE];

	zassert_equal(csv_format_row(NULL, line, sizeof(line)), -EINVAL);
	zassert_equal(csv_format_row(&sample_row, NULL, sizeof(line)), -EINVAL);
	zassert_equal(csv_header(NULL, sizeof(line)), -EINVAL);
}

ZTEST(sim_profile, test_steps_emulate_22_44_66_88_pf)
{
	const float expected_c_pf[SIM_STEP_COUNT] = {22.0f, 44.0f, 66.0f, 88.0f};
	sim_step_t step;

	for (uint8_t i = 0U; i < SIM_STEP_COUNT; i++) {
		zassert_equal(sim_step_get(i, &step), 0);
		zassert_within(step.c_equiv_pf, expected_c_pf[i], 1.0e-3f);
	}
}

ZTEST(sim_profile, test_probe_frequency_follows_the_synthetic_model)
{
	sim_step_t step;

	for (uint8_t i = 0U; i < SIM_STEP_COUNT; i++) {
		double period_ns;

		zassert_equal(sim_step_get(i, &step), 0);
		period_ns = (double)SIM_SLOPE_NS_PER_PF * (double)step.c_equiv_pf +
			    (double)SIM_OFFSET_NS;
		zassert_within((double)step.probe_hz, NS_PER_SECOND / period_ns, FREQ_TOLERANCE_HZ);
	}
}

ZTEST(sim_profile, test_more_capacitance_means_lower_frequency)
{
	sim_step_t previous;
	sim_step_t current;

	zassert_equal(sim_step_get(0U, &previous), 0);
	for (uint8_t i = 1U; i < SIM_STEP_COUNT; i++) {
		zassert_equal(sim_step_get(i, &current), 0);
		zassert_true(current.probe_hz < previous.probe_hz);
		previous = current;
	}
}

ZTEST(sim_profile, test_reference_is_constant_and_countable)
{
	sim_step_t step;

	for (uint8_t i = 0U; i < SIM_STEP_COUNT; i++) {
		zassert_equal(sim_step_get(i, &step), 0);
		zassert_equal(step.ref_hz, SIM_REF_FREQ_HZ);
	}
}

ZTEST(sim_profile, test_out_of_range_step_and_null_are_refused)
{
	sim_step_t step;

	zassert_equal(sim_step_get(SIM_STEP_COUNT, &step), -EINVAL);
	zassert_equal(sim_step_get(0U, NULL), -EINVAL);
}
