/*
 * Pure screen formatter for 4-row text displays. No hardware, no SDK, no
 * logging: it turns a measurement report into four ASCII rows, each
 * space-padded to exactly the layout's column count. Two layouts: 20 columns
 * (2004A LCD) and 12 columns (0.96" OLED with its 10x16 px font).
 */
#ifndef UI_SCREEN_H_
#define UI_SCREEN_H_

#include <stdbool.h>

#include <stdint.h>

#define UI_ROWS 4U
/* Widest layout; also the default one. */
#define UI_COLS 20U
#define UI_COLS_OLED 12U
#define UI_ROW_SIZE (UI_COLS + 1U)
/* Fills a numeric field whose value does not fit (or is not finite). */
#define UI_OVERFLOW_CHAR '#'

typedef enum {
	UI_OK = 0,
	UI_ERR_ARG = -1,
	UI_ERR_FORMAT = -2,
} ui_status_t;

/*
 * One measurement as the display sees it. A value is shown only when its own
 * flag and every upstream flag are set (signal -> capacitance -> eps_r ->
 * moisture). moisture_valid must only be set when the moisture came from a
 * calibration with a source (core_moisture_pct returned CORE_OK).
 */
typedef struct {
	bool signal_present;
	bool capacitance_valid;
	bool eps_r_valid;
	bool moisture_valid;
	float probe_freq_hz;
	float capacitance_pf;
	float eps_r;
	float moisture_pct;
} ui_report_t;

typedef struct {
	char rows[UI_ROWS][UI_ROW_SIZE];
} ui_screen_t;

/* Row texts, field widths and column count of one display size. */
typedef struct ui_layout ui_layout_t;

extern const ui_layout_t UI_LAYOUT_LCD20;
extern const ui_layout_t UI_LAYOUT_OLED12;

/* Widest layout that fits in cols columns, or NULL when none fits. */
const ui_layout_t *ui_layout_for_columns(uint8_t cols);

/*
 * Render report into screen with a layout. On UI_OK every row holds exactly the
 * layout's columns of ASCII characters followed by a NUL. A value too wide for
 * its field (or not finite) is replaced by a field of UI_OVERFLOW_CHAR.
 */
ui_status_t ui_screen_render_layout(const ui_report_t *report, const ui_layout_t *layout,
				    ui_screen_t *screen);

/* Same as ui_screen_render_layout with UI_LAYOUT_LCD20. */
ui_status_t ui_screen_render(const ui_report_t *report, ui_screen_t *screen);

#endif /* UI_SCREEN_H_ */
