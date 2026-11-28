# Firmware (Zephyr, ESP32-S3-DevKitC-1 N16R8)

Status: skeleton v0 (2026-11-23). The core is tested on the host; the board build compiles and boots; nothing is calibrated, so capacitance and moisture are refused until `src/calibration/` holds real, sourced numbers.

## Layout

| Path | Role |
| --- | --- |
| `src/core/` | Pure C: gated count -> period -> capacitance -> permittivity -> moisture, ratiometric normalization, moving average. No hardware, no logging. |
| `src/calibration/` | The single place for calibration and measurement constants. |
| `src/hal/` | Thin hardware layer (`hal_osc_measure`, `hal_display_init`, `hal_display_show`, `hal_display_backlight_set`, `hal_battery_read_mv`). The display backend is chosen at build time (`-DDISPLAY_BACKEND=lcd2004` default, or `oled`): a 2004A LCD (20 x 4, Zephyr `auxdisplay` HD44780) or a 0.96" SSD1306 OLED (128 x 64, CFB font, 12 x 4 characters). Without the display its rows go to the log. `hal_shadow` (pure) caches rows so only changed rows are rewritten. The battery returns `-ENOTSUP` until the hardware is wired. |
| `src/ui/` | Pure formatter of the four display rows (no hardware), with a 20-column and a 12-column layout. |
| `src/main.c` | Wires the layers; the only place that knows both. |
| `boards/esp32s3_devkitc_procpu.overlay` | PCNT units on GPIO4 (probe) and GPIO5 (reference); see `hardware/pinout.md`. |
| `cmake/display_backend.cmake`, `conf/` | Pick the display backend (overlay, Kconfig fragment, HAL source). Shared by the product and `tools/lcd_check`. |
| `dts/oled_ssd1306_i2c.overlay` | SSD1306 OLED at 0x3C on `i2c0` (400 kHz), chosen as `zephyr,display`. |
| `dts/lcd2004_i2c.overlay` | 2004A LCD: PCF8574T backpack at 0x27 on `i2c0` (SDA GPIO1, SCL GPIO2) and the `hit,hd44780` node. Shared by the product and `tools/lcd_check`. |
| `tests/core/` | ztest host tests for the core. |
| `tests/ui/` | ztest host tests for the row formatter (both layouts). |
| `tests/hal_shadow/` | ztest host tests for the row cache. |
| `tools/lcd_check/` | Bring-up app for the display (LCD or OLED): I2C scan, ruler, solid fill, backlight toggle and a timed counter, all narrated on the serial log. Not part of the product. |
| `tools/gpio_check/` | Diagnostic app without a multimeter: tells whether GPIO4 (probe) and GPIO5 (reference) are oscillating, stuck high, stuck low or floating, and (with two temporary wires from the 74HC14 pins 14 and 7 to GPIO6 and GPIO7) whether the chip has 3V3 and GND. Not part of the product. |
| `spikes/pcnt_freq/` | Throwaway spike that proved the PCNT counts a known PWM frequency (GPIO5 -> GPIO6 jumper). Not part of the product. |

## Commands

The same sequence is used by hand or by an assistant, on any machine: no wrapper scripts. Four steps, always in this order.

```
# 0. Attach the board to WSL2 (PowerShell on Windows, as administrator). Skip on native Linux.
usbipd list
usbipd bind --busid <BUSID>            # only the first time
usbipd attach --wsl --busid <BUSID>    # every time the board is replugged
ls /dev/ttyACM* /dev/ttyUSB*           # in WSL: the port must show up (use the UART port)

# 1. Prepare the terminal (every new terminal; the variable is not inherited)
cd <repo>
source ~/zephyrproject/zephyr/zephyr-env.sh    # sets ZEPHYR_BASE so `west build` exists here

# 2. Build (output goes to ./build, which .gitignore already excludes)
west build -p always -b esp32s3_devkitc/esp32s3/procpu firmware -S espressif-flash-16M

# 3. Flash (close any serial monitor first: it keeps the port busy)
west flash -r esp32

# 4. Serial console (exit: Ctrl+t then q). Press EN on the board to see the boot log.
tio -b 115200 /dev/ttyACM0
```

What each step does: `source zephyr-env.sh` tells `west` where Zephyr is, so its `build` and `flash` commands load even though the repo is outside the Zephyr workspace (without it: `west: unknown command "build"`). `west build` runs CMake and ninja on the app folder and writes `build/zephyr/zephyr.bin`. `west flash` runs `esptool` and writes that file at 0x0 over the serial port. `tio` only reads the USB serial port.

Variations (same four steps, only the build command changes; `-p always` rebuilds from scratch, needed when switching):

```
# Display bring-up app (scan, ruler, fill, backlight, counter); follow the serial log
west build -p always -b esp32s3_devkitc/esp32s3/procpu firmware/tools/lcd_check -S espressif-flash-16M

# Same apps with the OLED instead of the 2004A LCD (default is the LCD)
west build -p always -b esp32s3_devkitc/esp32s3/procpu firmware/tools/lcd_check -S espressif-flash-16M -- -DDISPLAY_BACKEND=oled

# Host tests (no hardware, no flash): run the generated executable
west build -p always -b native_sim/native/64 firmware/tests/core
./build/zephyr/zephyr.exe       # also: firmware/tests/ui, firmware/tests/hal_shadow
```

