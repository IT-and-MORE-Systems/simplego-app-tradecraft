# Legal overview

## Documents

| Document | Content |
|---|---|
| [../LICENSE](../LICENSE) | GNU Affero General Public License 3.0, for our code |
| [DISCLAIMER.md](DISCLAIMER.md) | disclaimer, English and German |
| [TRADEMARK.md](TRADEMARK.md) | trademark notice and name check, English and German |
| [SOURCES.md](SOURCES.md) | the sources and editions of every table |
| [TRANSLATIONS.md](TRANSLATIONS.md) | the status of the translated phrases |
| [FONTS.md](FONTS.md) | the typefaces |
| [../SECURITY.md](../SECURITY.md) | how to report vulnerabilities |

## Our code and data

`core/`, `ui/` (except the generated fonts), `ports/`, `tests/`, `tools/` and the data files in `data/`: AGPL-3.0-only, Copyright IT and More Systems.

The images (`assets/`, `ui/images/`) are drawn by the scripts in `tools/` from nothing but code. The ground symbols and the body figures are our own drawings, made of lines from numbers in `data/`. They contain no photograph and no third-party artwork. They are under the same licence as the code.

## Sources: facts, no text or image copied

The tables state facts taken from public standards, regulations, manuals and leaflets. They are named in [SOURCES.md](SOURCES.md): the ITU-R Recommendation M.1677-1, ICAO Annex 10 Volume II and Annex 12, the ITU Radio Regulations, the International Code of Signals, US Army manuals, the alpine club and rescue leaflets named there, and public phrasebooks and official pages used to cross-check the phrases. Facts are not protected by copyright. We copied no text passage and no picture from any of them: every meaning is written in our own words and every drawing is our own. The emergency phrases are written by us and cross-checked against the pages listed per language in `data/phrases.json`. The test vectors in `tests/vectors/` were typed by hand from the sources.

## Third-party components

| Component | Version | Licence | Where | How it is used | Source |
|---|---|---|---|---|---|
| LVGL | 9.6.0 | MIT | fetched at build time, not in the repository | graphics library for the screens and the PC renderer (the version the Phone firmware locks) | https://github.com/lvgl/lvgl |
| lodepng | bundled in LVGL 9.6.0 | zlib | inside LVGL | PNG encoding for the screenshots | https://github.com/lvandeve/lodepng |
| Inter | the files the Phone firmware uses | SIL Open Font License 1.1 | `ui/fonts/` (glyph data compiled to C arrays), licence in `ui/fonts/OFL-Inter.txt` | the App's typeface | https://github.com/rsms/inter |
| Space Grotesk (the word "GO" in the Dock mock) | the variable font file named in `tools/gen_dock.py` | SIL Open Font License 1.1 | only the rendered word as a picture in `assets/dock/go_label.png` (compiled to `ui/images/tc_dock_img_go_label.c`), licence in `assets/dock/OFL-SpaceGrotesk.txt` | the Dock mock only; not part of the App on a device | https://github.com/floriankarsten/space-grotesk |
| Noto Sans Arabic, Noto Sans Hebrew, Noto Sans JP (subsets) | the files named in `tools/gen_fonts.py` | SIL Open Font License 1.1 | `ui/fonts/` (only the glyphs the phrases use, compiled to C arrays), licence and copyright lines (The Noto Project Authors; Adobe Systems Incorporated for Noto Sans JP) in `ui/fonts/OFL-Noto.txt` | the phrase fonts for Arabic and Persian, Hebrew, and Japanese | https://github.com/notofonts |

## Tools only (not distributed)

| Component | Licence | Use |
|---|---|---|
| lv_font_conv 1.5.3 | MIT | generates `ui/fonts/*.c` |
| numpy | BSD-3-Clause | `tools/gen_icons.py`, `tools/gen_assets.py` |
| Pillow | HPND | PNG reading and writing in `tools/` |

Nothing of these tools ships with the App.

The AGPL-3.0 and the licences above are compatible: MIT and zlib are permissive; the OFL permits embedding a font in software, as long as the font itself is not sold on its own and keeps its licence text, which it does. The subset fonts are modified versions of the Noto and Inter fonts (glyph subsets); the OFL allows this and they are not sold on their own.

## Open points

- The semaphore alphabet and the International Code of Signals flags are being researched. Their sources will be added to [SOURCES.md](SOURCES.md) and, if a new component is needed, to the tables above.
- The name check in [TRADEMARK.md](TRADEMARK.md) is a first look, not a legal check.
- The copyright lines in `ui/fonts/OFL-Inter.txt` and `ui/fonts/OFL-Noto.txt` declare no Reserved Font Name. The subset fonts are used only inside the App and are not offered as fonts.
