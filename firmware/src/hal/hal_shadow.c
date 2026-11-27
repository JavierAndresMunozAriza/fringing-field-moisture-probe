#include <errno.h>
#include <stddef.h>
#include <string.h>

#include "hal_shadow.h"

#define PAD_CHAR ' '

void hal_shadow_reset(hal_shadow_t *shadow)
{
	if (shadow == NULL) {
		return;
	}
	memset(shadow, 0, sizeof(*shadow));
}

int hal_shadow_prepare(hal_shadow_t *shadow, uint8_t cols, const char *const *lines,
		       uint8_t line_count, bool changed[HAL_DISPLAY_MAX_ROWS])
{
	if (shadow == NULL || changed == NULL || (lines == NULL && line_count > 0U) ||
	    line_count > HAL_DISPLAY_MAX_ROWS || cols == 0U || cols > HAL_DISPLAY_MAX_COLUMNS) {
		return -EINVAL;
	}
	for (uint8_t row = 0U; row < HAL_DISPLAY_MAX_ROWS; row++) {
		const char *line = (row < line_count) ? lines[row] : NULL;
		const char *end = (line == NULL) ? NULL : memchr(line, '\0', cols);
		const size_t len = (line == NULL) ? 0U : (end != NULL ? (size_t)(end - line) : cols);
		char *text = shadow->pending[row];

		memset(text, PAD_CHAR, cols);
		if (len > 0U) {
			memcpy(text, line, len);
		}
		text[cols] = '\0';
		changed[row] = !shadow->valid[row] || strcmp(text, shadow->committed[row]) != 0;
	}
	return 0;
}

const char *hal_shadow_pending(const hal_shadow_t *shadow, uint8_t row)
{
	if (shadow == NULL || row >= HAL_DISPLAY_MAX_ROWS) {
		return NULL;
	}
	return shadow->pending[row];
}

void hal_shadow_commit(hal_shadow_t *shadow, uint8_t row)
{
	if (shadow == NULL || row >= HAL_DISPLAY_MAX_ROWS) {
		return;
	}
	memcpy(shadow->committed[row], shadow->pending[row], sizeof(shadow->committed[row]));
	shadow->valid[row] = true;
}

void hal_shadow_invalidate(hal_shadow_t *shadow, uint8_t row)
{
	if (shadow == NULL || row >= HAL_DISPLAY_MAX_ROWS) {
		return;
	}
	shadow->valid[row] = false;
}
