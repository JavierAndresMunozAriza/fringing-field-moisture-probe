/*
 * Thin hardware layer. The core never includes this header; main wires them.
 * Every call that can fail returns a negative errno value.
 */
#ifndef HAL_H_
#define HAL_H_

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	uint32_t probe_count;
	uint32_t ref_count;
	uint32_t gate_ns;
} hal_osc_sample_t;

int hal_init(void);

/* Count both oscillators over gate_us and report the real gate measured with the cycle counter. */
int hal_osc_measure(uint32_t gate_us, hal_osc_sample_t *sample);

/*
 * Text display, chosen at build time with -DDISPLAY_BACKEND=lcd2004|oled (see
 * cmake/display_backend.cmake): a 2004A character LCD (HD44780 behind a PCF8574
 * I2C backpack) or a 0.96" SSD1306 OLED. Both expose the same four text rows.
 */
#define HAL_DISPLAY_MAX_ROWS 4U
#define HAL_DISPLAY_MAX_COLUMNS 20U

/*
 * Bring the display up and turn it on. Returns -ENODEV if it is absent: callers
 * keep running and hal_display_show sends the lines to the log.
 */
int hal_display_init(void);

/*
 * Characters per row of the display in use, or 0 while it is not available
 * (before a successful init or when absent). 20 for the LCD, 12 for the OLED.
 */
uint8_t hal_display_columns(void);

/*
 * Show up to HAL_DISPLAY_MAX_ROWS lines, one per row from the top. Each line is
 * NUL-terminated; longer lines are cut to hal_display_columns(), shorter ones are
 * padded with spaces, and rows past line_count are blanked. Only rows that
 * changed are rewritten.
 */
int hal_display_show(const char *const *lines, uint8_t line_count);

/* Backlight on the LCD; on the OLED, panel on/off (blanking). */
int hal_display_backlight_set(bool on);

/*
 * Bench test only (CONFIG_OSC_SIM, hal_sim_osc.c): drive the oscillator inputs
 * with PWM square waves of the given frequencies in Hz through jumpers
 * GPIO6 -> GPIO4 (probe) and GPIO7 -> GPIO5 (reference). SYNTHETIC signals.
 */
int hal_sim_osc_set(uint32_t probe_hz, uint32_t ref_hz);

/* Battery voltage in mV. Returns -ENOTSUP until the ADC1 channel is wired. */
int hal_battery_read_mv(int32_t *millivolts);

#endif /* HAL_H_ */
