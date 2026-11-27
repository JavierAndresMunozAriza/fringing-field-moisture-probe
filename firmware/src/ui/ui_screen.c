/*
 * Pure screen formatter. Each row is either "<label> <value><unit>" or a fixed
 * text when the value is not available, then space-padded to exactly the
 * layout's column count.
 */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "ui_screen.h"

#define UI_HZ_PER_KHZ 1000.0

/* Text tokens (ASCII only: the HD44780 ROM has no Greek letters or subscripts). */
#define UI_LABEL_FREQ "f"
#define UI_LABEL_CAP "C"
#define UI_LABEL_EPS_R "eps_r"
#define UI_LABEL_MOISTURE "H2O"
#define UI_TEXT_NO_SIGNAL "NO SIGNAL"
#define UI_TEXT_CAP_NO_CAL "C   NO CAL"
#define UI_TEXT_EPS_R_NONE "eps_r --"
#define UI_TEXT_MOISTURE_NO_CAL "H2O NO CAL"

#define UI_FREQ_PRECISION 2
#define UI_CAP_PRECISION 3
#define UI_EPS_R_PRECISION 3
#define UI_MOISTURE_PRECISION 1

/* 20 columns: units keep a leading space, fields are wide. */
#define UI_LCD_FREQ_WIDTH 9
#define UI_LCD_CAP_WIDTH 9
#define UI_LCD_EPS_R_WIDTH 6
#define UI_LCD_MOISTURE_WIDTH 5
#define UI_LCD_UNIT_FREQ " kHz"
#define UI_LCD_UNIT_CAP " pF"
#define UI_LCD_UNIT_EPS_R ""
#define UI_LCD_UNIT_MOISTURE " %"

/* 12 columns: units are glued to the number, fields are narrow. */
#define UI_OLED_FREQ_WIDTH 7
#define UI_OLED_CAP_WIDTH 6
#define UI_OLED_EPS_R_WIDTH 5
#define UI_OLED_MOISTURE_WIDTH 5
#define UI_OLED_UNIT_FREQ "kHz"
#define UI_OLED_UNIT_CAP "pF"
#define UI_OLED_UNIT_EPS_R ""
#define UI_OLED_UNIT_MOISTURE "%"

typedef enum {
	UI_ROW_FREQ = 0,
	UI_ROW_CAP,
	UI_ROW_EPS_R,
	UI_ROW_MOISTURE,
	UI_ROW_COUNT,
} ui_row_t;

_Static_assert(UI_ROW_COUNT == UI_ROWS, "one row spec per display row");

typedef struct {
	const char *label;
	const char *unit;
	const char *unavailable_text;
	int width;
	int precision;
} ui_row_spec_t;

struct ui_layout {
	uint8_t cols;
	ui_row_spec_t rows[UI_ROW_COUNT];
};

