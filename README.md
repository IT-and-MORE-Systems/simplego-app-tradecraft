<p align="center"><img src=".github/assets/simplego_tradecraft_banner.png" alt="SimpleGo Tradecraft" width="100%"></p>

<h1 align="center">SimpleGo Tradecraft</h1>

<p align="center"><strong>An offline signal book for emergencies and field work: tables, signs and phrases you can open when there is no network.</strong></p>
<p align="center">Eight sections, from a hex board and the tap code to ground-to-air symbols, the alpine distress signal and emergency phrases in 30 languages. No network, no radio, no account.</p>

<p align="center">
  <img src="https://img.shields.io/badge/license-AGPL--3.0-blue" alt="License AGPL-3.0">
  <img src="https://img.shields.io/badge/version-0.1.0--alpha-orange" alt="Version 0.1.0-alpha">
  <img src="https://img.shields.io/badge/platform-PC%20%7C%20ESP32--P4%20(planned)-lightgrey" alt="Platform">
</p>

## State

**The core and the screens are tested on a PC; the SimpleGo Phone builds them as an App.** The folder `phone/` connects the App to the Phone's App host, and the Phone firmware takes this repository as an ESP-IDF component. The App is meant to run on every SimpleGo device that supports it. Its id is `simplego.tradecraft`.

## What it is

Tradecraft is a reference and a practice book. It looks things up, shows them large, and lets you send and receive simple signals by eye and by hand. It never calls, sends or stores anything.

| # | Section | What it does |
|---|---|---|
| 1 | Hex board | 16 hex characters (0 to F) on a ring. Text is sent as UTF-8 bytes, two characters per byte, high half first: the App highlights the characters one after another at a pace you set. To receive, you tap the characters you saw. Invalid UTF-8 is shown, never hidden. This convention is the App's own, there is no standard for it |
| 2 | Tap code | The 5x5 Polybius square. C and K share a cell and a K is sent as C. Pauses in units of 200 ms: tap 1, row to column 3, letter 7, word 14. With a trainer |
| 3 | Ground to air | The five ICAO Annex 12 survivor symbols (V, X, N, Y and the arrow). More symbols from the 1957 US Army field manual, clearly marked as not ICAO. Symbols laid by rescue units. Body signals, drawn by us from approximate arm angles |
| 4 | Alpine distress | Six signals per minute, one every 10 s, then a one minute pause, repeated. The answer is three per minute, one every 20 s. Each signal is a one second flash on the screen |
| 5 | Spelling alphabet and radio words | The ICAO spelling alphabet (official spellings Alfa and Juliett), the digits, and 22 radio procedure words with the standard each one comes from |
| 6 | Semaphore and maritime flags | The flag semaphore alphabet and the single letter flags of the International Code of Signals |
| 7 | Emergency phrases | 15 phrases in 30 languages. Every language is marked "checked by a native speaker: no" and the App shows that status. A script without a font in the build says so |
| 8 | Morse | The ITU-R M.1677-1 table. Practice: key a character, name a pattern. This section is separate from SOS Light |

Every table is a data file in `data/`. The C tables are generated from them, and the tests compare every entry with vectors typed by hand. The sources and editions are in [docs/SOURCES.md](docs/SOURCES.md). No picture and no text passage is copied from any source: facts only, in our own wording, with our own drawings.

## Safety

- **A reference, not a rescue service.** It does not call or alert anyone. See [docs/DISCLAIMER.md](docs/DISCLAIMER.md).
- Every view that flashes keeps at least 400 ms between two light-on edges: at most 2.5 flashes per second, never more than 3 in any second (photosensitivity). The tests check the hex board, the tap code, Morse and the alpine signal.
- No translation is shown as verified until a named native speaker has checked it. See [docs/TRANSLATIONS.md](docs/TRANSLATIONS.md).

## Screens

English and German screenshots of the screens are in [docs/screens/](docs/screens/). The pictures `move-*` show pages, sections and cards on their way: nothing on the page jumps. The Dock in them is a mock of the host's Dock, drawn only for the PC pictures.

## Getting started

Needs CMake 3.16+, a C11 compiler (GCC or Clang; MinGW on Windows works), Ninja, Python 3.11+ with `numpy` and `Pillow` only for the generator scripts, and network access for LVGL on the first configure.

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

