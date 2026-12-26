# Architecture

SimpleGo Tradecraft (`simplego.tradecraft`) is an offline signal book: eight sections of tables, signs, practice and phrases that need no network, no radio and no account. It is meant to run on every SimpleGo device that supports it.

This repository holds the App core, its data, its screens and a PC renderer, built and tested on a PC, and in `phone/` the adapter that makes it an App of the SimpleGo Phone.

## Parts

| Part | Folder | What it does |
|---|---|---|
| Common | `core/include/tc_common.h` | the injected clock type, the elapsed-time helper that survives a 32 bit wrap, the flash rate constants |
| UTF-8 | `core/src/tc_utf8.c` | strict reading and writing (RFC 3629): overlong forms, surrogates, values above U+10FFFF, stray and truncated bytes are errors, never repaired |
| Signal sequence | `core/src/tc_seq.c` | a signal as a list of on and off segments in units, and a player that walks it on an injected clock; the unit is 200 ms and cannot go lower |
| Hex board | `core/src/tc_hex.c` | text to hex characters and back, with the framing (START, BYTES, END), and the sender that says which character is lit at which time |
| Tap code | `core/src/tc_tap.c` | the 5x5 square, the C and K rule, the pause rules, text to pairs and back, the tap sequence |
| Morse | `core/src/tc_morse.c` | the ITU-R M.1677-1 table, text checks, text to a sequence, reverse lookup, the practice quiz and the key classifier |
| Alpine | `core/src/tc_alpine.c` | the distress and answer timer on an injected clock |
| Tables | `core/src/tc_tables.c` | GENERATED: Morse, spelling alphabet and digits, radio words, ground-to-air symbols, body signals, aircraft replies |
| Phrases | `core/src/tc_phrases.c` | GENERATED from `data/phrases.json`: 15 phrases in 30 languages with their check status |
| Texts | `core/src/tc_texts.c`, `tc_i18n.c` | GENERATED from `data/ui_texts.json`: the English and German texts of the screens |
| App controller | `core/src/tc_app.c` | which page is open, the tab of each section, the language, the hex pace, the chosen phrase language; the chevron rule (a section goes back to the start page, the start page closes the App) |
| Screens | `ui/` | LVGL 9.6.0 screens for the sections, 480x800 portrait, black with a gold accent; the custom drawn objects (the Morse pattern row, the ground symbols and the body figures) are in `ui/tc_draw.c` |
| Dock mock | `ui/tc_dock_mock.c`, images from `tools/gen_dock.py` | a copy of the host's Dock (starry sky, GO with its chevrons, the two side handles) built from the Dock reference of template release 1, so that the PC pictures show the whole screen as the real Phone draws it. It is a mock of the host part, not part of the App. The scenario checks every value of the reference (`dock-check.md` next to the pictures) |
| PC renderer | `ports/pc/` | `tc_render`: renders the screens in English and German to PNG with LVGL, drives the real widgets with synthetic touches and fails if a gesture does not do what the design says |
| Tools | `tools/` | the generators for the tables, icons, images and fonts, and a font cost measurement |

The data in `data/` has one file per table (`morse.json`, `tap_code.json`, `radio_words.json`, `ground_air.json`, `body_signals.json`, `alpine.json`, `phrases.json`) plus `ui_texts.json` and `ui_content.json` for the texts. The data files of the semaphore alphabet and the International Code of Signals flags are not in the repository yet: they are being researched and follow the same rules as every other table (see [SOURCES.md](SOURCES.md)).

## Data flow

```
data/*.json --tools/gen_tables.py--> core/src/tc_tables.c, tc_texts.c, tc_texts.h   (committed)
data/phrases.json --tools/gen_fonts.py--> ui/fonts/*.c   (the glyphs the phrases use)

text or touch --> LVGL widget --> tc_app + core module --> view struct --> LVGL draws it
                                        ^
                                  injected clock
```

The UI draws and forwards touches. Every decision is made in the core and is tested without any drawing: what a text is checked for, which character is lit at a given time, what a received list decodes to, which signal of the alpine cycle is showing. A core module never draws and never calls the platform. It is asked for a view (`tc_hexplay_poll`, `tc_seqplay_poll`, `tc_alpine_poll`, `tc_key_poll`) and the UI paints what the view says.

Examples:

- Send on the hex board: the text is checked as UTF-8 and encoded to characters (`tc_hex_encode`), the sender is started with a period and walks START, the characters and END on the clock, and the UI lights the ring position of the view's `nibble`.
- Receive on the hex board: the taps are collected as values 0 to 15 and decoded (`tc_hex_decode`). A byte that is not valid UTF-8 is written as U+FFFD and counted, so the screen shows that something is wrong instead of hiding it.
- Tap code and Morse: the text is checked, built into a `tc_seq_t`, and a `tc_seqplay_t` says when the light is on.

## Injected clocks

Every module that depends on time takes a function `uint32_t now(void *ctx)` in milliseconds, free running, 32 bit, allowed to wrap. Nothing in the core reads a hardware or operating system clock. The tests give them a clock they move by hand, so a timeline of minutes runs in microseconds and the expected times are written by hand next to it. The PC renderer does the same with a counter it advances between frames. On a device the host passes its own tick.

## No allocation in the core

The core is plain C11. It does not allocate, it includes no platform header and it does not know LVGL. All buffers have a fixed size known at compile time (`TC_HEX_MAX_BYTES`, `TC_TAP_MAX_CHARS`, `TC_MORSE_TEXT_MAX` are 64; a sequence holds at most `TC_SEQ_MAX_SEGS` segments). A text that is too long is refused with a status, never cut. The core is built with `-Wall -Wextra -Wshadow -Wconversion -Werror`.

