/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Every table entry against the source data (the vector files are typed by
 * hand from the sources, the tables are generated from the JSON files in data/), and the
 * structure of the phrase table.
 */
#include "tests.h"
#include "test_util.h"
#include "tc_phrases.h"
#include "tc_tables.h"
#include "tc_utf8.h"

#include <stdlib.h>
#include <string.h>

#ifndef TC_VECTOR_DIR
#error TC_VECTOR_DIR must point at tests/vectors
#endif

static bool has_em_dash(const char *s) { return strstr(s, "\xE2\x80\x94") != NULL; }

static void spelling(void)
{
    test_group("spelling alphabet");
    FILE *f = fopen(TC_VECTOR_DIR "/icao_spelling.txt", "r");
    CHECK(f != NULL);
    char line[128];
    int letters = 0, digits = 0;
    while (f && fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        char c, w[32];
        if (sscanf(line, "%c %31s", &c, w) != 2) { CHECK(0); continue; }
        char name[64];
        if (c >= 'A' && c <= 'Z') {
            const tc_spell_t *t = &tc_spell_letters[c - 'A'];
            snprintf(name, sizeof name, "letter %c is in its place", c);
            ROW_INT(name, c, t->letter);
            snprintf(name, sizeof name, "letter %c: official spelling", c);
            ROW_STR(name, w, t->word);
            snprintf(name, sizeof name, "letter %c: pronunciation guide present", c);
            ROW_BOOL(name, true, t->pron && t->pron[0]);
            letters++;
        } else {
            const tc_digit_t *t = &tc_spell_digits[c - '0'];
            snprintf(name, sizeof name, "digit %c is in its place", c);
            ROW_INT(name, c, t->digit);
            snprintf(name, sizeof name, "digit %c: spoken form", c);
            ROW_STR(name, w, t->word);
            digits++;
        }
    }
    if (f) fclose(f);
    ROW_INT("26 letters in the vector file", 26, letters);
    ROW_INT("10 digits in the vector file", 10, digits);
    ROW_INT("26 letters in the table", 26, tc_spell_letter_count);
    ROW_INT("10 digits in the table", 10, tc_spell_digit_count);
    ROW_STR("Alfa is spelled with an f (not Alpha)", "Alfa", tc_spell_letters[0].word);
    ROW_STR("Juliett with two t (not Juliet)", "Juliett", tc_spell_letters[9].word);
}

static void radio_words(void)
{
    test_group("radio words");
    static const char *want[] = {
        "MAYDAY", "PAN-PAN", "SECURITE", "MAYDAY RELAY", "SEELONCE MAYDAY", "SEELONCE FEENEE", "OVER", "OUT",
        "OVER AND OUT", "ROGER", "WILCO", "SAY AGAIN", "I SAY AGAIN", "AFFIRM", "NEGATIVE", "STANDBY",
        "BREAK", "CORRECTION", "READ BACK", "RADIO CHECK", "WORDS TWICE", "COPY" };
    ROW_INT("22 words", 22, tc_radio_word_count);
    for (size_t i = 0; i < sizeof want / sizeof want[0] && i < tc_radio_word_count; i++) {
        char name[64];
        snprintf(name, sizeof name, "word %zu", i + 1);
        ROW_STR(name, want[i], tc_radio_words[i].word);
        CHECK(tc_radio_words[i].en[0] && tc_radio_words[i].de[0]);
        CHECK(!has_em_dash(tc_radio_words[i].en) && !has_em_dash(tc_radio_words[i].de));
    }
    for (size_t i = 0; i < tc_radio_word_count; i++) {
        const tc_radio_word_t *w = &tc_radio_words[i];
        if (strcmp(w->word, "OVER AND OUT") == 0) ROW_INT("OVER AND OUT is marked as to avoid", TC_WORD_AVOID, w->kind);
        if (strcmp(w->word, "COPY") == 0) ROW_INT("COPY is marked as common use, not ICAO", TC_WORD_COMMON, w->kind);
        if (strcmp(w->word, "ROGER") == 0) ROW_INT("ROGER is an ICAO word", TC_WORD_ICAO, w->kind);
        if (strcmp(w->word, "SEELONCE MAYDAY") == 0) ROW_INT("SEELONCE MAYDAY is an ITU maritime word", TC_WORD_ITU, w->kind);
    }
}

