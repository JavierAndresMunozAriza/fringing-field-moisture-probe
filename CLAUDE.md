@AGENTS.md

# CLAUDE.md

Shared project rules live in `AGENTS.md` (imported above), including the `gga` code review rules. This file only adds Claude Code specifics. Commands run from Bash in WSL2 (Ubuntu).

## Work rules

- Read `docs/` and `Entrega_1_Campos.pdf` for context before planning.
- Plan in plan mode (Opus 5.5) and make every change outside plan mode (Sonnet 5.5). `.claude/settings.json` sets `opusplan`, which switches between them automatically. A subagent that writes files runs with `model: sonnet`.
- Small tasks (a calculation, a doc paragraph, one code file) stay inline; no feature documents or subagents.
- For physics or electronics claims (permittivity of coffee/wood, FDC1004 or ESP32 specs), verify with a datasheet or primary source. Use context7 for SDK docs (ESP-IDF, Arduino-ESP32).
- Never edit CAD or EDA binaries by hand; record hardware changes in `hardware/BOM.md` or `hardware/pinout.md`.
- When a compile fails, read the full compiler log.
- Build and flash the firmware only with the manual sequence in `firmware/README.md` (usbipd, `source ~/zephyrproject/zephyr/zephyr-env.sh`, `west build`, `west flash -r esp32`, `tio`), never with wrapper scripts, so the user can repeat it on another machine. Keep that README as the single source of the procedure.

## Before committing

1. Review the staged diff and stage only what the task needs.
2. Run the checks for what changed: `python3 -I -m unittest discover -s docs/calculos` for the models, and the host tests for `firmware/` (see `firmware/README.md`).
3. Never use `--no-verify` (or `-n`, or a `core.hooksPath` override). The pre-commit hook runs `gga run` and must review every staged code file against `AGENTS.md` using the `claude` provider. It blocks on violations but does not fix them: fix the findings, stage again, and retry. Commits with no matching files pass with a warning. A Claude Code hook (`.claude/hooks/block-no-verify.sh`) rejects any `git commit` that tries to skip it.

The hook lives in `.git/hooks/`, so a new clone needs `gga install`. Commit messages use Conventional Commits, in English. Commit only when the user asks.

## Where the sources disagree

Do not assume either side. Ask when the answer affects the work.

- **Undecided hardware:** RC oscillator vs FDC1004, and 9 V vs Li-Po. Decision expected in Week 2.
- **Firmware toolchain: Zephyr** (decided 2026-11-22 after the one-day spike, `odd/tasks/toolchain-spike.md`). Pinned at `v4.4.0-15143-g403a7d79adb` (`~/zephyrproject`). Board: ESP32-S3-DevKitC-1 N16R8, target `esp32s3_devkitc/esp32s3/procpu`, build with `-S espressif-flash-16M`. ESP-IDF stays the fallback; do not switch without a failing spike result. See `firmware/README.md` for build, flash and host-test commands.

## Memory

Engram project key: `sonda_capacitiva_de_campo_marginal`. Save durable decisions there (RC vs FDC1004 outcome, calibration results).
