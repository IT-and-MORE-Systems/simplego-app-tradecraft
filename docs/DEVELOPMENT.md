# Development

## Build and test

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

The first configure fetches LVGL 9.6.0 (a shallow git clone, the version the Phone firmware locks). To use a local copy: `-DFETCHCONTENT_SOURCE_DIR_LVGL=/path/to/lvgl -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.

Core only, without LVGL and without the renderer: `cmake -S . -B build -G Ninja -DTC_BUILD_UI=OFF`. The tests of the core are built unless you pass `-DTC_BUILD_TESTS=OFF`.

Platforms: Windows with MinGW-w64 GCC and Ninja, and Ubuntu 24.04 with GCC 13. Both are built in CI.

Three tests run:

| ctest entry | Program | What it does |
|---|---|---|
| `core` | `tc_tests` | UTF-8 reading and writing, hex board encode, decode and sender, tap code, Morse table and timing, the Morse practice quiz and key classifier, the alpine timer, the flash rate of every flashing view, every table against the hand-typed vectors, the phrase table, the texts and the App controller. All clocks are injected. `--table FILE` writes every checked row as a markdown table (expected, ours, result) |
| `ui_scenario` | `tc_render` | renders the screens in English and German to PNG, drives the real widgets with synthetic touches, and checks that the gestures do what the design says. It also checks every value of the Dock reference against the drawn Dock (`dock-check.md`) that every character of every phrase has a glyph in its font, and that the final `!`, `?` or `.` of every right-to-left phrase is drawn at the left end of the line (the phrase is drawn with and without it and the pictures are compared). `tc_render --rtl-sheet DIR` writes contact sheets of all right-to-left phrases for looking at them. It exits non-zero if the UI does not behave |
| `arabic_forms_current` | `tc_render --arabic-forms` | the list of Arabic characters in `data/arabic_forms.txt` (what the fonts are trimmed to) is what LVGL's shaper really produces for the phrases today |

The test vectors are in `tests/vectors/`. They are typed by hand from the sources, never generated from our code (see [SOURCES.md](SOURCES.md)).

## Screenshots

`tc_render OUTPUT_DIR` writes the pictures of the screens (480 x 800, portrait). `ctest` runs it with `build/shots` as the folder. The committed set is in `docs/screens/`. The Dock in the pictures is the mock in `ui/tc_dock_mock.c`.

## Regenerating tables

Every table is a data file in `data/*.json`. The C tables and the texts are generated from them, and the output is committed:

```sh
python tools/gen_tables.py           # writes core/src/tc_tables.c, core/src/tc_texts.c, core/include/tc_texts.h
python tools/gen_tables.py --check   # fails (exit code 1) if a committed file is stale
```

`gen_tables.py` also stops with an assertion if the data and the texts disagree: for example a ground symbol with no drawing, or a radio word that is not in the research data.

## Regenerating icons, images and fonts

The generated files are committed. The scripts make them reproducible:

```sh
pip install -r tools/requirements.txt      # numpy, Pillow
python tools/gen_icons.py                  # assets/icons/*.png, drawn from code
python tools/gen_assets.py                 # ui/images/*.c from the PNGs

npm install lv_font_conv@1.5.3
python tools/gen_fonts.py INTER_DIR NOTO_DIR LV_FONT_CONV   # ui/fonts/*.c
python tools/font_cost.py LV_FONT_CONV OUTPUT_MD [SCRIPT=FONT_FILE ...]

python tools/gen_dock.py SPACE_GROTESK_VARIABLE_TTF   # the images of the Dock mock (assets/dock/*.png), then gen_assets.py
build/ports/pc/tc_render --arabic-forms data/arabic_forms.txt   # which Arabic characters LVGL really draws; then gen_fonts.py
```

`gen_fonts.py` arguments:

- `INTER_DIR` holds `Inter-Regular.ttf`, `Inter-Medium.ttf` and `Inter-SemiBold.ttf` from https://github.com/rsms/inter.
- `NOTO_DIR` holds `NotoSansArabic-Bold.ttf`, `NotoSansHebrew-Bold.ttf` and `NotoSansJP-Bold.otf` from https://github.com/notofonts.
- `LV_FONT_CONV` is the `lv_font_conv` executable, for example `node_modules/.bin/lv_font_conv`.

It writes the Inter fonts for the screens, the big fonts of the hex board, and one subset font per script holding exactly the characters that `data/phrases.json` uses. Run it again after every change of a phrase, or the new characters will be missing. The licences of the fonts are in `ui/fonts/OFL-Inter.txt` and `ui/fonts/OFL-Noto.txt`; see [FONTS.md](FONTS.md).

`font_cost.py` is a measuring tool only: it generates a phrase font per script and adds up what the C file puts into flash. Scripts without a font of their own can be measured with a font of similar design, only for sizing. Nothing it makes is kept or shipped.

## Continuous integration

`.github/workflows/build.yml` runs on every push to `main` and on every pull request, on Ubuntu 24.04 and on Windows (MSYS2 UCRT64 with MinGW): `python tools/gen_tables.py --check`, configure, build, `ctest`. The Ubuntu job uploads the rendered screens as an artifact.

## Adding a table entry

1. Find the source. Note the standard or manual, the edition and the page or section. Read it yourself; do not copy text or a picture.
2. Add the entry to the data file in `data/` (and the texts to `data/ui_content.json` or `data/ui_texts.json` if the screen shows it). Record the source and `verified_by` as the neighbouring entries do, and record any disagreement between sources and how you resolved it.
3. Run `python tools/gen_tables.py`.
4. Add the expected value to the hand-typed vector file in `tests/vectors/` from the source, not from the generated table. If the table has no vector file, extend the test that holds its expected values and write them by hand.
5. Update the count in the test if the table has one (the tests check how many symbols, signals and languages exist).
6. If a phrase changed, run `tools/gen_fonts.py` again.
7. Update [SOURCES.md](SOURCES.md) if a source, an edition or a known disagreement changed.
8. Build and run `ctest`. For a change that shows on a screen, look at the new pictures in `build/shots`.

For a new phrase language, add it to `data/phrases.json` with `native_speaker_checked` set to `false`, then follow [TRANSLATIONS.md](TRANSLATIONS.md).

## On the Phone

The root `CMakeLists.txt` hands over to `phone/component.cmake` when ESP-IDF builds it (`ESP_PLATFORM`): `core/`, `ui/` without the Dock mock, the App's images and fonts, and `phone/`. The Phone (`main/idf_component.yml`) takes the repository as a component pinned to a commit; its `CONFIG_SIMPLEGO_APP_TRADECRAFT` leaves it out of a build. The App brings all its fonts: the Phone's Inter fonts of the same sizes carry fewer kerning pairs, and with them a line wrapped where it does not on the PC. The Phone builds LVGL with right-to-left text and Arabic shaping (`CONFIG_LV_USE_BIDI`, `CONFIG_LV_USE_ARABIC_PERSIAN_CHARS`), which the phrase section needs. LVGL 9.6.0 is the version the Phone locks. Its variables go to external RAM (`phone/linker.lf`) where the host allows that.