static void ground(void)
{
    test_group("ground-to-air symbols");
    FILE *f = fopen(TC_VECTOR_DIR "/ground_air.txt", "r");
    CHECK(f != NULL);
    char line[200];
    int n_icao_vec = 0;
    while (f && fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        char id[80], set[16], kw[64];
        if (sscanf(line, "%79s %15s %63s", id, set, kw) != 3) { CHECK(0); continue; }
        const tc_ground_t *g = NULL;
        for (size_t i = 0; i < tc_ground_count; i++) if (strcmp(tc_ground[i].id, id) == 0) g = &tc_ground[i];
        char name[256];
        snprintf(name, sizeof name, "%s is in the table", id);
        ROW_BOOL(name, true, g != NULL);
        if (!g) continue;
        snprintf(name, sizeof name, "%s is in the ICAO set", id);
        ROW_INT(name, TC_GND_ICAO, g->set);
        snprintf(name, sizeof name, "%s: meaning contains \"%s\"", id, kw);
        ROW_BOOL(name, true, strstr(g->en, kw) != NULL);
        n_icao_vec++;
    }
    if (f) fclose(f);
    int icao = 0, fm = 0, ru = 0;
    for (size_t i = 0; i < tc_ground_count; i++) {
        const tc_ground_t *g = &tc_ground[i];
        icao += g->set == TC_GND_ICAO;
        fm += g->set == TC_GND_FIELD_MANUAL;
        ru += g->set == TC_GND_RESCUERS;
    }
    ROW_INT("exactly the five ICAO survivor symbols", 5, icao);
    ROW_INT("vector file lists the same five", 5, n_icao_vec);
    ROW_INT("field-manual symbols shown", 13, fm);
    ROW_INT("rescue-unit symbols shown", 6, ru);
    int bad = 0, dup = 0;
    for (size_t i = 0; i < tc_ground_count; i++) {
        const tc_ground_t *g = &tc_ground[i];
        if (!g->en[0] || !g->de[0] || !g->label_en[0] || !g->label_de[0]) bad++;
        if (has_em_dash(g->en) || has_em_dash(g->de)) bad++;
        if (g->set == TC_GND_ICAO && !(g->lay_en && g->lay_de && g->conf_en && g->conf_de)) bad++;
        if (g->set != TC_GND_ICAO && g->sources < 1) bad++;
        if (g->set == TC_GND_FIELD_MANUAL && g->sources < 2) bad++;      /* a glyph from one source is not shown */
        int lines = 0, pts = 0;
        const int8_t *q = g->poly;
        for (; q[0] != -2; q += 2) {
            if (q[0] == -1) { lines++; continue; }
            pts++;
            if (q[0] < 0 || q[0] > 100 || q[1] < 0 || q[1] > 100) bad++;
        }
        if (lines < 1 || pts < 2) bad++;
        for (size_t j = i + 1; j < tc_ground_count; j++) if (strcmp(g->id, tc_ground[j].id) == 0) dup++;
    }
    ROW_INT("every symbol: texts in both languages, drawing in range, sources", 0, bad);
    ROW_INT("no duplicate ids", 0, dup);
    /* the ICAO X must say medical help, and the field manual X must not claim to be ICAO */
    for (size_t i = 0; i < tc_ground_count; i++) {
        if (strcmp(tc_ground[i].id, "icao_x_require_medical_assistance") == 0)
            ROW_BOOL("ICAO X means medical help", true, strstr(tc_ground[i].en, "medical") != NULL);
        if (strcmp(tc_ground[i].id, "fm_x_unable_to_proceed") == 0) {
            ROW_INT("field-manual X is not in the ICAO set", TC_GND_FIELD_MANUAL, tc_ground[i].set);
            ROW_BOOL("field-manual X says that ICAO X is different", true, strstr(tc_ground[i].en, "ICAO") != NULL);
        }
    }

    test_group("body signals");
    ROW_INT("nine body signals drawn", 9, tc_body_count);
    int bb = 0;
    for (size_t i = 0; i < tc_body_count; i++) {
        const tc_body_t *b = &tc_body[i];
        if (b->arm_l < 0 || b->arm_l > 359 || b->arm_r < 0 || b->arm_r > 359) bb++;
        if (!b->en[0] || !b->de[0] || !b->label_en[0] || !b->label_de[0]) bb++;
    }
    ROW_INT("angles 0..359 and texts in both languages", 0, bb);
    ROW_INT("three aircraft replies", 3, tc_aircraft_reply_count);
    for (size_t i = 0; i < tc_body_count; i++) {
        if (strcmp(tc_body[i].id, "alpine_y_yes_need_help") == 0) {
            ROW_BOOL("Y: both arms up and spread", true, tc_body[i].arm_l > 270 && tc_body[i].arm_r < 90);
        }
        if (strcmp(tc_body[i].id, "fm_pick_us_up") == 0)
            ROW_BOOL("pick us up: both arms up", true, tc_body[i].arm_l > 315 && tc_body[i].arm_r < 45);
    }
}

