/*
 * Host tests for the pure 20x4 LCD screen formatter (no hardware, no SDK drivers).
 * Run on native_sim/native/64 with ztest.
 */
#include <math.h>
#include <string.h>
#include <zephyr/ztest.h>

#include "ui_screen.h"

#define GARBAGE 'x'
#define ASCII_FIRST_PRINTABLE 0x20
#define ASCII_LAST_PRINTABLE 0x7E

static const ui_report_t all_valid = {
	.signal_present = true,
	.capacitance_valid = true,
	.eps_r_valid = true,
	.moisture_valid = true,
	.probe_freq_hz = 1000000.0f,
	.capacitance_pf = 12.345f,
	.eps_r = 3.21f,
	.moisture_pct = 12.3f,
};

/* Expected rows, padded by hand to exactly 20 characters. */
static const char row_freq[] = "f   1000.00 kHz     ";
static const char row_cap[] = "C    12.345 pF      ";
static const char row_eps[] = "eps_r  3.210        ";
static const char row_moist[] = "H2O  12.3 %         ";
static const char row_no_signal[] = "NO SIGNAL           ";
static const char row_cap_no_cal[] = "C   NO CAL          ";
static const char row_eps_none[] = "eps_r --            ";
static const char row_moist_no_cal[] = "H2O NO CAL          ";

static void fill_garbage(ui_screen_t *screen)
{
	memset(screen, GARBAGE, sizeof(*screen));
}

/* Every row: exactly UI_COLS printable ASCII characters, NUL at UI_COLS. */
static void assert_rows_well_formed(const ui_screen_t *screen)
{
	for (uint32_t r = 0U; r < UI_ROWS; r++) {
		zassert_equal(screen->rows[r][UI_COLS], '\0', "row %u: no NUL at [20]", r);
		zassert_equal(strlen(screen->rows[r]), UI_COLS, "row %u: length %zu", r,
			      strlen(screen->rows[r]));
		for (uint32_t c = 0U; c < UI_COLS; c++) {
			const char ch = screen->rows[r][c];

			zassert_true(ch >= ASCII_FIRST_PRINTABLE && ch <= ASCII_LAST_PRINTABLE,
				     "row %u col %u: non-printable 0x%02x", r, c,
				     (unsigned int)(unsigned char)ch);
		}
	}
}

static void render_ok(const ui_report_t *report, ui_screen_t *screen)
{
	fill_garbage(screen);
	zassert_equal(ui_screen_render(report, screen), UI_OK);
	assert_rows_well_formed(screen);
}

/* The moisture label "H2O" holds a digit itself: only look after it. */
#define MOISTURE_LABEL_LEN 3U

static bool moisture_row_has_number(const char *row)
{
	for (uint32_t c = MOISTURE_LABEL_LEN; c < UI_COLS; c++) {
		if (row[c] >= '0' && row[c] <= '9') {
			return true;
		}
	}
	return false;
}

