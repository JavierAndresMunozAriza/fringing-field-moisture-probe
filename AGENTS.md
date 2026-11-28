# AGENTS.md — Fringing-Field Capacitive Probe

Project rules for any AI agent working in this repository. Project-specific only; global user rules still apply.

## Project

Course project (Electromagnetic Fields, Universidad Nacional de Colombia). Design of a portable, non-destructive **fringing-field capacitive sensor** to estimate moisture in **coffee beans and wood boards**.

- Source of truth: `Entrega_1_Campos.pdf` (Delivery 1, 2026-10-15). Read it before proposing changes to design or scope.
- Current state: documentation, Python models (`docs/calculos/`), hardware notes (`hardware/`), and a firmware skeleton in Zephyr (`firmware/`: pure core with host tests, hardware layer, uncalibrated). No CAD files or schematics exist yet.

## Baseline design (from Delivery 1)

| Item | Value |
| --- | --- |
| Electrodes | 2 coplanar copper strips, L = 100 mm, w = 10 mm, gap g = 5 mm |
| Substrate | Acrylic base; thin varnish layer over the electrodes |
| Signal conditioning | RC oscillator **or** FDC1004 (undecided) |
| MCU | ESP32 |
| Display | LCD (shows relative permittivity and moisture %) |
| Power | 9 V battery **or** 3.7 V Li-Po (undecided, depends on the conditioning circuit) |
| Enclosure | 3D-printed case |

Preliminary model (Eq. 4): `C ≈ (ε0·εr·L/π)·ln(4w/g)`. Treat it as an approximation for thin coplanar electrodes, not a validated result: for the baseline geometry it gives 0.586 pF per unit εr, while the coplanar-strips conformal formula gives 0.841 pF (ratio 1.44, see `docs/calculos/`; formula still to confirm in the literature).

## Rules

1. **Do not silently decide open choices.** RC oscillator vs FDC1004 and 9 V vs Li-Po are open. Present tradeoffs and let the user decide; never hardcode one as final.
2. **Keep the baseline dimensions** (L, w, g) unless the user asks to change them. If a change is made, state which equations, figures, and tables it invalidates.
3. **Moisture is not measured directly.** The chain is capacitance → permittivity → moisture via **calibration against samples of known moisture**. Never output a moisture value or formula without stating its calibration basis. Do not invent calibration coefficients or reference permittivity values; cite a source or mark them as assumptions.
4. **Units and symbols are mandatory.** Always include SI units (F, V/m, mm, etc.) and keep the symbols from the paper (`C, Q, V, E, ε0, εr, L, w, g`).
5. **Verify physics and numbers before stating them.** Recompute equations and capacitance estimates; show the intermediate steps. State the model's validity limits (thin electrodes, homogeneous sample, sample thickness vs. field penetration depth).
6. **Mark assumptions and unknowns** explicitly (e.g. `ASSUMPTION:`). Do not add requirements the user did not ask for.
7. **Hardware safety.** Flag anything that could damage parts or hurt someone (battery polarity/charging of Li-Po, ESP32 3.3 V logic levels, FDC1004 supply range). Check the datasheet before giving pin or voltage values.
8. **Firmware** (Zephyr on ESP32-S3-DevKitC-1 N16R8): keep the measurement, calibration, and display logic separated so each can be tested without hardware. Calibration data lives in a file or constants block, never scattered in code.

## Code review rules (checked by `gga run` on staged `*.c`, `*.h`, `*.cpp`, `*.hpp`, `*.ino`, `*.py`)

Test files (`*test*`) are exempt from the logging and magic-number rules.

REJECT if:
- Hardcoded secrets or credentials (Wi-Fi SSID/password, tokens)
- Code duplication (violates DRY) or commented-out code blocks left in place
- Magic numbers for pins, timing, thresholds, or calibration coefficients → use a named constant (`#define`, `enum`, `const`)
- Return values ignored where a call can fail (I2C/SPI transfers, `esp_err_t` APIs, allocation)
- Capacitance-to-permittivity or permittivity-to-moisture math calls hardware or SDK APIs; it must be pure functions testable on a host
- Sensor, display, or battery access goes around its driver layer instead of through it
- Calibration constants are scattered across files instead of living in one place
- A physical value in a name or log has no unit (use `_pf`, `_mm`, `_mv`, `_pct`)
- A moisture percentage is produced without a calibration source
- Floating-point values are compared with `==`
- Firmware logs through raw `printf` instead of a leveled log layer (INFO, DEBUG, WARNING, ERROR)
- Blocking calls, dynamic allocation, or logging inside an ISR; ISR-shared variables not `volatile` or protected
- Busy-wait loops without justification where a timer or sleep would do

PREFER:
- `static` for file-local functions and variables
- Fixed-width types (`uint32_t`, `int16_t`) for hardware and timing values

## Language

- **Academic deliverables** (papers, reports, slides, research notes in `docs/investigacion/`): Spanish, IEEE-style for papers, as in Delivery 1.
- **Code, identifiers, comments, commit messages, and these rules**: English.
- Direct replies follow the user's language.

## Deliverables and timeline

4-week plan: (1) literature and target permittivity/moisture values, (2) field model, calculations, and electronics design, (3) build probe and assemble, (4) measurements, calibration, and error analysis. Keep new artifacts aligned with the week they belong to.

## Repository conventions

- Git repo on branch `main`. Conventional commits; commit only when the user asks.
- Keep source documents (PDF) untouched; never edit or overwrite `Entrega_1_Campos.pdf`. It is git-ignored on purpose (it lists identity numbers): keep it local, never `git add -f` it.
- `*:Zone.Identifier` files (Windows download metadata) are gitignored; do not read or delete them without being asked.
- Folder layout: `docs/` (`investigacion/` research notes, `calculos/` Python models and tests), `cad/` (3D models), `hardware/` (schematics, BOM), `firmware/` (ESP32 code), `data/` (measurements), `odd/tasks/` (feature task logbooks). Ask before adding other top-level folders.
- Python models run with `python3 -I -m unittest discover -s docs/calculos`.
- Firmware core host tests and board builds: see `firmware/README.md` (Zephyr, `native_sim/native/64` for the core tests).
- Measurement data (`data/`) is raw and append-only: never overwrite, always record sample type, date, and conditions.
