## What and why

<!-- One or two sentences: the change and the reason. -->

## Checks

- [ ] Python models: `python3 -I -m unittest discover -s docs/calculos`
- [ ] Firmware host tests (if `firmware/` changed), see `firmware/README.md`
- [ ] Board build (if hardware-facing firmware changed)
- [ ] Docs, `hardware/BOM.md` and `hardware/pinout.md` updated where affected

## Project rules

- [ ] Physical values carry units; no invented coefficients (cited or marked `ASSUMPTION`)
- [ ] No moisture value without a calibration source
- [ ] Baseline dimensions (L, w, g) unchanged, or the invalidated equations are listed

## Not verified

<!-- Anything that could not be tested (for example, needs the hardware). -->