ZTEST_SUITE(ui_layout, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(ui_validity, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(ui_overflow, NULL, NULL, NULL, NULL, NULL);
ZTEST_SUITE(ui_args, NULL, NULL, NULL, NULL, NULL);

/* layout of a fully valid report */
ZTEST(ui_layout, test_all_valid_screen)
{
	ui_screen_t screen;

	render_ok(&all_valid, &screen);
	zassert_str_equal(screen.rows[0], row_freq);
	zassert_str_equal(screen.rows[1], row_cap);
	zassert_str_equal(screen.rows[2], row_eps);
	zassert_str_equal(screen.rows[3], row_moist);
}

ZTEST(ui_layout, test_no_signal_screen)
{
	ui_screen_t screen;
	const ui_report_t none = {0};

	render_ok(&none, &screen);
	zassert_str_equal(screen.rows[0], row_no_signal);
	zassert_str_equal(screen.rows[1], row_cap_no_cal);
	zassert_str_equal(screen.rows[2], row_eps_none);
	zassert_str_equal(screen.rows[3], row_moist_no_cal);
}

ZTEST(ui_layout, test_negative_values)
{
	ui_screen_t screen;
	ui_report_t report = all_valid;

	report.capacitance_pf = -12.345f;
	report.eps_r = -0.5f;
	report.moisture_pct = -1.0f;
	render_ok(&report, &screen);
	zassert_str_equal(screen.rows[0], row_freq);
	zassert_str_equal(screen.rows[1], "C   -12.345 pF      ");
	zassert_str_equal(screen.rows[2], "eps_r -0.500        ");
	zassert_str_equal(screen.rows[3], "H2O  -1.0 %         ");
}

ZTEST(ui_layout, test_widest_values_that_still_fit)
{
	ui_screen_t screen;
	ui_report_t report = all_valid;

	/* values exactly representable as float, so the expected text is exact */
	report.probe_freq_hz = 123456000.0f;
	report.capacitance_pf = 99999.5f;
	report.eps_r = 99.999f;
	report.moisture_pct = 100.0f;
	render_ok(&report, &screen);
	zassert_str_equal(screen.rows[0], "f 123456.00 kHz     ");
	zassert_str_equal(screen.rows[1], "C 99999.500 pF      ");
	zassert_str_equal(screen.rows[2], "eps_r 99.999        ");
	zassert_str_equal(screen.rows[3], "H2O 100.0 %         ");
}

/* every combination of the four validity flags */
ZTEST(ui_validity, test_every_flag_combination)
{
	ui_screen_t screen;
	const uint32_t combinations = 1U << 4;

	for (uint32_t mask = 0U; mask < combinations; mask++) {
		ui_report_t report = all_valid;

		report.signal_present = (mask & 1U) != 0U;
		report.capacitance_valid = (mask & 2U) != 0U;
		report.eps_r_valid = (mask & 4U) != 0U;
		report.moisture_valid = (mask & 8U) != 0U;

		/* a value is shown only when its own flag and every upstream flag are set */
		const bool show_freq = report.signal_present;
		const bool show_cap = show_freq && report.capacitance_valid;
		const bool show_eps = show_cap && report.eps_r_valid;
		const bool show_moist = show_eps && report.moisture_valid;

		render_ok(&report, &screen);
		zassert_str_equal(screen.rows[0], show_freq ? row_freq : row_no_signal,
				  "mask %u row 0", mask);
		zassert_str_equal(screen.rows[1], show_cap ? row_cap : row_cap_no_cal,
				  "mask %u row 1", mask);
		zassert_str_equal(screen.rows[2], show_eps ? row_eps : row_eps_none,
				  "mask %u row 2", mask);
		zassert_str_equal(screen.rows[3], show_moist ? row_moist : row_moist_no_cal,
				  "mask %u row 3", mask);
	}
}

ZTEST(ui_validity, test_moisture_hidden_without_its_flag)
{
	ui_screen_t screen;
	ui_report_t report = all_valid;

	report.moisture_valid = false;
	render_ok(&report, &screen);
	zassert_str_equal(screen.rows[3], row_moist_no_cal);
	zassert_false(moisture_row_has_number(screen.rows[3]));
}

ZTEST(ui_validity, test_moisture_hidden_when_eps_r_invalid)
{
	ui_screen_t screen;
	ui_report_t report = all_valid;

	report.eps_r_valid = false;
	render_ok(&report, &screen);
	zassert_str_equal(screen.rows[3], row_moist_no_cal);
	zassert_false(moisture_row_has_number(screen.rows[3]));
}

/* values too wide for their field never overflow the row */
ZTEST(ui_overflow, test_huge_values_show_overflow_marker)
{
	ui_screen_t screen;
	ui_report_t report = all_valid;

	report.probe_freq_hz = 1.0e12f;
	report.capacitance_pf = 1.0e9f;
	report.eps_r = 1.0e30f;
	report.moisture_pct = 1000.0f;
	render_ok(&report, &screen);
	zassert_str_equal(screen.rows[0], "f ######### kHz     ");
	zassert_str_equal(screen.rows[1], "C ######### pF      ");
	zassert_str_equal(screen.rows[2], "eps_r ######        ");
	zassert_str_equal(screen.rows[3], "H2O ##### %         ");
}

ZTEST(ui_overflow, test_huge_negative_values_show_overflow_marker)
{
	ui_screen_t screen;
	ui_report_t report = all_valid;

	report.capacitance_pf = -1.0e30f;
	report.moisture_pct = -100.0f;
	render_ok(&report, &screen);
	zassert_str_equal(screen.rows[1], "C ######### pF      ");
	zassert_str_equal(screen.rows[3], "H2O ##### %         ");
}

ZTEST(ui_overflow, test_non_finite_values_show_overflow_marker)
{
	ui_screen_t screen;
	ui_report_t report = all_valid;

	report.probe_freq_hz = INFINITY;
	report.capacitance_pf = NAN;
	report.eps_r = -INFINITY;
	report.moisture_pct = NAN;
	render_ok(&report, &screen);
	zassert_str_equal(screen.rows[0], "f ######### kHz     ");
	zassert_str_equal(screen.rows[1], "C ######### pF      ");
	zassert_str_equal(screen.rows[2], "eps_r ######        ");
	zassert_str_equal(screen.rows[3], "H2O ##### %         ");
}

/* argument checks */
ZTEST(ui_args, test_null_report_is_an_argument_error)
{
	ui_screen_t screen;

	zassert_equal(ui_screen_render(NULL, &screen), UI_ERR_ARG);
}

ZTEST(ui_args, test_null_screen_is_an_argument_error)
{
	zassert_equal(ui_screen_render(&all_valid, NULL), UI_ERR_ARG);
}

/* 12-column layout (OLED) and layout selection by display width */
ZTEST_SUITE(ui_oled, NULL, NULL, NULL, NULL, NULL);

static const char oled_freq[] = "f 1000.00kHz";
static const char oled_cap[] = "C 12.345pF  ";
static const char oled_eps[] = "eps_r 3.210 ";
static const char oled_moist[] = "H2O  12.3%  ";
static const char oled_no_signal[] = "NO SIGNAL   ";
static const char oled_cap_no_cal[] = "C   NO CAL  ";
static const char oled_eps_none[] = "eps_r --    ";
static const char oled_moist_no_cal[] = "H2O NO CAL  ";

static void assert_oled_well_formed(const ui_screen_t *screen)
{
	for (uint32_t r = 0U; r < UI_ROWS; r++) {
		zassert_equal(strlen(screen->rows[r]), UI_COLS_OLED, "row %u: length %zu", r,
			      strlen(screen->rows[r]));
	}
}

ZTEST(ui_oled, test_all_valid_screen)
{
	ui_screen_t screen;

	fill_garbage(&screen);
	zassert_equal(ui_screen_render_layout(&all_valid, &UI_LAYOUT_OLED12, &screen), UI_OK);
	assert_oled_well_formed(&screen);
	zassert_str_equal(screen.rows[0], oled_freq);
	zassert_str_equal(screen.rows[1], oled_cap);
	zassert_str_equal(screen.rows[2], oled_eps);
	zassert_str_equal(screen.rows[3], oled_moist);
}

ZTEST(ui_oled, test_no_signal_screen)
{
	ui_screen_t screen;
	const ui_report_t none = {0};

	fill_garbage(&screen);
	zassert_equal(ui_screen_render_layout(&none, &UI_LAYOUT_OLED12, &screen), UI_OK);
	assert_oled_well_formed(&screen);
	zassert_str_equal(screen.rows[0], oled_no_signal);
	zassert_str_equal(screen.rows[1], oled_cap_no_cal);
	zassert_str_equal(screen.rows[2], oled_eps_none);
	zassert_str_equal(screen.rows[3], oled_moist_no_cal);
}

ZTEST(ui_oled, test_overflow_never_exceeds_the_row)
{
	ui_screen_t screen;
	ui_report_t report = all_valid;

	report.probe_freq_hz = 1.0e12f;
	report.capacitance_pf = -1.0e9f;
	report.eps_r = NAN;
	report.moisture_pct = INFINITY;
	fill_garbage(&screen);
	zassert_equal(ui_screen_render_layout(&report, &UI_LAYOUT_OLED12, &screen), UI_OK);
	assert_oled_well_formed(&screen);
	zassert_not_null(strchr(screen.rows[0], UI_OVERFLOW_CHAR));
	zassert_not_null(strchr(screen.rows[1], UI_OVERFLOW_CHAR));
}

ZTEST(ui_oled, test_default_render_is_the_20_column_layout)
{
	ui_screen_t default_screen;
	ui_screen_t lcd_screen;

	zassert_equal(ui_screen_render(&all_valid, &default_screen), UI_OK);
	zassert_equal(ui_screen_render_layout(&all_valid, &UI_LAYOUT_LCD20, &lcd_screen), UI_OK);
	zassert_mem_equal(&default_screen, &lcd_screen, sizeof(default_screen));
}

ZTEST(ui_oled, test_layout_for_columns)
{
	zassert_equal(ui_layout_for_columns(UI_COLS), &UI_LAYOUT_LCD20);
	zassert_equal(ui_layout_for_columns(UI_COLS + 5U), &UI_LAYOUT_LCD20);
	zassert_equal(ui_layout_for_columns(UI_COLS_OLED), &UI_LAYOUT_OLED12);
	zassert_equal(ui_layout_for_columns(UI_COLS - 1U), &UI_LAYOUT_OLED12);
	zassert_is_null(ui_layout_for_columns(UI_COLS_OLED - 1U));
	zassert_is_null(ui_layout_for_columns(0U));
}

ZTEST(ui_oled, test_null_layout_is_an_argument_error)
{
	ui_screen_t screen;

	zassert_equal(ui_screen_render_layout(&all_valid, NULL, &screen), UI_ERR_ARG);
}
