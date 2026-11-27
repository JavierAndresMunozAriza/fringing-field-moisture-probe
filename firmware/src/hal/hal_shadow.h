/*
 * Row cache shared by the display backends (HD44780 LCD, SSD1306 OLED). Pure C,
 * no SDK: it composes full-width rows and tells which ones changed, so a backend
 * only rewrites those. Nothing is cached until the backend commits a row, so a
 * failed write is retried on the next call.
 */
#ifndef HAL_SHADOW_H_
#define HAL_SHADOW_H_

#include <stdbool.h>
#include <stdint.h>

#include "hal.h"

typedef struct {
	char committed[HAL_DISPLAY_MAX_ROWS][HAL_DISPLAY_MAX_COLUMNS + 1U];
	char pending[HAL_DISPLAY_MAX_ROWS][HAL_DISPLAY_MAX_COLUMNS + 1U];
	bool valid[HAL_DISPLAY_MAX_ROWS];
} hal_shadow_t;

/* Forget everything: every row counts as changed on the next prepare. */
void hal_shadow_reset(hal_shadow_t *shadow);

/*
 * Compose rows 0..HAL_DISPLAY_MAX_ROWS-1 as exactly cols characters (lines are
 * cut or space-padded; rows at or past line_count, and NULL lines, are blank)
 * and set changed[row] for rows that differ from the committed text.
 * -EINVAL for NULL arguments, line_count above HAL_DISPLAY_MAX_ROWS, or cols
 * of 0 or above HAL_DISPLAY_MAX_COLUMNS.
 */
int hal_shadow_prepare(hal_shadow_t *shadow, uint8_t cols, const char *const *lines,
		       uint8_t line_count, bool changed[HAL_DISPLAY_MAX_ROWS]);

/* Composed text of a row (NUL-terminated, cols characters) from the last prepare. */
const char *hal_shadow_pending(const hal_shadow_t *shadow, uint8_t row);

/* The backend wrote the pending text of this row. */
void hal_shadow_commit(hal_shadow_t *shadow, uint8_t row);

/* The write failed or the content is unknown: rewrite this row next time. */
void hal_shadow_invalidate(hal_shadow_t *shadow, uint8_t row);

#endif /* HAL_SHADOW_H_ */
