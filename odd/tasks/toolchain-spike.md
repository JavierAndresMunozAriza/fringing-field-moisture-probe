# Feature: toolchain-spike (T9 of sonda-capacitiva)

Objective: in one day, decide Zephyr vs ESP-IDF for the first HAL and collect the evidence the team needs to buy parts for the mock-up.
Branch: `main` (no code is committed by this spike) · Board: ESP32-S3-DevKitC-1, N16R8 · Zephyr: `v4.4.0-15143-g403a7d79adb` (verified in `~/zephyrproject/zephyr`) · SDK: `~/zephyr-sdk-1.0.1` · Runner: manual, user hardware + inline.

## Specs

- S1 Parent T9: "Toolchain spike, 1 day: `west build`/flash on the real board, overlay build, gain test, PCNT loopback".
- S2 Parent L8 (user): ESP32-S3-DevKitC-1 with the N16R8 module. Do not use GPIO33-37 (octal PSRAM), GPIO26-32 (flash/PSRAM); GPIO0/3/45/46 are strapping; GPIO19/20 are USB-JTAG.
- S3 (user, 2026-11-22): "necesito hacer las pruebas para decirle amis companeros que deben comprar para la maqueta del proyecto". Output of this spike = a purchase list per outcome.
- S4 (ASSUMPTION, mine): PSRAM stays disabled; the core and calibration data fit in the 512 KB internal RAM.
- S5 Pass criteria (ASSUMPTION): Zephyr passes if steps 1-4 succeed. Any hard failure in 1-3 that is not fixed in about 1 hour of work means fallback to ESP-IDF.

## Tasks

| ID | Spec | Step | Needs | Status | Evidence |
| --- | --- | --- | --- | --- | --- |
| P0 | S1 | Environment check: west, SDK, Zephyr pin | - | done 2026-11-22: west v1.5.0, SDK 1.0.1, Zephyr at the pinned commit, `esp32s3_devkitc` board, `qdec` test, `psram-8M`/`flash-16M` snippets present | inline |
| P1 | S1 | Attach the board to WSL2 (usbipd) and see a serial device | board, USB-C data cable | done 2026-11-22: board shows as `/dev/ttyACM0` (`303a:1001`, native USB-Serial/JTAG, not the UART bridge); user is in `dialout` and `plugdev` | `lsusb`, `ls -l /dev/ttyACM0` |
| P2 | S1,S2 | `hello_world` builds, flashes, boot log shows flash size | P1 | done 2026-11-22: "Hello World! esp32s3_devkitc/esp32s3/procpu"; chip detects 16384k flash, default board image header says 8 MB, so `-S espressif-flash-16M` is needed | `west build`/`west flash` + serial log |
| P3 | S1 | PCNT self-loopback test (`qdec`) passes, no external wiring | P2 | done 2026-11-22: qdec_selfloop 14/14 PASS, 0.77 s (with the two changes in L3) | ztest summary |
| P4 | S1,S3 | Known-frequency count: PWM out looped to a PCNT input, gate 100 ms, compare to the set frequency | P2, 1 jumper wire | done 2026-11-22 (GPIO5 -> GPIO6 jumper): counts match the set frequency within +-1-2 counts from 10 kHz to 20 MHz; 40 MHz gives 0 counts (cause not isolated) | serial log in L4 |
| P5 | S1,S3 | Reference-capacitor gain test (RC oscillator or FDC1004) | parts, see purchase list | pending, blocked on RC vs FDC1004 | - |
| P6 | S3 | Record results here and update `hardware/BOM.md` / `hardware/pinout.md` | P3-P5 | pending | - |

## Steps

Run commands in WSL2 from `~/zephyrproject` with the venv active. Paste the output of each step back to the assistant.

### P1 Attach the board

Windows PowerShell (administrator), once: `usbipd list`, then `usbipd bind --busid <BUSID>` and `usbipd attach --wsl --busid <BUSID>`. Use the USB-C port labelled UART on the board (assumption: it goes through the USB-UART bridge and is the simplest for `west flash`). Check in WSL2: `ls /dev/ttyUSB* /dev/ttyACM*` must show a device. Currently none is visible (checked 2026-11-22).

### P2 hello_world

```
cd ~/zephyrproject
west build -p always -b esp32s3_devkitc/esp32s3/procpu zephyr/samples/hello_world
west flash
west espressif monitor
```

Expect: "Hello World! esp32s3_devkitc/esp32s3/procpu". Note the flash size in the boot log. If it is not 16 MB, retry with `-S espressif-flash-16M`. Do not add `psram-8M` (S4).

### P3 PCNT self-loopback

```
west build -p always -b esp32s3_devkitc/esp32s3/procpu zephyr/tests/boards/espressif/qdec
west flash
west espressif monitor
```

Expect all ztest cases PASS. The test drives its own pins, so no wiring is needed (pins: GPIO14, 15, 19, 16/9, 21, 8). It uses GPIO19, which is USB-JTAG; that is fine for a test but not for the final pinout.

### P4 Known-frequency count (the real question for the RC path)

Goal: can the Zephyr PCNT driver count a single-channel rising edge train accurately, and up to what frequency? The `qdec` test is built for quadrature, so this needs a small test app (to be written inline by the assistant once P3 passes). Wiring: one jumper from a PWM-capable pin (not GPIO33-37) to the PCNT input pin. Sweep, for example, 10 kHz, 100 kHz, 1 MHz, 10 MHz. Pass: count over a 100 ms gate equals frequency x 0.1 s within 1 count at the low frequencies, and the error stays bounded at high frequencies. ASSUMPTION: the RC oscillator will run in the kHz-MHz range (to be computed in week 2 from C = 0.586-0.841 pF per unit εr plus stray capacitance). The maximum PCNT input frequency is not yet verified in a datasheet; read it before choosing the oscillator.

