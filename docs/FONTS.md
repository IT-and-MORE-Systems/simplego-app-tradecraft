# Fonts, scripts and what they cost

The project owner decides which scripts go into the Phone build. This page gives the numbers for that decision.

**How the costs were measured.** `tools/font_cost.py` generates, for every script, the font of the phrase screen (44 px, 4 bits per pixel, no compression, no kerning) with `lv_font_conv` 1.5.3 and counts what the C file puts into flash: the glyph bitmaps, the glyph table and the character map. Only the glyphs that the 15 phrases of the script's languages use are included (the 22 px names of the languages in the picker add about 5 to 15 percent). The font file used for each measurement is named in the table. For Korean and Thai the size was measured with a system font of a similar design, for sizing only: nothing of it is stored or shipped, and the font to ship is the Noto Sans family named in the last column (SIL Open Font License 1.1). Chinese and Hindi could not be measured here (the measuring tool cannot read collection files); their numbers are estimates and marked so.

**RAM.** The bitmap fonts are constants in flash and are read in place (execute in place), so they take no RAM. A phrase on screen needs its text in the label (about 100 bytes), the right to left and shaping buffers of LVGL for Arabic, Hebrew and Persian (a few hundred bytes more for one line) and the temporary raster of the glyph being drawn (about 2 KB at 44 px). Nothing here was measured on a device. If a font were copied into PSRAM it would cost its flash size again in PSRAM.

| Script | Languages | Glyphs used | Flash (KB) | Measured with | What the script needs | Font to ship |
|---|---|---|---|---|---|---|
| Latin | en, es, fr, de, it, pt, tr, vi, id, nl, pl, cs, hr, hu, ro, sv, sw, tl | 116 | 39.7 | Inter-Semibold.ttf | none | Inter SemiBold (OFL) |
| Greek | el | 44 | 15.3 | Inter-Semibold.ttf | none | Inter SemiBold (OFL) |
| Cyrillic | ru, uk, bg | 52 | 17.3 | Inter-Semibold.ttf | none | Inter SemiBold (OFL) |
| Arabic | ar, fa | 362 | 172.2 | NotoSansArabic-Bold.ttf | contextual forms and right to left (LVGL has both built in) | Noto Sans Arabic Bold (OFL) |
| Hebrew | he | 28 | 8.1 | NotoSansHebrew-Bold.ttf | right to left only (LVGL built in) | Noto Sans Hebrew Bold (OFL) |
| Han | zh | 50 | about 35 (estimate from the Japanese density) | not measured | none | Noto Sans CJK SC / Noto Sans SC (OFL) |
| Japanese | ja | 72 | 50.6 | NotoSansJP-Bold.otf | none | Noto Sans JP (OFL) |
| Hangul | ko | 62 | 45.2 | malgunbd.ttf | none (syllable blocks are single code points) | Noto Sans KR (OFL) |
| Devanagari | hi | 46 | about 315 as pre-shaped images (15 phrases, 21 KB each at 4 bits per pixel); a font of 7 KB would show the letters but not the conjuncts | not measured | conjuncts and vowel signs need an Indic shaping engine (LVGL has none): pre-shaped phrase images instead | Noto Sans Devanagari (OFL) |
| Thai | th | 42 | 10.7 | LEELAWDB.TTF | vowel and tone marks need mark positioning (LVGL has none): pre-shaped phrase images instead | Noto Sans Thai (OFL) |

**Built into this PC version:** Latin, Greek and Cyrillic (Inter SemiBold), Arabic and Persian (Noto Sans Arabic Bold with all contextual forms), Hebrew (Noto Sans Hebrew Bold) and Japanese (Noto Sans JP Bold): 26 of the 30 languages. The other four, Chinese, Korean, Hindi and Thai, are in the data but have no font here: they show the sentence "This script is not in this build." instead of wrong glyphs.

**What a decision costs (flash, glyph data only, 44 px):**

| Choice | Adds | Total |
|---|---|---|
| Latin, Greek, Cyrillic (22 languages with English) | about 72 KB | 72 KB |
| plus Arabic and Persian | about 172 KB with every contextual form of the Arabic blocks (an estimate of 50 to 60 KB if only the forms these two languages use were kept: not done) | about 244 KB |
| plus Hebrew | about 8 KB | about 252 KB |
| plus Japanese | about 51 KB | about 303 KB |
| plus Chinese | about 35 KB (estimate) | about 338 KB |
| plus Korean | about 45 KB (measured with a system font of similar density) | about 383 KB |
| plus Thai | about 11 KB for the glyphs, but LVGL cannot place the vowel and tone marks: needs pre-shaped images | about 394 KB, or about 300 KB more as images |
| plus Hindi | about 315 KB as pre-shaped images; a font alone cannot form the conjuncts | about 700 KB |

**Shaping.** LVGL 9.6.0 has right to left ordering and Arabic letter shaping built in (both are switched on in `ui/lv_conf.h`); the PC renderer shows Arabic and Hebrew correctly with them. LVGL has no shaping for Indic scripts or for Thai mark positioning. For Hindi and Thai the honest options are pre-shaped phrase images generated once with a real shaping engine, or leaving them out.

**Fonts and licences.** Inter is under the SIL Open Font License 1.1 (`ui/fonts/OFL-Inter.txt`), the Noto subsets too (`ui/fonts/OFL-Noto.txt`). Only the glyphs the App uses are in the generated C files; the font names the App uses are our own (`tc_font_...`).
