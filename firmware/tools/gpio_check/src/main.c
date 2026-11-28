/*
 * gpio_check: diagnoses the two oscillator inputs without a multimeter.
 *
 * For each pin it samples the level with the internal pull-up and then with the
 * internal pull-down:
 *   - the level changes many times            -> OSCILLATING (a signal arrives)
 *   - always low with both pulls              -> DRIVEN LOW  (output stuck at 0 V or shorted to GND)
 *   - always high with both pulls             -> DRIVEN HIGH (output stuck at 3.3 V)
 *   - follows the pull (high up, low down)    -> FLOATING    (nothing drives the pin: wire
 *                                                missing or chip not working)
 * Wiring and expectations: hardware/guia_montaje.md.
 */
#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(gpio_check, LOG_LEVEL_INF);

#define GPIO_NODE DT_NODELABEL(gpio0)
#define PROBE_PIN 4U
#define REF_PIN 5U
/* Optional supply test: temporary wires from the 74HC14 pins to these GPIOs. */
#define SUPPLY_TEST_PIN 6U /* wire from chip pin 14 (f8):  3V3 must read HIGH */
#define GROUND_TEST_PIN 7U /* wire from chip pin 7 (e14):   GND must read LOW */
#define SAMPLE_COUNT 4000U
#define SETTLE_US 500U
/* A real oscillator toggles hundreds of times in one sweep; noise toggles a handful. */
#define MIN_TOGGLES_OSCILLATING 50U
#define REPORT_PERIOD_MS 2000

typedef enum {
	PIN_OSCILLATING,
	PIN_DRIVEN_LOW,
	PIN_DRIVEN_HIGH,
	PIN_FLOATING,
	PIN_UNDEFINED,
} pin_state_t;

typedef struct {
	uint32_t high_count;
	uint32_t toggles;
} sweep_t;

static const struct device *const gpio_dev = DEVICE_DT_GET(GPIO_NODE);

/*
 * Busy-wait on purpose: the settle time is 0.5 ms and the sweep needs the tightest
 * possible loop to see the edges of a ~1 MHz signal.
 */
static int sweep_pin(gpio_pin_t pin, gpio_flags_t pull, sweep_t *sweep)
{
	int previous;
	int rc = gpio_pin_configure(gpio_dev, pin, GPIO_INPUT | pull);

	if (rc != 0) {
		return rc;
	}
	k_busy_wait(SETTLE_US);
	sweep->high_count = 0U;
	sweep->toggles = 0U;
	previous = gpio_pin_get_raw(gpio_dev, pin);
	for (uint32_t i = 0U; i < SAMPLE_COUNT; i++) {
		const int level = gpio_pin_get_raw(gpio_dev, pin);

		if (level < 0) {
			return level;
		}
		sweep->high_count += (uint32_t)level;
		sweep->toggles += (level != previous) ? 1U : 0U;
		previous = level;
	}
	return 0;
}

static pin_state_t classify(const sweep_t *pull_up, const sweep_t *pull_down)
{
	if (pull_up->toggles >= MIN_TOGGLES_OSCILLATING ||
	    pull_down->toggles >= MIN_TOGGLES_OSCILLATING) {
		return PIN_OSCILLATING;
	}
	if (pull_up->high_count == 0U && pull_down->high_count == 0U) {
		return PIN_DRIVEN_LOW;
	}
	if (pull_up->high_count == SAMPLE_COUNT && pull_down->high_count == SAMPLE_COUNT) {
		return PIN_DRIVEN_HIGH;
	}
	if (pull_up->high_count == SAMPLE_COUNT && pull_down->high_count == 0U) {
		return PIN_FLOATING;
	}
	return PIN_UNDEFINED;
}

static const char *state_text(pin_state_t state)
{
	switch (state) {
	case PIN_OSCILLATING:
		return "OSCILLATING (a signal arrives)";
	case PIN_DRIVEN_LOW:
		return "DRIVEN LOW (stuck at 0 V or shorted to GND)";
	case PIN_DRIVEN_HIGH:
		return "DRIVEN HIGH (stuck at 3.3 V)";
	case PIN_FLOATING:
		return "FLOATING (nothing drives this pin: wire missing or chip not working)";
	default:
		return "UNDEFINED (mixed readings)";
	}
}

static pin_state_t read_state(gpio_pin_t pin, sweep_t *pull_up, sweep_t *pull_down)
{
	int rc = sweep_pin(pin, GPIO_PULL_UP, pull_up);

	if (rc == 0) {
		rc = sweep_pin(pin, GPIO_PULL_DOWN, pull_down);
	}
	if (rc != 0) {
		LOG_ERR("GPIO%u: read failed (%d)", pin, rc);
		return PIN_UNDEFINED;
	}
	return classify(pull_up, pull_down);
}

static void report_pin(const char *name, gpio_pin_t pin)
{
	sweep_t pull_up = {0};
	sweep_t pull_down = {0};
	const pin_state_t state = read_state(pin, &pull_up, &pull_down);

	LOG_INF("%s (GPIO%u): %s | pull-up: high %u/%u, toggles %u | pull-down: high %u/%u, toggles %u",
		name, pin, state_text(state), pull_up.high_count, SAMPLE_COUNT, pull_up.toggles,
		pull_down.high_count, SAMPLE_COUNT, pull_down.toggles);
}

/* A wire from a chip supply pin tells whether that pin really sits at the expected level. */
static void report_supply(const char *name, gpio_pin_t pin, pin_state_t expected,
			  const char *ok_text, const char *bad_text)
{
	sweep_t pull_up = {0};
	sweep_t pull_down = {0};
	const pin_state_t state = read_state(pin, &pull_up, &pull_down);

	if (state == PIN_FLOATING) {
		LOG_INF("%s (GPIO%u): NOT CONNECTED (no wire from the chip, or the wire is loose)",
			name, pin);
		return;
	}
	LOG_INF("%s (GPIO%u): %s", name, pin, (state == expected) ? ok_text : bad_text);
}

int main(void)
{
	if (!device_is_ready(gpio_dev)) {
		LOG_ERR("GPIO device not ready");
		return -ENODEV;
	}
	LOG_INF("gpio_check: probe oscillator on GPIO%u, reference on GPIO%u", PROBE_PIN, REF_PIN);
	while (true) {
		report_pin("OUT_P probe", PROBE_PIN);
		report_pin("OUT_R reference", REF_PIN);
		report_supply("Supply check chip pin 14", SUPPLY_TEST_PIN, PIN_DRIVEN_HIGH,
			      "3V3 PRESENT at chip pin 14 (good)",
			      "NO 3V3 at chip pin 14: check the red wire and the + rail");
		report_supply("Ground check chip pin 7", GROUND_TEST_PIN, PIN_DRIVEN_LOW,
			      "GND PRESENT at chip pin 7 (good)",
			      "NO GND at chip pin 7: check the wire to the - rail");
		k_msleep(REPORT_PERIOD_MS);
	}
	return 0;
}
