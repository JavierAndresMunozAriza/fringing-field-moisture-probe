/*
 * lcd_check: bring-up test for the display, either the 2004A LCD (HD44780 +
 * PCF8574T backpack) or the 0.96" SSD1306 OLED. Build with
 * -DDISPLAY_BACKEND=lcd2004 (default) or -DDISPLAY_BACKEND=oled.
 *
 * Follow the serial log while watching the display:
 *   a. I2C scan of i2c0 (the display should answer at the overlay address).
 *   b. hal_display_init and backlight on, with wiring hints on failure.
 * Then, in a loop:
 *   c. ruler: every row shows its number and the column digits (0-based).
 *   d. solid fill of every cell, to reveal dead pixels or stains.
 *   e. backlight off, then on (OLED: panel off, then on).
 *   f. live counter on row 0, logging the time per write.
 */
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

#include "hal.h"

LOG_MODULE_REGISTER(lcd_check, LOG_LEVEL_INF);

#if DT_NODE_EXISTS(DT_NODELABEL(lcd_backpack))
#define DISPLAY_I2C_NODE DT_NODELABEL(lcd_backpack)
#define DISPLAY_NAME "2004A LCD"
#define DISPLAY_OVERLAY "firmware/dts/lcd2004_i2c.overlay"
/* PCF8574AT backpacks with A0-A2 open answer here instead of 0x27. */
#define DISPLAY_ALT_ADDR 0x3FU
/*
 * The solid block goes through hal_display_show like any text: the HAL copies
 * bytes as they are and code 0xFF is the all-dots cell in the HD44780 character
 * ROM (both A00 and A02), so no direct auxdisplay call is needed here.
 */
#define DISPLAY_SOLID_BLOCK ((char)0xFF)
#define DISPLAY_CONTRAST_HINT "contrast: turn the backpack potentiometer"
#else
#define DISPLAY_I2C_NODE DT_NODELABEL(oled_panel)
#define DISPLAY_NAME "SSD1306 OLED"
#define DISPLAY_OVERLAY "firmware/dts/oled_ssd1306_i2c.overlay"
/* The module can be strapped to 0x3D (0x7A in the silkscreen). */
#define DISPLAY_ALT_ADDR 0x3DU
/* '#' is the densest glyph of the CFB font; the OLED has no all-dots character. */
#define DISPLAY_SOLID_BLOCK '#'
#define DISPLAY_CONTRAST_HINT "OLED has no contrast control: check VIN is 3V3"
#endif

#define I2C_NODE DT_BUS(DISPLAY_I2C_NODE)
#define DISPLAY_ROWS HAL_DISPLAY_MAX_ROWS
#define ROW_BUFFER_SIZE (HAL_DISPLAY_MAX_COLUMNS + 1U)

/* 7-bit addresses outside the reserved ranges, as the Zephyr i2c shell scans them. */
#define I2C_SCAN_FIRST_ADDR 0x08U
#define I2C_SCAN_LAST_ADDR 0x77U
#define DISPLAY_ADDR DT_REG_ADDR(DISPLAY_I2C_NODE)

/* Ruler rows look like "R1 34567890123456789": label, then column index mod 10. */
#define RULER_LABEL_LEN 3U
#define DECIMAL_BASE 10U

#define STEP_PAUSE_MS 3000
#define BACKLIGHT_TOGGLE_MS 1000
#define COUNTER_UPDATES 40U
#define COUNTER_PERIOD_MS 250
#define COUNTER_ROW 0U

static const struct device *const i2c_dev = DEVICE_DT_GET(I2C_NODE);

static char rows_text[DISPLAY_ROWS][ROW_BUFFER_SIZE];
static const char *const rows[DISPLAY_ROWS] = {
	rows_text[0], rows_text[1], rows_text[2], rows_text[3],
};

/* Characters per row of the display in use; set after a successful init. */
static uint8_t columns;

/* Zero-length write probe: only the address byte goes out, as in the i2c shell scan. */
static bool i2c_probe(uint16_t addr)
{
	uint8_t unused = 0U;
	struct i2c_msg msg = {
		.buf = &unused,
		.len = 0U,
		.flags = I2C_MSG_WRITE | I2C_MSG_STOP,
	};

	return i2c_transfer(i2c_dev, &msg, 1U, addr) == 0;
}

static void step_scan(void)
{
	bool found_expected = false;
	bool found_alt = false;
	uint32_t found_count = 0U;

	if (!device_is_ready(i2c_dev)) {
		LOG_ERR("a. I2C bus %s not ready", i2c_dev->name);
		return;
	}
	LOG_INF("a. scanning %s, 0x%02x..0x%02x", i2c_dev->name, I2C_SCAN_FIRST_ADDR,
		I2C_SCAN_LAST_ADDR);
	for (uint16_t addr = I2C_SCAN_FIRST_ADDR; addr <= I2C_SCAN_LAST_ADDR; addr++) {
		if (!i2c_probe(addr)) {
			continue;
		}
		LOG_INF("   device at 0x%02x", addr);
		found_count++;
		found_expected = found_expected || (addr == DISPLAY_ADDR);
		found_alt = found_alt || (addr == DISPLAY_ALT_ADDR);
	}
	LOG_INF("   %u device(s) found", found_count);
	if (found_expected) {
		LOG_INF("   %s answers at 0x%02x as the overlay expects", DISPLAY_NAME,
			DISPLAY_ADDR);
	} else if (found_alt) {
		LOG_WRN("   %s at 0x%02x, not 0x%02x: change `reg` (and @%x) in %s", DISPLAY_NAME,
			DISPLAY_ALT_ADDR, DISPLAY_ADDR, DISPLAY_ALT_ADDR, DISPLAY_OVERLAY);
	} else {
		LOG_WRN("   no %s at 0x%02x", DISPLAY_NAME, DISPLAY_ADDR);
	}
}

