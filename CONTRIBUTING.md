# Contributing to SimpleGo Tradecraft

Thank you for your interest. Please read the [Code of Conduct](CODE_OF_CONDUCT.md) first.

## Before you start

- Open an issue to discuss larger changes before you write code.
- Security problems go through [SECURITY.md](SECURITY.md), never through a public issue.
- Read [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), above all the parts and how correctness is enforced, and [docs/SOURCES.md](docs/SOURCES.md).

## Types of contributions

Bug reports, documentation fixes, corrections of a table or a translation, tests, and focused code changes are welcome.

## Corrections of a table or a translation

A table that is wrong can mislead someone who relies on it, so corrections are the most valuable contribution. To correct a table:

1. Cite the source and its edition (a standard, a manual, a leaflet, with the page or section). A statement without a source cannot be accepted.
2. Change the data file in `data/*.json`, never the generated C file.
3. Run `python tools/gen_tables.py` and commit the output it writes.
4. Extend the test vectors in `tests/vectors/` by hand, from the source and not from our tables or our code. If the source and our table disagree, say so in the pull request and add the disagreement to [docs/SOURCES.md](docs/SOURCES.md).
5. Run the tests (`ctest --test-dir build --output-on-failure`).

To correct or check a translation, see [docs/TRANSLATIONS.md](docs/TRANSLATIONS.md). A language is marked as checked only with a named reviewer and a date.

Do not copy text or pictures from a source. Facts only, in your own words, and your own drawings.

## Development setup

| Tool | Version |
|---|---|
| CMake | 3.16 or newer |
| C compiler | C11 (GCC 13 on Ubuntu 24.04 and MinGW-w64 GCC 13 are tested) |
| Ninja | recommended |
| LVGL | 9.6.0 (fetched by CMake; the version the Phone firmware locks) |
| Python | 3.11+ with `numpy` and `Pillow`, to regenerate tables, images and fonts |
| Node | only to regenerate the fonts (`lv_font_conv` 1.5.3) |

See [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Coding rules

- The core (`core/`) is plain C11, no allocation, no platform headers, no LVGL. Time comes in through an injected clock, never from the platform.
- The flash rate limit is a safety rule (photosensitivity). A change that lets two light-on edges come closer than 400 ms, or lets more than 3 flashes happen in one second, will not be accepted. Every flashing view is covered by the flash rate test.
- Invalid input is shown, never hidden: a character without a code is refused with a visible hint, and invalid UTF-8 is marked, not repaired in silence.
- Expected test values come from the sources (`tests/vectors/`, typed by hand), not from our own code or our generated tables. Timelines in tests are written by hand.
- Every table is a data file in `data/`. Generated files (`core/src/tc_tables.c`, `core/src/tc_texts.c`, `core/include/tc_texts.h`, `ui/fonts/`, `ui/images/`) are never edited by hand: change the data or the script and run it again. `python tools/gen_tables.py --check` must pass.
- No translation is marked as checked by a native speaker without a named reviewer and a date in `data/phrases.json`.
- New source files carry an `SPDX-License-Identifier: AGPL-3.0-only` line.
- Third-party code must have a licence compatible with AGPL-3.0 and be listed in [docs/LEGAL.md](docs/LEGAL.md).
- English and German texts only in the UI; no em dashes anywhere.

## Commit style

[Conventional Commits](https://www.conventionalcommits.org): `feat:`, `fix:`, `docs:`, `chore:`, `test:`, `refactor:`, with a scope per module where it helps (`feat(core):`, `feat(ui):`, `feat(data):`).

## Pull requests

1. Fork and branch from `main`.
2. Describe what changed and how you checked it (`ctest` output; for UI changes the new screenshots; for a table the source and edition).
3. Link the issue, if any.
4. Keep the pull request to one topic.

By contributing you agree that your contribution is licensed under AGPL-3.0.