To keep two builds side by side (for example OLED and LCD), add `-d <folder>` to `west build` and `west flash -d <folder>`.

## Oscillator simulation build (bench test, no real probe)

Implemented and built, but not yet run with the jumpers on hardware. Build with `-DOSC_SIM=ON` (it can be combined with `-DDISPLAY_BACKEND=...`):

```
west build -p always -b esp32s3_devkitc/esp32s3/procpu firmware -S espressif-flash-16M -- -DOSC_SIM=ON
```

Wiring (3.3 V only): jumpers GPIO6 -> GPIO4 (probe) and GPIO7 -> GPIO5 (reference); see `hardware/cableado_prueba.md`. The simulated steps emulate 22, 44, 66 and 88 pF through a SYNTHETIC model (slope 92.3 ns/pF, offset 923 ns). The output is never a calibration source.

Serial format:

```
CSV_HEADER,time_ms,probe_count,ref_count,gate_ns,probe_period_ns,ref_period_ns,probe_freq_hz
CSV,<time_ms>,<probe_count>,<ref_count>,<gate_ns>,<probe_period_ns>,<ref_period_ns>,<probe_freq_hz>
SIM,model,slope_ns_per_pf=<v>,offset_ns=<v>,SYNTHETIC
SIM,step=<i>,c_equiv_pf=<v>,probe_hz=<v>,ref_hz=<v>
```

Capture to a file (`--log-file` checked with `tio --help`):

```
tio -b 115200 --log-file capture.txt /dev/ttyACM0
```

Calibration tool:

```
python3 docs/calculos/calibration_fit.py --sim capture.txt
python3 docs/calculos/calibration_fit.py --points 22:cap22.txt 44:cap44.txt 66:cap66.txt 88:cap88.txt
```

## On a new machine

The four steps above need Zephyr installed first. Follow the official Getting Started guide (https://docs.zephyrproject.org/latest/develop/getting_started/index.html) and make sure of:

1. Zephyr SDK installed (this project used `~/zephyr-sdk-1.0.1`) and a Python virtual environment with `west`.
2. A west workspace at `~/zephyrproject` (`west init`, then `west update`) with the Zephyr tree at the pinned version `v4.4.0-15143-g403a7d79adb`. Another version may not match the overlays and bindings used here.
3. `tio` for the console (`sudo apt install tio`), and on WSL2 `usbipd-win` on Windows.
4. `source ~/zephyrproject/.venv/bin/activate` in each terminal (or put it in `~/.bashrc`), so `west` is on the PATH.

## Known facts (verified on the board, 2026-11-22/23)

- The default board image uses 8 MB of flash; the chip has 16 MB, so build with `-S espressif-flash-16M`.
- Over the native USB port nothing prints unless `&usb_serial` is enabled and chosen as console in an overlay; over the UART port it works as is.
- The 16-bit PCNT counter limits a gate to about 32767 counts; the HAL refuses a gate above 30000 counts.
- The stock `qdec` test uses GPIO19 (native USB D-): it only passes through the UART port or with that pin moved.
- Reading PCNT unit 1 needs the RTIO read-and-decode path; the legacy `sensor_channel_get` only returns unit 0.

## Not verified yet

- Counting a real oscillator on GPIO4/GPIO5 (only the no-signal path was exercised on the board).
- Accuracy against an external frequency reference (P4 compared the chip with itself).
- The LCD (2004A): I2C scan finds 0x27, init OK, no errors in the serial log (2026-11-26). Measured write time: 352 ms for 4 rows, 88 ms for one row (100 kHz I2C). What is shown on the glass (contrast at 3.3 V, the stain) still has to be checked by eye.
- The OLED: shows the lcd_check text (photo 2026-11-26). Keep whichever looks better and works better; see `hardware/BOM.md` B1.
- OLED: address 0x3C assumed (silkscreen 0x78); text may look inverted depending on the CFB pixel format, adjust after seeing it; whether the 400 kHz I2C clock is stable with your wiring.
- The backpack address 0x27 is assumed (PCF8574T with A0-A2 open); a PCF8574AT answers at 0x3F. `tools/lcd_check` tells which.
- Contrast at 3.3 V: the 2004A is sold for 5 V; adjust the backpack potentiometer, and if the text stays faint see `hardware/BOM.md`.
- The two-point calibration against real C0G references and the `eps_r` model constant (0.841 pF per unit eps_r is the CPS formula, still to confirm in the literature).
- HD44780 on a PCF8574: do not give the driver `read-write-gpios`. It then polls the busy flag and sets the data pins as inputs with pull-down, which the PCF857x driver rejects (`-ENOTSUP`, log: `Configuration of db-gpios as inputs failed: -134`), so no command reaches the LCD and only the backlight turns on. `dts/lcd2004_i2c.overlay` holds RW low with a gpio-hog instead.