static int step_init(void)
{
	int rc = hal_display_init();

	if (rc != 0) {
		LOG_ERR("b. display init failed (%d). Check the wiring:", rc);
		LOG_ERR("   VCC -> 3V3 (never 5 V), GND -> GND");
		LOG_ERR("   SDA -> GPIO1, SCL -> GPIO2");
		LOG_ERR("   address: see step a; %s", DISPLAY_CONTRAST_HINT);
		LOG_ERR("   fix it and reset the board (the driver probes only at boot)");
		return rc;
	}
	columns = hal_display_columns();
	LOG_INF("b. %s ready, %u columns x %u rows", DISPLAY_NAME, columns, DISPLAY_ROWS);
	return 0;
}

static int show_timed(const char *step)
{
	int64_t start_ms = k_uptime_get();
	int rc = hal_display_show(rows, DISPLAY_ROWS);
	int64_t elapsed_ms = k_uptime_get() - start_ms;

	if (rc != 0) {
		LOG_ERR("%s: display write failed (%d)", step, rc);
		return rc;
	}
	LOG_INF("%s: written in %lld ms", step, (long long)elapsed_ms);
	return 0;
}

static int step_ruler(void)
{
	for (uint32_t row = 0U; row < DISPLAY_ROWS; row++) {
		char *text = rows_text[row];

		text[0] = 'R';
		text[1] = (char)('1' + row);
		text[2] = ' ';
		for (uint32_t col = RULER_LABEL_LEN; col < columns; col++) {
			text[col] = (char)('0' + (col % DECIMAL_BASE));
		}
		text[columns] = '\0';
	}
	LOG_INF("c. ruler: each row starts R1..R4, digits are the 0-based column");
	return show_timed("c. ruler (4 rows)");
}

static int step_fill(void)
{
	for (uint32_t row = 0U; row < DISPLAY_ROWS; row++) {
		for (uint32_t col = 0U; col < columns; col++) {
			rows_text[row][col] = DISPLAY_SOLID_BLOCK;
		}
		rows_text[row][columns] = '\0';
	}
	LOG_INF("d. solid fill: every cell should be fully dark, look for gaps");
	return show_timed("d. fill (4 rows)");
}

static int step_backlight(void)
{
	int rc = hal_display_backlight_set(false);

	if (rc != 0) {
		LOG_ERR("e. backlight off failed (%d)", rc);
		return rc;
	}
	LOG_INF("e. backlight off");
	k_msleep(BACKLIGHT_TOGGLE_MS);
	rc = hal_display_backlight_set(true);
	if (rc != 0) {
		LOG_ERR("e. backlight on failed (%d)", rc);
		return rc;
	}
	LOG_INF("e. backlight on");
	return 0;
}

/* Format one row; -ENOMEM if the text does not fit the row width. */
static int format_row(uint32_t row, const char *fmt, ...)
{
	va_list args;
	int len;

	va_start(args, fmt);
	len = vsnprintk(rows_text[row], ROW_BUFFER_SIZE, fmt, args);
	va_end(args);
	return (len < 0 || len >= (int)ROW_BUFFER_SIZE) ? -ENOMEM : 0;
}

/* Fixed text under the counter (12 columns at most): afterwards only the counter row changes. */
static const char *const counter_labels[DISPLAY_ROWS] = {
	[COUNTER_ROW] = NULL,
	[1] = "lcd_check",
	[2] = "top row only",
	[3] = "time in log",
};

static int step_counter(void)
{
	int rc = 0;

	for (uint32_t row = 0U; rc == 0 && row < DISPLAY_ROWS; row++) {
		if (row != COUNTER_ROW) {
			rc = format_row(row, "%s", counter_labels[row]);
		}
	}
	LOG_INF("f. counter: the first write redraws 4 rows, the rest only the top row");
	for (uint32_t count = 0U; rc == 0 && count < COUNTER_UPDATES; count++) {
		rc = format_row(COUNTER_ROW, "count %u", count);
		if (rc == 0) {
			rc = show_timed("f. counter");
		}
		k_msleep(COUNTER_PERIOD_MS);
	}
	return rc;
}

int main(void)
{
	step_scan();
	if (step_init() != 0) {
		return 0;
	}
	while (true) {
		int rc = step_ruler();

		if (rc == 0) {
			k_msleep(STEP_PAUSE_MS);
			rc = step_fill();
		}
		if (rc == 0) {
			k_msleep(STEP_PAUSE_MS);
			rc = step_backlight();
		}
		if (rc == 0) {
			rc = step_counter();
		}
		if (rc != 0) {
			LOG_ERR("display test stopped (%d)", rc);
			return 0;
		}
		k_msleep(STEP_PAUSE_MS);
	}
	return 0;
}