static void phrases(void)
{
    test_group("emergency phrases");
    static const char *codes[] = {
        "en", "es", "fr", "de", "it", "pt", "tr", "ru", "ar", "zh", "ja", "ko", "hi", "th", "vi", "id", "el", "nl",
        "pl", "cs", "hr", "hu", "ro", "sv", "uk", "bg", "he", "fa", "sw", "tl" };
    ROW_INT("30 languages", 30, tc_phrase_lang_count());
    ROW_INT("15 phrases", 15, TC_PHRASE_COUNT);
    int missing = 0, empty = 0, bad_utf8 = 0, dashes = 0, checked = 0, dots_wrong = 0, dup = 0, rtl_wrong = 0, names = 0;
    for (size_t i = 0; i < sizeof codes / sizeof codes[0]; i++) {
        size_t k = tc_phrase_lang_find(codes[i]);
        if (k == (size_t)-1) { missing++; continue; }
        const tc_plang_t *L = tc_phrase_lang(k);
        if (k != i) dup++;                                      /* order = usefulness order of the plan */
        if (L->checked) checked++;
        bool rtl = (L->script == TC_SCRIPT_ARABIC || L->script == TC_SCRIPT_HEBREW);
        if (rtl != L->rtl) rtl_wrong++;
        if (!L->name_en[0] || !L->name_de[0] || !L->name_native[0] || !L->confidence[0]) names++;
        for (int p = 0; p < TC_PHRASE_COUNT; p++) {
            const char *t = L->phrase[p];
            if (!t || !t[0]) { empty++; continue; }
            if (tc_utf8_count(t) == (size_t)-1) bad_utf8++;
            if (has_em_dash(t)) dashes++;
            bool dots = strstr(t, "...") != NULL;
            if (dots != (strcmp(tc_phrase_ids[p], "allergic") == 0)) dots_wrong++;
        }
    }
    ROW_INT("every planned language is in the table", 0, missing);
    ROW_INT("order of the table is the planned order", 0, dup);
    ROW_INT("no phrase is empty", 0, empty);
    ROW_INT("every phrase is valid UTF-8", 0, bad_utf8);
    ROW_INT("no em dash in any phrase", 0, dashes);
    ROW_INT("the gap \"...\" is in the allergic phrase and nowhere else", 0, dots_wrong);
    ROW_INT("right-to-left flag fits the script (Arabic, Hebrew)", 0, rtl_wrong);
    ROW_INT("names and confidence given for every language", 0, names);
    ROW_INT("languages marked as checked by a native speaker (none yet)", 0, checked);
    const tc_plang_t *en = tc_phrase_lang(0);
    ROW_STR("English base: help", "Help!", en->phrase[0]);
    ROW_STR("English base: allergic", "I am allergic to ...", en->phrase[8]);
    ROW_STR("phrase id 0", "help", tc_phrase_ids[0]);
    ROW_STR("phrase id 14", "thanks", tc_phrase_ids[14]);
    /* the German UI text of the German entry is German */
    ROW_STR("German: help", "Hilfe!", tc_phrase_lang(tc_phrase_lang_find("de"))->phrase[0]);
    int rom = 0;
    for (const char *c = "zh"; c; c = NULL) {
        const tc_plang_t *L = tc_phrase_lang(tc_phrase_lang_find(c));
        for (int p = 0; p < TC_PHRASE_COUNT; p++) if (L->roman[p]) rom++;
    }
    ROW_INT("Chinese has a romanisation for every phrase", 15, rom);
}

void test_flags(void);
void test_tables(void)
{
    spelling();
    radio_words();
    ground();
    phrases();
    test_flags();
}

/* ---- flags and semaphore ---------------------------------------------------------- */
#include "tc_flags.h"

static const char *col_name(int c)
{
    static const char *n[] = { "red", "blue", "yellow", "white", "black" };
    return c == TC_COL_NONE ? "none" : (c >= 0 && c < 5 ? n[c] : "?");
}

