@AGENTS.md

# CLAUDE.md

Shared project rules live in `AGENTS.md` (imported above). This file only adds Claude Code specifics.

## Claude Code notes

- Git repo on `main` with no commits yet. Create a feature branch before any large implementation; never commit unless asked.
- Small tasks (a calculation, a doc paragraph, one code file) stay inline; no feature documents or subagents.
- When the user asks for analysis of the PDF, re-read the relevant page instead of answering from memory.
- For physics or electronics claims (permittivity of coffee/wood, FDC1004 or ESP32 specs), verify with a datasheet or primary source; use context7 for library/SDK docs (e.g. ESP-IDF, Arduino-ESP32).
- Engram project key: `sonda_capacitiva_de_campo_marginal`. Save durable decisions there (e.g. RC vs FDC1004 outcome, calibration results).
