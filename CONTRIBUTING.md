# Contributing

## Before you start

- Read [`AGENTS.md`](AGENTS.md): design baseline, open decisions and the code review rules.
- Open choices (RC oscillator vs FDC1004, power source) are not decided silently: present the tradeoffs first.
- Keep the baseline electrode dimensions unless the change states which equations, figures and tables it invalidates.

## Workflow

1. Branch from `main` (`feat/...`, `fix/...`, `docs/...`).
2. Make one coherent change with its tests and docs.
3. Run the checks for what you changed:
   - Python models: `python3 -I -m unittest discover -s docs/calculos`
   - Firmware host tests: see [`firmware/README.md`](firmware/README.md)
4. Commit with [Conventional Commits](https://www.conventionalcommits.org/) in English (`feat(firmware): ...`, `docs(hardware): ...`, `fix(core): ...`).
5. Open a pull request using the template.

## Commit hook

The pre-commit hook runs `gga run` and reviews staged `*.c`, `*.h`, `*.cpp`, `*.hpp`, `*.ino` and `*.py` files against `AGENTS.md`. A new clone needs `gga install`. Do not bypass it (`--no-verify`): fix the findings, stage again and retry.

## Conventions

- Code, identifiers, comments and commit messages: English. Academic deliverables: Spanish.
- Moisture values are never produced without a calibration source.
- Measurement data in `data/` is raw and append-only: never overwrite; record sample type, date and conditions.
- Never edit `Entrega_1_Campos.pdf`, and never edit CAD or EDA binaries by hand; record hardware changes in `hardware/BOM.md` or `hardware/pinout.md`.

## Secrets and personal data

- Never commit credentials, API keys, tokens, `.env` files or identity numbers. `.gitignore` blocks the usual files; GitHub secret scanning and push protection are enabled on the repository.
- Names of the authors are public on purpose. Identity numbers, grades and private correspondence are not: keep them in git-ignored files (`personal/`, `*_privado.*`).