void test_flags(void)
{
    test_group("signal flags");
    ROW_INT("26 flags", 26, tc_flag_count);
    FILE *f = fopen(TC_VECTOR_DIR "/ics_flags.txt", "r");
    CHECK(f != NULL);
    char line[200];
    int nf = 0, np = 0;
    while (f && fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        char kind, letter, kw[64];
        int x, y;
        char col[16];
        char name[128];
        if (line[0] == 'F' && sscanf(line, "%c %c %63[^\n\r]", &kind, &letter, kw) == 3) {
            const tc_flag_t *fl = tc_flag_find(letter);
            snprintf(name, sizeof name, "flag %c: meaning contains \"%s\"", letter, kw);
            ROW_BOOL(name, true, fl && fl->en && strstr(fl->en, kw) != NULL);
            nf++;
        } else if (line[0] == 'P' && sscanf(line, "%c %c %d %d %15s", &kind, &letter, &x, &y, col) == 5) {
            const tc_flag_t *fl = tc_flag_find(letter);
            int c = fl ? tc_flag_colour_at(fl, x * 3 - (x * 3 > 299), y * 2 - (y * 2 > 199)) : -2;
            snprintf(name, sizeof name, "flag %c at %d%%,%d%%", letter, x, y);
            ROW_STR(name, col, col_name(c));
            np++;
        } else CHECK(0);
    }
    if (f) fclose(f);
    ROW_INT("meaning checks typed by hand", 25, nf);
    ROW_GE("colour samples typed by hand", 60, np);
    const tc_flag_t *R = tc_flag_find('R');
    ROW_BOOL("R has no meaning in the current code", true, R && R->en == NULL && R->de == NULL);
    int bad = 0, de_missing = 0, alt = 0;
    for (size_t i = 0; i < tc_flag_count; i++) {
        const tc_flag_t *fl = &tc_flags[i];
        if (fl->letter != 'A' + (int)i) bad++;
        if (fl->letter != 'R' && (!fl->en || !fl->de)) de_missing++;
        if ((fl->en != NULL) != (fl->de != NULL)) bad++;
        if ((fl->alt_en != NULL) != (fl->alt_de != NULL)) bad++;
        if (fl->alt_en) alt++;
        if (fl->sources < 2) bad++;
        if ((fl->letter == 'A' || fl->letter == 'B') != (fl->swallowtail != 0)) bad++;
        if (fl->n_prims < 1 || fl->prims[0].kind != TC_PRIM_RECT) bad++;
        for (int k = 0; k < 600; k++) {              /* every point of the box has a colour, except the notch */
            int c = tc_flag_colour_at(fl, (k * 7) % 300, (k * 13) % 200);
            if (c == TC_COL_NONE && !fl->swallowtail) bad++;
        }
    }
    ROW_INT("order A..Z, texts in both languages, two sources for every design", 0, bad + de_missing);
    ROW_INT("flags with a second meaning (G, P, Z)", 3, alt);
    ROW_INT("a point outside the box has no colour", TC_COL_NONE, tc_flag_colour_at(tc_flag_find('Q'), 300, 10));

    test_group("semaphore");
    ROW_INT("26 letters", 26, tc_sema_count);
    int dirs = 0, same = 0;
    for (size_t i = 0; i < tc_sema_count; i++) {
        const tc_sema_t *s = &tc_sema[i];
        if (s->arm_l % 45 || s->arm_r % 45 || s->arm_l < 0 || s->arm_l > 315 || s->arm_r < 0 || s->arm_r > 315) dirs++;
        for (size_t j = i + 1; j < tc_sema_count; j++) {
            const tc_sema_t *t = &tc_sema[j];
            if ((s->arm_l == t->arm_l && s->arm_r == t->arm_r) || (s->arm_l == t->arm_r && s->arm_r == t->arm_l)) same++;
        }
    }
    ROW_INT("all arms in the 8 directions", 0, dirs);
    ROW_INT("no two letters have the same pair of arms", 0, same);
    /* the classic structure, derived by hand: A-G one arm down and the other turning round,
     * H-N one arm low (picture left diagonal) and the other turning, O-S one arm horizontal, T-U one arm diagonal up */
    static const struct { char l; int a, b; } want[] = {
        {'A', 180, 225}, {'B', 180, 270}, {'C', 180, 315}, {'D', 180, 0}, {'E', 180, 45}, {'F', 180, 90}, {'G', 180, 135},
        {'H', 225, 270}, {'I', 225, 315}, {'K', 225, 0}, {'L', 225, 45}, {'M', 225, 90}, {'N', 225, 135},
        {'O', 270, 315}, {'P', 270, 0}, {'Q', 270, 45}, {'R', 270, 90}, {'S', 270, 135},
        {'T', 315, 0}, {'U', 315, 45}, {'Y', 315, 90}, {'V', 0, 135}, {'W', 45, 90}, {'X', 45, 135}, {'Z', 90, 135},
        {'J', 0, 90},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; i++) {
        const tc_sema_t *s = tc_sema_find(want[i].l);
        char name[64];
        snprintf(name, sizeof name, "semaphore %c: the pair of arms", want[i].l);
        ROW_BOOL(name, true, s && ((s->arm_l == want[i].a && s->arm_r == want[i].b) || (s->arm_l == want[i].b && s->arm_r == want[i].a)));
    }
    ROW_INT("digits: A is 1", '1', tc_sema_find('A')->digit);
    ROW_INT("digits: I is 9", '9', tc_sema_find('I')->digit);
    ROW_INT("digits: K is 0", '0', tc_sema_find('K')->digit);
    ROW_INT("J is not a digit (it is the letters sign)", 0, tc_sema_find('J')->digit);
    ROW_INT("four special signs", 4, tc_sema_special_count);
    ROW_STR("first special", "rest_space", tc_sema_specials[0].id);
}
