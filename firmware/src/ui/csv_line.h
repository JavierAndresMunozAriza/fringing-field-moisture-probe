/*
 * Pure CSV line formatter for the serial capture used by the calibration tool.
 * No hardware, no SDK, no logging. One header line and one data line per
 * measurement; the firmware prints them through the log layer.
 */
#ifndef CSV_LINE_H_
#define CSV_LINE_H_

#include <stddef.h>
#include <stdint.h>

/* Room for the longest possible line (every field at its maximum width). */
#define CSV_LINE_SIZE 128U

typedef struct {
	uint32_t time_ms;
	uint32_t probe_count;
	uint32_t ref_count;
	uint32_t gate_ns;
	float probe_period_ns;
	float ref_period_ns;
	float probe_freq_hz;
} csv_row_t;

/* "CSV_HEADER,time_ms,...": -EINVAL for NULL, -ENOSPC when buf is too small. */
int csv_header(char *buf, size_t size);

/*
 * "CSV,<time_ms>,<probe_count>,<ref_count>,<gate_ns>,<probe_period_ns>,
 * <ref_period_ns>,<probe_freq_hz>". -EINVAL for NULL or a non-finite value,
 * -ENOSPC when buf is too small.
 */
int csv_format_row(const csv_row_t *row, char *buf, size_t size);

#endif /* CSV_LINE_H_ */