## The flash rule

Every view that flashes keeps at least `TC_MIN_ONSET_MS` (400 ms) between two light-on edges. That is at most 2.5 flashes per second on average and never more than 3 in any one second. The rule is met by construction and then tested:

- A sequence unit is 200 ms and `tc_seqplay_start` raises a shorter request to 200 ms. The shortest light-plus-dark pair of Morse (a dot and its gap) and of the tap code (a tap and its gap) is two units, 400 ms.
- The hex board period is limited to at least `TC_HEX_PERIOD_MIN_MS` (450 ms) per character, and the pace steps of the App controller stay inside it.
- The alpine signal is a one second flash every 10 s (distress) or every 20 s (answer), far below the limit.
- `tests/test_flash.c` plays the hex board, the tap code, Morse and the alpine signal on injected clocks, collects the light-on edges and fails if two are closer than 400 ms or if more than three fall in any window of one second.

The Morse key classifier measures what the user does with a key; it does not produce light.

## Trust boundaries

- **No network.** There is no network code in this repository. Nothing is sent.
- **Little storage.** No history and no texts. On the Phone the App keeps the hex board's pace and repeat and the phrase chosen with its language, sealed with the profile; Remove deletes them. Nothing leaves the device.
- **No secret.** There is no key, no account and no identifier in the App.
- **Untrusted input** is what the user types or taps: a text for the hex board, the tap code or Morse (checked as UTF-8, limited to 64, each character looked up, a refusal carries the offset and the code point), a list of received hex characters (a value above 15 is refused, an odd count is reported, invalid UTF-8 is marked) and a stream of key presses (more signals than any character has is flagged as an overflow, not dropped).
- **Compiled-in data** (the tables, the texts, the phrases) is trusted only because it is generated from `data/` and checked against sources by the tests. It is read-only.
- **The host** draws the Dock and passes touches and the clock to the App. On the Phone the App asks one thing that changes the device: while a signal flashes, the automatic lock waits, and falls due when the signal ends.

## Morse and SOS Light

Section 8 offers the Morse table and two practice modes inside Tradecraft. It is separate from SOS Light, the light signal App. No button opens SOS Light from the Morse section yet, because SOS Light does not exist as a host App yet and a switch without a backend is not shown.

## Movements

Nothing on the page changes from one frame to the next (`ui/tc_slide.c`):

| Change | Movement |
|---|---|
| a section opens from the start page | from the right over the start page, which gives way a little, 760 ms |
| back to the start page | away to the right, 680 ms |
| a section of a page (the names under the title) | side by side on one strip, 760 ms; it also follows the finger (640 ms after it), and gives way like rubber at the ends |
| the line under the names | goes along: its front edge runs ahead, its back edge follows; the names blend |
| a detail card, the list of languages | from below, 760 ms, and down again, 680 ms |
| another phrase, another question in the practices, the other alpine signal | the old one out to the left, the new one in, 420 ms |
| a choice (a button of a group) | its colours blend, 280 ms |

What goes and what comes are taken as pictures, and the pictures slide: a page of 26 drawings is not drawn again in every frame. Whatever takes time happens before the first frame, while the old page stands. A section is built (10 to 540 ms on the Phone) one at a time while the start page stands untouched, or else right before it slides in. While the page moves it takes no touch and no signal plays; a finger that moves the page presses nothing. Without memory for the pictures the change shows at once.

## On the SimpleGo Phone

`phone/tc_phone.c` is the App's descriptor for the Phone's App host: its page (480 x 708 above the Dock), the on-screen keyboard for the three text fields, the settings it keeps, the host's way back (the same as the chevron) and the button "Open SOS Light" on the Morse table, shown only while SOS Light is installed and active. GO's hold stays the host's (the security centre). A lock closes the page at once and what was typed is overwritten.

## How correctness is enforced

A wrong table in a signal book is worse than none, so correctness is built into the process, not left to care:

1. **One source of truth.** Every table is a data file in `data/*.json` that records its sources, the editions, how it was verified and where sources disagree. The C tables are generated from it by `tools/gen_tables.py`, and the output is committed.
2. **Stale output fails.** `python tools/gen_tables.py --check` fails if a committed generated file differs from what the data would produce. CI runs it before the build.
3. **Independent expected values.** The tests compare every entry with vectors typed by hand from the sources in `tests/vectors/` (the Morse table from ITU-R M.1677-1, the tap code square, the ICAO spelling alphabet, the ICAO ground symbols), not with values taken from our own code or our generated tables. Where no vector file exists (for example the alpine timing) the expected timelines are written by hand in the test. [SOURCES.md](SOURCES.md) lists, for every table, what it was checked against.
4. **Structure checks.** The tests also check what a vector cannot: both languages present for every text, drawings inside their box, no duplicate id, a symbol from a single source is not shown, 30 languages in the planned order, none of them marked as checked.
5. **Round trips.** Hex and tap code encode and decode back to the text, with the UTF-8 edge cases (overlong forms, surrogates, truncated sequences, multi-byte characters).
6. **Honest status.** Facts that are uncertain stay marked as uncertain in the data and in the screens: the field-manual symbols are labelled as not ICAO, the body signal angles as approximate, every translation as not checked by a native speaker.
7. **Three tests run in CI** on Ubuntu 24.04 and on Windows (MinGW): `core` (`tc_tests`), `ui_scenario` (`tc_render`) and `arabic_forms_current`.