#define UI_ROW_SPECS(prefix)                                                                   \
	{                                                                                      \
		[UI_ROW_FREQ] = {UI_LABEL_FREQ, prefix##_UNIT_FREQ, UI_TEXT_NO_SIGNAL,         \
				 prefix##_FREQ_WIDTH, UI_FREQ_PRECISION},                      \
		[UI_ROW_CAP] = {UI_LABEL_CAP, prefix##_UNIT_CAP, UI_TEXT_CAP_NO_CAL,           \
				prefix##_CAP_WIDTH, UI_CAP_PRECISION},                         \
		[UI_ROW_EPS_R] = {UI_LABEL_EPS_R, prefix##_UNIT_EPS_R, UI_TEXT_EPS_R_NONE,     \
				  prefix##_EPS_R_WIDTH, UI_EPS_R_PRECISION},                   \
		[UI_ROW_MOISTURE] = {UI_LABEL_MOISTURE, prefix##_UNIT_MOISTURE,                \
				     UI_TEXT_MOISTURE_NO_CAL, prefix##_MOISTURE_WIDTH,         \
				     UI_MOISTURE_PRECISION},                                   \
	}

const ui_layout_t UI_LAYOUT_LCD20 = {.cols = UI_COLS, .rows = UI_ROW_SPECS(UI_LCD)};
const ui_layout_t UI_LAYOUT_OLED12 = {.cols = UI_COLS_OLED, .rows = UI_ROW_SPECS(UI_OLED)};

/* Widest first. */
static const ui_layout_t *const layouts[] = {&UI_LAYOUT_LCD20, &UI_LAYOUT_OLED12};

const ui_layout_t *ui_layout_for_columns(uint8_t cols)
{
	for (size_t i = 0U; i < sizeof(layouts) / sizeof(layouts[0]); i++) {
		if (layouts[i]->cols <= cols) {
			return layouts[i];
		}
	}
	return NULL;
}

/* Right-aligned number, or a field of UI_OVERFLOW_CHAR when it does not fit or is not finite. */
static ui_status_t format_field(char *field, size_t size, const ui_row_spec_t *spec, double value)
{
	if (spec->width <= 0 || (size_t)spec->width >= size) {
		return UI_ERR_ARG;
	}
	if (isfinite(value)) {
		const int written =
			snprintf(field, size, "%*.*f", spec->width, spec->precision, value);

		if (written < 0) {
			return UI_ERR_FORMAT;
		}
		if (written <= spec->width) {
			return UI_OK;
		}
	}
	memset(field, UI_OVERFLOW_CHAR, (size_t)spec->width);
	field[spec->width] = '\0';
	return UI_OK;
}

/* Pad with spaces up to cols; written is the snprintf result (may exceed the row). */
static void pad_row(char *row, int written, size_t cols)
{
	const size_t len = (size_t)written < cols ? (size_t)written : cols;

	memset(&row[len], ' ', cols - len);
	row[cols] = '\0';
}

static ui_status_t render_row(const ui_row_spec_t *spec, size_t cols, bool available, double value,
			      char *row)
{
	int written = 0;

	if (available) {
		char field[UI_ROW_SIZE];
		const ui_status_t status = format_field(field, sizeof(field), spec, value);

		if (status != UI_OK) {
			return status;
		}
		written = snprintf(row, UI_ROW_SIZE, "%s %s%s", spec->label, field, spec->unit);
	} else {
		written = snprintf(row, UI_ROW_SIZE, "%s", spec->unavailable_text);
	}
	if (written < 0) {
		return UI_ERR_FORMAT;
	}
	pad_row(row, written, cols);
	return UI_OK;
}

ui_status_t ui_screen_render_layout(const ui_report_t *report, const ui_layout_t *layout,
				    ui_screen_t *screen)
{
	bool available[UI_ROW_COUNT];
	double values[UI_ROW_COUNT];

	if (report == NULL || layout == NULL || screen == NULL || layout->cols > UI_COLS) {
		return UI_ERR_ARG;
	}
	/* A value is shown only when its own flag and every upstream flag are set. */
	available[UI_ROW_FREQ] = report->signal_present;
	available[UI_ROW_CAP] = available[UI_ROW_FREQ] && report->capacitance_valid;
	available[UI_ROW_EPS_R] = available[UI_ROW_CAP] && report->eps_r_valid;
	available[UI_ROW_MOISTURE] = available[UI_ROW_EPS_R] && report->moisture_valid;

	values[UI_ROW_FREQ] = (double)report->probe_freq_hz / UI_HZ_PER_KHZ;
	values[UI_ROW_CAP] = (double)report->capacitance_pf;
	values[UI_ROW_EPS_R] = (double)report->eps_r;
	values[UI_ROW_MOISTURE] = (double)report->moisture_pct;

	for (size_t r = 0U; r < UI_ROW_COUNT; r++) {
		const ui_status_t status =
			render_row(&layout->rows[r], layout->cols, available[r], values[r],
				   screen->rows[r]);

		if (status != UI_OK) {
			return status;
		}
	}
	return UI_OK;
}

ui_status_t ui_screen_render(const ui_report_t *report, ui_screen_t *screen)
{
	return ui_screen_render_layout(report, &UI_LAYOUT_LCD20, screen);
}
