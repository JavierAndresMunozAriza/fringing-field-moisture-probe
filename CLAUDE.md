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

## Before committing

1. Review the staged diff and stage only what the task needs.
2. Run the checks for what changed (host tests for `firmware/` once they exist).
3. Commit without `--no-verify`. The pre-commit hook runs `gga run`, which reviews staged code files against `AGENTS.md` using the `claude` provider. It blocks on violations but does not fix them: fix the findings, stage again, and retry. Commits with no matching files pass with a warning.

The hook lives in `.git/hooks/`, so a new clone needs `gga install`. Commit messages use Conventional Commits, in English. Commit only when the user asks.

## Where the sources disagree

Do not assume either side. Ask when the answer affects the work.

- **Undecided hardware:** RC oscillator vs FDC1004, and 9 V vs Li-Po. Decision expected in Week 2.
- **Firmware toolchain:** not chosen yet (ESP-IDF, Arduino-ESP32, or other). Do not scaffold firmware until it is.

## Memory

Engram project key: `sonda_capacitiva_de_campo_marginal`. Save durable decisions there (RC vs FDC1004 outcome, calibration results).