`build/shots/` then holds the rendered screens. Core only, without LVGL: `-DTC_BUILD_UI=OFF`. More in [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Documentation

| Document | Content |
|---|---|
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | parts, data flow, clocks, the flash rule, trust boundaries, how correctness is enforced |
| [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) | build, tests, regenerating tables, icons and fonts, adding a table entry |
| [docs/SOURCES.md](docs/SOURCES.md) | every table with its source, edition, verification and test |
| [docs/TRANSLATIONS.md](docs/TRANSLATIONS.md) | status of the 30 phrase languages and how to check one |
| [docs/FONTS.md](docs/FONTS.md) | the typefaces and the subset fonts |
| [docs/LEGAL.md](docs/LEGAL.md) | third-party components and their licences |
| [docs/DISCLAIMER.md](docs/DISCLAIMER.md) | disclaimer (EN/DE) |
| [docs/TRADEMARK.md](docs/TRADEMARK.md) | trademark notice and name check (EN/DE) |
| [SECURITY.md](SECURITY.md) | how to report a vulnerability |
| [CONTRIBUTING.md](CONTRIBUTING.md) | how to contribute |

## Contact

| News channel | Group | Founder and support |
|:---:|:---:|:---:|
| [<img src="docs/contact/simplex-kanal.svg" width="180" height="180" alt="QR code: the SimpleGo news channel">][sg-news] | [<img src="docs/contact/simplex-gruppe.svg" width="180" height="180" alt="QR code: the SimpleGo group">][sg-group] | [<img src="docs/contact/simplex-support.svg" width="180" height="180" alt="QR code: the support address of SimpleGo">][sg-support] |
| `#simplego.simplex` | &nbsp; | `@simplego.simplex` |
| [Open the channel][sg-news] | [Join the group][sg-group] | [Write to us][sg-support] |

Scan a code with your SimpleX app, or tap it on your phone.

[sg-news]: https://smp4.simplexonflux.com/c#k-5ZDtZWNKbvOpMvRNLEGkws84DUOHPcvNyI-VXyUI8
[sg-group]: https://simplex.chat/contact#/?v=6-7&smp=smp%3A%2F%2F0YuTwO05YJWS8rkjn9eLJDjQhFKvIYd8d4xG8X1blIU%3D%40smp8.simplex.im%2FPxFYWd6gAHWedV55Px57s4bqMCQJ2yaY%23%2F%3Fv%3D1-4%26dh%3DMCowBQYDK2VuAyEAz5Z0guqZA91GW24I5PMDsZ7XLE7EyJvWqz6vEfb43jE%253D%26q%3Dc%26srv%3Dbeccx4yfxxbvyhqypaavemqurytl6hozr47wfc7uuecacjqdvwpw2xid.onion&data=%7B%22groupLinkId%22%3A%22NheijkfEMCzqWf2RqcZMnQ%3D%3D%22%7D
[sg-support]: https://smp2.simplexonflux.com/a#VhqppgHfOMLuyUmXNxm6S3wk5WRm5_8fFKM5YBoyD7w

## Licence

| Part | Licence |
|---|---|
| Our code (`core`, `ui`, `ports`, `tests`, `tools`), the data files and the generated images | GNU AGPL-3.0 ([LICENSE](LICENSE)) |
| Inter typeface (`ui/fonts`, glyph data) | SIL Open Font License 1.1 (`ui/fonts/OFL-Inter.txt`) |
| Noto Sans Arabic, Hebrew and JP subsets (`ui/fonts`, glyph data) | SIL Open Font License 1.1 (`ui/fonts/OFL-Noto.txt`) |
| LVGL (fetched at build time) | MIT |

See [docs/LEGAL.md](docs/LEGAL.md).

## Acknowledgments

The signals in this App were written down by others long before us. We thank ICAO (Annex 10 and Annex 12), the ITU (Radio Regulations and Recommendation ITU-R M.1677-1), the IMO and the International Code of Signals, and the Alpine clubs and rescue services (among them the DAV and the SAC) whose public leaflets describe the alpine distress signal. We use their facts, not their text or pictures, and none of them has reviewed or endorsed this App. Thanks also to [LVGL](https://github.com/lvgl/lvgl) for the graphics library, to [Inter](https://github.com/rsms/inter) by Rasmus Andersson, and to the [Noto](https://github.com/notofonts) project for the Arabic, Hebrew and Japanese glyphs.

---

<p align="center">
  <i>SimpleGo is an independent open-source project by IT &amp; MORE Systems, Recklinghausen, Germany.</i><br>
  <i>It is not affiliated with or endorsed by any third party. See <a href="docs/DISCLAIMER.md">docs/DISCLAIMER.md</a> for full legal notices.</i>
</p>
