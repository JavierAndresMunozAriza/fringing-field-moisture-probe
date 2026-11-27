/*
 * Display backend "oled": a 0.96" SSD1306 OLED (128x64, I2C) drawn with the
 * character framebuffer (CFB). The devicetree node lives in
 * firmware/dts/oled_ssd1306_i2c.overlay and is the chosen zephyr,display.
 *
 * The CFB fonts are at least 10x16 pixels, so the panel shows 4 rows of 12
 * characters. Rows are composed by hal_shadow; when any row changed the whole
 * frame is redrawn and sent once (the controller has no partial text update).
 * Without the panel the changed rows go to the log instead.
 */
#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/display/cfb.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include "hal.h"
#include "hal_shadow.h"

LOG_MODULE_REGISTER(hal_display, LOG_LEVEL_INF);

#define OLED_NODE DT_CHOSEN(zephyr_display)

BUILD_ASSERT(DT_HAS_CHOSEN(zephyr_display),
	     "dts/oled_ssd1306_i2c.overlay must choose 'zephyr,display'");

#define CFB_FIRST_COLUMN_PX 0
#define CFB_MAX_FONTS 16

static const struct device *const oled_dev = DEVICE_DT_GET(OLED_NODE);

static bool oled_present;
static uint8_t columns;
static uint8_t font_height_px;
static hal_shadow_t shadow;

/* Smallest font that still fits HAL_DISPLAY_MAX_ROWS rows; returns its index or a negative errno. */
static int pick_font(uint16_t height_px, uint16_t width_px, uint8_t *font_w, uint8_t *font_h)
{
	int best = -ENOENT;
	uint32_t best_area = UINT32_MAX;

	for (int idx = 0; idx < CFB_MAX_FONTS; idx++) {
		uint8_t w = 0U;
		uint8_t h = 0U;

		if (cfb_get_font_size(oled_dev, idx, &w, &h) != 0) {
			break;
		}
		if (w == 0U || h == 0U || (height_px / h) < HAL_DISPLAY_MAX_ROWS ||
		    (width_px / w) == 0U) {
			continue;
		}
		if ((uint32_t)w * h < best_area) {
			best_area = (uint32_t)w * h;
			best = idx;
			*font_w = w;
			*font_h = h;
		}
	}
	return best;
}

static int set_mono_format(void)
{
	int rc = display_set_pixel_format(oled_dev, PIXEL_FORMAT_MONO10);

	if (rc != 0) {
		rc = display_set_pixel_format(oled_dev, PIXEL_FORMAT_MONO01);
	}
	return rc;
}

int hal_display_init(void)
{
	uint8_t font_w = 0U;
	uint8_t font_h = 0U;
	int font_idx;
	int rc;

	oled_present = false;
	columns = 0U;
	hal_shadow_reset(&shadow);
	if (!device_is_ready(oled_dev)) {
		LOG_WRN("OLED not ready (no ACK from the SSD1306?): rows go to the log");
		return -ENODEV;
	}
	rc = set_mono_format();
	if (rc != 0) {
		LOG_ERR("OLED mono pixel format failed (%d)", rc);
		return rc;
	}
	rc = cfb_framebuffer_init(oled_dev);
	if (rc != 0) {
		LOG_ERR("CFB init failed (%d)", rc);
		return rc;
	}
	font_idx = pick_font((uint16_t)cfb_get_display_parameter(oled_dev, CFB_DISPLAY_HEIGHT),
			     (uint16_t)cfb_get_display_parameter(oled_dev, CFB_DISPLAY_WIDTH),
			     &font_w, &font_h);
	if (font_idx < 0) {
		LOG_ERR("no CFB font fits %u rows", HAL_DISPLAY_MAX_ROWS);
		return font_idx;
	}
	rc = cfb_framebuffer_set_font(oled_dev, (uint8_t)font_idx);
	if (rc != 0) {
		LOG_ERR("CFB set font failed (%d)", rc);
		return rc;
	}
	rc = cfb_framebuffer_clear(oled_dev, true);
	if (rc != 0) {
		LOG_ERR("CFB clear failed (%d)", rc);
		return rc;
	}
	rc = display_blanking_off(oled_dev);
	if (rc != 0 && rc != -ENOSYS) {
		LOG_ERR("OLED blanking off failed (%d)", rc);
		return rc;
	}
	columns = (uint8_t)MIN((uint32_t)HAL_DISPLAY_MAX_COLUMNS,
			       cfb_get_display_parameter(oled_dev, CFB_DISPLAY_WIDTH) / font_w);
	font_height_px = font_h;
	oled_present = true;
	LOG_INF("OLED ready: font %ux%u px, %u columns x %u rows", font_w, font_h, columns,
		HAL_DISPLAY_MAX_ROWS);
	return 0;
}

uint8_t hal_display_columns(void)
{
	return oled_present ? columns : 0U;
}

static int draw_frame(void)
{
	int rc = cfb_framebuffer_clear(oled_dev, false);

	for (uint8_t row = 0U; rc == 0 && row < HAL_DISPLAY_MAX_ROWS; row++) {
		rc = cfb_print(oled_dev, hal_shadow_pending(&shadow, row), CFB_FIRST_COLUMN_PX,
			       (int16_t)(row * font_height_px));
	}
	if (rc == 0) {
		rc = cfb_framebuffer_finalize(oled_dev);
	}
	return rc;
}

int hal_display_show(const char *const *lines, uint8_t line_count)
{
	bool changed[HAL_DISPLAY_MAX_ROWS];
	bool any_changed = false;
	/* Absent panel: compose at the widest layout so the log shows the full text. */
	const uint8_t cols = oled_present ? columns : HAL_DISPLAY_MAX_COLUMNS;
	int rc = hal_shadow_prepare(&shadow, cols, lines, line_count, changed);

	if (rc != 0) {
		return rc;
	}
	for (uint8_t row = 0U; row < HAL_DISPLAY_MAX_ROWS; row++) {
		any_changed = any_changed || changed[row];
	}
	if (!any_changed) {
		return 0;
	}
	if (oled_present) {
		rc = draw_frame();
		if (rc != 0) {
			for (uint8_t row = 0U; row < HAL_DISPLAY_MAX_ROWS; row++) {
				hal_shadow_invalidate(&shadow, row);
			}
			LOG_ERR("OLED frame write failed (%d)", rc);
			return rc;
		}
	}
	for (uint8_t row = 0U; row < HAL_DISPLAY_MAX_ROWS; row++) {
		if (!oled_present && changed[row]) {
			LOG_INF("display row %u | %s |", row, hal_shadow_pending(&shadow, row));
		}
		hal_shadow_commit(&shadow, row);
	}
	return 0;
}

int hal_display_backlight_set(bool on)
{
	int rc;

	if (!oled_present) {
		return -ENODEV;
	}
	rc = on ? display_blanking_off(oled_dev) : display_blanking_on(oled_dev);
	return (rc == -ENOSYS) ? -ENOTSUP : rc;
}
