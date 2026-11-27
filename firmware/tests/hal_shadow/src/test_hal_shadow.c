/*
 * Host tests for the display row cache shared by the LCD and OLED backends.
 */
#include <errno.h>
#include <string.h>
#include <zephyr/ztest.h>

#include "hal_shadow.h"

#define COLS_LCD 20U
#define COLS_OLED 12U

static hal_shadow_t shadow;
static bool changed[HAL_DISPLAY_MAX_ROWS];

static void before(void *unused)
{
	ARG_UNUSED(unused);
	hal_shadow_reset(&shadow);
	memset(changed, 0, sizeof(changed));
}

ZTEST_SUITE(hal_shadow, NULL, NULL, before, NULL, NULL);

static const char *const two_lines[] = {"abc", "de"};

/* Commit every row the last prepare reported as changed. */
static void commit_changed(void)
{
	for (uint8_t row = 0U; row < HAL_DISPLAY_MAX_ROWS; row++) {
		if (changed[row]) {
			hal_shadow_commit(&shadow, row);
		}
	}
}

ZTEST(hal_shadow, test_rows_are_padded_to_the_column_count)
{
	zassert_equal(hal_shadow_prepare(&shadow, COLS_OLED, two_lines, 2U, changed), 0);
	zassert_str_equal(hal_shadow_pending(&shadow, 0U), "abc         ");
	zassert_str_equal(hal_shadow_pending(&shadow, 1U), "de          ");
	zassert_str_equal(hal_shadow_pending(&shadow, 2U), "            ");
	zassert_str_equal(hal_shadow_pending(&shadow, 3U), "            ");
}

ZTEST(hal_shadow, test_long_lines_are_cut_to_the_column_count)
{
	const char *const lines[] = {"0123456789ABCDEF"};

	zassert_equal(hal_shadow_prepare(&shadow, COLS_OLED, lines, 1U, changed), 0);
	zassert_str_equal(hal_shadow_pending(&shadow, 0U), "0123456789AB");
}

ZTEST(hal_shadow, test_first_prepare_marks_every_row_changed)
{
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	for (uint8_t row = 0U; row < HAL_DISPLAY_MAX_ROWS; row++) {
		zassert_true(changed[row], "row %u", row);
	}
}

ZTEST(hal_shadow, test_committed_rows_are_not_changed_again)
{
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	commit_changed();
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	for (uint8_t row = 0U; row < HAL_DISPLAY_MAX_ROWS; row++) {
		zassert_false(changed[row], "row %u", row);
	}
}

ZTEST(hal_shadow, test_only_the_edited_row_changes)
{
	const char *const edited[] = {"abc", "XY"};

	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	commit_changed();
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, edited, 2U, changed), 0);
	zassert_false(changed[0]);
	zassert_true(changed[1]);
	zassert_false(changed[2]);
	zassert_false(changed[3]);
}

ZTEST(hal_shadow, test_uncommitted_rows_are_retried)
{
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	/* The backend failed to write: nothing was committed. */
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	zassert_true(changed[0]);
}

ZTEST(hal_shadow, test_invalidated_row_is_rewritten)
{
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	commit_changed();
	hal_shadow_invalidate(&shadow, 1U);
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	zassert_false(changed[0]);
	zassert_true(changed[1]);
}

ZTEST(hal_shadow, test_blanking_rows_past_line_count)
{
	const char *const one[] = {"abc"};

	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	commit_changed();
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, one, 1U, changed), 0);
	zassert_false(changed[0]);
	zassert_true(changed[1]);
	zassert_str_equal(hal_shadow_pending(&shadow, 1U), "                    ");
}

ZTEST(hal_shadow, test_null_line_is_blank)
{
	const char *const lines[] = {"abc", NULL};

	zassert_equal(hal_shadow_prepare(&shadow, COLS_OLED, lines, 2U, changed), 0);
	zassert_str_equal(hal_shadow_pending(&shadow, 1U), "            ");
}

ZTEST(hal_shadow, test_changing_the_column_count_redraws)
{
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, changed), 0);
	commit_changed();
	zassert_equal(hal_shadow_prepare(&shadow, COLS_OLED, two_lines, 2U, changed), 0);
	zassert_true(changed[0]);
}

ZTEST(hal_shadow, test_invalid_arguments)
{
	zassert_equal(hal_shadow_prepare(NULL, COLS_LCD, two_lines, 2U, changed), -EINVAL);
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, 2U, NULL), -EINVAL);
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, NULL, 2U, changed), -EINVAL);
	zassert_equal(hal_shadow_prepare(&shadow, COLS_LCD, two_lines, HAL_DISPLAY_MAX_ROWS + 1U,
					 changed),
		      -EINVAL);
	zassert_equal(hal_shadow_prepare(&shadow, 0U, two_lines, 2U, changed), -EINVAL);
	zassert_equal(hal_shadow_prepare(&shadow, HAL_DISPLAY_MAX_COLUMNS + 1U, two_lines, 2U,
					 changed),
		      -EINVAL);
	zassert_is_null(hal_shadow_pending(NULL, 0U));
	zassert_is_null(hal_shadow_pending(&shadow, HAL_DISPLAY_MAX_ROWS));
}
