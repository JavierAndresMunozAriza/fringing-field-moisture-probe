#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>

#include "csv_line.h"

#define CSV_HEADER_TEXT                                                                            \
	"CSV_HEADER,time_ms,probe_count,ref_count,gate_ns,probe_period_ns,ref_period_ns,"          \
	"probe_freq_hz"
#define CSV_ROW_FORMAT "CSV,%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%.3f,%.3f,%.1f"

/* snprintf result -> 0, or -ENOSPC when the text did not fit. */
static int check_written(int written, size_t size)
{
	if (written < 0) {
		return -EINVAL;
	}
	return ((size_t)written >= size) ? -ENOSPC : 0;
}

int csv_header(char *buf, size_t size)
{
	if (buf == NULL || size == 0U) {
		return -EINVAL;
	}
	return check_written(snprintf(buf, size, "%s", CSV_HEADER_TEXT), size);
}

int csv_format_row(const csv_row_t *row, char *buf, size_t size)
{
	if (row == NULL || buf == NULL || size == 0U || !isfinite(row->probe_period_ns) ||
	    !isfinite(row->ref_period_ns) || !isfinite(row->probe_freq_hz)) {
		return -EINVAL;
	}
	return check_written(snprintf(buf, size, CSV_ROW_FORMAT, row->time_ms, row->probe_count,
				      row->ref_count, row->gate_ns,
				      (double)row->probe_period_ns, (double)row->ref_period_ns,
				      (double)row->probe_freq_hz),
			     size);
}
