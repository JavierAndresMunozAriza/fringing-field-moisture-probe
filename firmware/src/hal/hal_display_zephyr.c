/*
 * Display backend "lcd2004": a 2004A character LCD (HD44780) behind a PCF8574
 * I2C backpack, driven through the auxdisplay API. The devicetree node lives in
 * firmware/dts/lcd2004_i2c.overlay.
 *
 * Every row is padded to the full width, so rows are overwritten in place
 * (no clear, no flicker) and only rows whose text changed are rewritten.
 * Without an LCD the changed rows go to the log instead.
 */
#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/auxdisplay.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include "hal.h"
#include "hal_shadow.h"

LOG_MODULE_REGISTER(hal_display, LOG_LEVEL_INF);

#define LCD_NODE DT_NODELABEL(auxdisplay_0)

BUILD_ASSERT(DT_NODE_EXISTS(LCD_NODE), "dts/lcd2004_i2c.overlay must provide 'auxdisplay_0'");

#define LCD_COLUMNS DT_PROP(LCD_NODE, columns)
#define LCD_ROWS DT_PROP(LCD_NODE, rows)
#define LCD_FIRST_COLUMN 0
#define LCD_BACKLIGHT_OFF 0U
#define LCD_BACKLIGHT_ON 1U

BUILD_ASSERT(LCD_ROWS == HAL_DISPLAY_MAX_ROWS, "HAL_DISPLAY_MAX_ROWS must match the LCD rows");
BUILD_ASSERT(LCD_COLUMNS <= HAL_DISPLAY_MAX_COLUMNS, "HAL_DISPLAY_MAX_COLUMNS too small");

static const struct device *const lcd_dev = DEVICE_DT_GET(LCD_NODE);

/* True only after hal_display_init found the LCD; otherwise rows go to the log. */
static bool lcd_present;
static hal_shadow_t shadow;

static int write_row(uint8_t row, const char *row_text)
{
	int rc = auxdisplay_cursor_position_set(lcd_dev, AUXDISPLAY_POSITION_ABSOLUTE,
						LCD_FIRST_COLUMN, (int16_t)row);

	if (rc != 0) {
		return rc;
	}
	return auxdisplay_write(lcd_dev, (const uint8_t *)row_text, LCD_COLUMNS);
}

int hal_display_init(void)
{
	struct auxdisplay_capabilities caps = {0};
	int rc;

	lcd_present = false;
	hal_shadow_reset(&shadow);
	if (!device_is_ready(lcd_dev)) {
		LOG_WRN("LCD not ready (no ACK from the PCF8574?): rows go to the log");
		return -ENODEV;
	}
	rc = auxdisplay_capabilities_get(lcd_dev, &caps);
	if (rc != 0) {
		LOG_ERR("LCD capabilities read failed (%d)", rc);
		return rc;
	}
	if (caps.columns != LCD_COLUMNS || caps.rows != LCD_ROWS) {
		LOG_WRN("LCD reports %u x %u, expected %u x %u", caps.columns, caps.rows,
			LCD_COLUMNS, LCD_ROWS);
	}
	/* The HD44780 driver starts with the backlight off. */
	rc = auxdisplay_backlight_set(lcd_dev, LCD_BACKLIGHT_ON);
	if (rc != 0) {
		LOG_ERR("LCD backlight on failed (%d)", rc);
		return rc;
	}
	lcd_present = true;
	return 0;
}

uint8_t hal_display_columns(void)
{
	return lcd_present ? (uint8_t)LCD_COLUMNS : 0U;
}

int hal_display_show(const char *const *lines, uint8_t line_count)
{
	bool changed[HAL_DISPLAY_MAX_ROWS];
	int rc = hal_shadow_prepare(&shadow, LCD_COLUMNS, lines, line_count, changed);

	if (rc != 0) {
		return rc;
	}
	for (uint8_t row = 0U; row < LCD_ROWS; row++) {
		const char *row_text = hal_shadow_pending(&shadow, row);

		if (!changed[row]) {
			continue;
		}
		if (lcd_present) {
			rc = write_row(row, row_text);
			if (rc != 0) {
				hal_shadow_invalidate(&shadow, row);
				LOG_ERR("LCD row %u write failed (%d)", row, rc);
				return rc;
			}
		} else {
			LOG_INF("display row %u | %s |", row, row_text);
		}
		hal_shadow_commit(&shadow, row);
	}
	return 0;
}

int hal_display_backlight_set(bool on)
{
	if (!lcd_present) {
		return -ENODEV;
	}
	return auxdisplay_backlight_set(lcd_dev, on ? LCD_BACKLIGHT_ON : LCD_BACKLIGHT_OFF);
}