### P5 Reference-capacitor gain test

Blocked until RC vs FDC1004 is decided. Measure 2-3 known capacitors in the 1-100 pF range and compare with a LCR meter or the datasheet value. Open point from the earlier check: the Zephyr FDC1004 driver uses a 15 pF / 2^23 scale, 0.9375 of the datasheet gain (SNOSCY5C p.16), so a reference capacitor is needed to know the real gain.

## Outcome to purchase list

ASSUMPTION: all items are generic; verify exact part numbers and 3.3 V compatibility before buying (AGENTS.md rule 7).

| Outcome | What to buy |
| --- | --- |
| Needed for the spike itself (any outcome) | USB-C data cable (not charge-only), 5-10 female-female or male-male Dupont jumper wires, breadboard |
| P5 to measure the gain | C0G/NP0 capacitors with 1-2 % tolerance, about 10 pF, 47 pF, 100 pF (2-3 pieces); access to an LCR meter to read them |
| RC oscillator path chosen (P4 passes) | CMOS Schmitt-trigger or CMOS timer for the oscillator (part to be chosen in week 2), resistor values to be computed, a decoupling capacitor, shielded cable if the probe is remote |
| FDC1004 path chosen | FDC1004 breakout board with I2C and 3.3 V logic (verify the supply range in the datasheet), 4.7 kohm pull-ups if the board has none |
| Zephyr fails (S5) | Nothing extra: ESP-IDF uses the same board and the same parts |

Not decided by this spike: battery (9 V vs Li-Po), LCD, enclosure.

## Log

- L1 2026-11-22 user: "prepara la lista de pasos en odd/tasks y de aigual manera me ayudas tu. necesito hacer las pruebas para decirle amis companeros que deben comprar para la maqueta del proyecto"
- L2 2026-11-22 P0 verified: Zephyr `v4.4.0-15143-g403a7d79adb`, west v1.5.0, SDK `~/zephyr-sdk-1.0.1`, `west espressif` extension available, snippets `flash-16M`/`psram-8M` and test `tests/boards/espressif/qdec` (`esp32s3_devkitc/esp32s3/procpu` allowed) exist. No `/dev/ttyUSB*` or `/dev/ttyACM*` visible, so the board is not attached to WSL2 yet.
- L3 2026-11-22 P1-P3 results. Findings: (a) the board dts sets `zephyr,console = &uart0` (UART bridge port), so over the native USB port nothing prints; it needs an overlay with `zephyr,console`/`zephyr,shell-uart = &usb_serial` AND `&usb_serial { status = "okay"; }` (the node is `disabled` in the board dts; without it the build fails with `__device_dts_ord_79 undeclared` in `uart_console.c`). (b) `qdec` test pin GPIO19 is the USB D- line, so the test was copied out of tree and unit 1 moved to GPIO4 (`PCNT1_CH0SIG_GPIO4`, alias `gpios = <&gpio0 4 ...>`); Zephyr tree untouched. (c) Boot log prints "SHA-256 comparison failed ... Attempting to boot anyway": expected, the image is built without SHA256 digest ("ROM segments are hidden and SHA256 digest is not appended"). (d) Default build uses 8 MB flash; `-S espressif-flash-16M` for the full 16 MB. Build commands: `west build -b esp32s3_devkitc/esp32s3/procpu <app> -S espressif-flash-16M -- -DEXTRA_DTC_OVERLAY_FILE=<usbcons.overlay>` (use `-DDTC_OVERLAY_FILE` only for apps with no board overlay of their own). Scratch files (overlay, qdec copy, builds) live in the session scratchpad and are not durable; recreate from this log. Next: P4 (needs 1 jumper wire and a small app).
- L4 2026-11-22 switched to the UART port (WCH bridge `1a86:55d3`, shows as `/dev/ttyACM0`, group `dialout`): no overlay needed, stock `hello_world` prints and stock `qdec` passes (all PASS, PROJECT EXECUTION SUCCESSFUL), GPIO19/20 stay free. Use this port from now on. P4 app (scratch, throwaway): LEDC PWM 50 % duty on GPIO5 (`LEDC_CH0_GPIO5`) looped to PCNT unit 0 channel A on GPIO6 (`PCNT0_CH0SIG_GPIO6`, `sig-pos-mode = 1`, no filter), legacy sensor API (`sensor_sample_fetch` + `SENSOR_CHAN_ENCODER_COUNT`), two reads separated by `k_busy_wait`, timestamps with `k_cycle_get_32` (240 MHz), gate sized for at most 20000 counts because the PCNT counter is 16-bit. Results (5 repeats each, from the serial log): 10 kHz -> 1000 counts / 100 ms (err -100 to -200 ppm); 100 kHz -> 10000 (-30 to +70 ppm); 1 MHz -> 20002 / 20 ms (0 to -2 ppm); 10 MHz -> 20019-20020 / 2 ms (-37 to +31 ppm); 20 MHz -> 20039 / 1 ms (-12 to -25 ppm); 40 MHz -> 0 counts (either LEDC does not generate it or PCNT does not count it; not isolated). Caveats: (1) the reference is the chip's own clock (LEDC divides the same clock the cycle counter uses), so this proves the counting chain and the +-1 count quantization, not absolute accuracy; absolute accuracy needs an external reference; (2) the ppm figures are dominated by software timestamp jitter, the counts themselves are exact; (3) frequency resolution is 1/gate time (10 Hz at a 100 ms gate), what that means in fF depends on the oscillator design (week 2); (4) the 16-bit counter limits counts per gate to about 32767, so high frequencies need a short gate or overflow handling. Source is in the session scratchpad only (not durable); say if it should be saved in the repo.
