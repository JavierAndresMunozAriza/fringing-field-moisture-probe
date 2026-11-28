# Fringing-Field Moisture Probe

Portable, non-destructive **fringing-field capacitive probe** that estimates moisture in **coffee beans and wood boards**. Course project for Electromagnetic Fields, Universidad Nacional de Colombia.

> **Status: prototype in progress.** The measurement chain, models and display firmware exist and are tested on a host; the probe oscillator is not built yet and **nothing is calibrated**. The firmware refuses to output a moisture value without a calibration source.

## Authors

Electronic Engineering students, Universidad Nacional de Colombia, course Electromagnetic Fields (Campos Electromagnéticos):

- Mateo Alexander Cárdenas Cuesta
- Javier Andrés Muñoz Ariza
- Juan Esteban García Reza

## How it works

Moisture is not measured directly. The chain is:

```
oscillator period -> capacitance (pF) -> relative permittivity (eps_r) -> moisture (%)
                                                       ^                      ^
                                          probe model (CPS formula)   calibration against samples
                                                                      of known moisture
```

Two coplanar copper strips act as a capacitor whose fringing field penetrates the sample. A Schmitt-trigger RC oscillator (74HC14) turns that capacitance into a frequency, and the ESP32-S3 counts it with the hardware pulse counter. A second, fixed-capacitor oscillator is the reference: drift of temperature or supply moves both oscillators equally, and their ratio cancels it.

### Baseline design

| Item | Value |
| --- | --- |
| Electrodes | 2 coplanar copper strips, L = 100 mm, w = 10 mm, gap g = 5 mm |
| Substrate | Acrylic base, thin varnish layer over the electrodes |
| Signal conditioning | 74HC14 Schmitt-trigger RC oscillator (probe + reference) |
| MCU | ESP32-S3-DevKitC-1 N16R8 |
| Display | 2004A 20x4 character LCD over I2C (SSD1306 OLED as an alternative) |
| Power | USB power bank (battery option kept open) |

The preliminary model (Eq. 4 of Delivery 1) gives 0.586 pF per unit eps_r for this geometry; the coplanar-strips conformal formula gives 0.841 pF (ratio 1.44). Both are approximations for a homogeneous half-space sample, not validated results.

## Repository layout

| Path | Contents |
| --- | --- |
| [`firmware/`](firmware/README.md) | Zephyr firmware: pure measurement core, hardware layer, display backends, tests, bring-up tool |
| [`docs/calculos/`](docs/calculos) | Python models (strip capacitance, oscillator) with unit tests |
| [`docs/investigacion/`](docs/investigacion) | Research notes (Spanish) |
| [`hardware/`](hardware) | Bill of materials, pinout, assembly guide, shopping list |
| [`cad/`](cad/README.md) | Enclosure and probe CAD (not started) |
| [`data/`](data) | Raw measurements, append-only |
| [`odd/tasks/`](odd/tasks) | Feature logbooks |
| `Entrega_1_Campos.pdf` | Delivery 1, the source of truth for the design. Kept local and git-ignored because it lists identity numbers; the final report will be published here |

## Quick start

Python models and their tests (standard library only):

```
python3 -I -m unittest discover -s docs/calculos
```

Firmware host tests, board build, flashing and the serial console are described step by step in [`firmware/README.md`](firmware/README.md), including how to set up Zephyr on a new machine. The Zephyr tree is pinned to `v4.4.0-15143-g403a7d79adb`.

## Engineering rules

- **Layering:** capacitance -> permittivity -> moisture math is pure and host-testable; sensor, display and battery are only reached through the hardware layer; all calibration constants live in one place.
- **Units are mandatory** in names and logs (`_pf`, `_mm`, `_mv`, `_pct`, `_hz`).
- **No invented numbers:** every coefficient or reference value cites a source or is marked `ASSUMPTION`.
- **Reviews:** a pre-commit hook (`gga`) reviews staged code against [`AGENTS.md`](AGENTS.md). See [`CONTRIBUTING.md`](CONTRIBUTING.md).

## Known limits

- The probe capacitance is below 1 pF, so stray capacitance can dominate; the oscillator must be soldered next to the electrodes.
- The models assume thin electrodes and a homogeneous sample thicker than the field penetration depth.
- Display contrast at 3.3 V and counting a real oscillator are not verified on hardware yet.

## License

No license has been chosen yet; all rights reserved by the authors until one is added.
