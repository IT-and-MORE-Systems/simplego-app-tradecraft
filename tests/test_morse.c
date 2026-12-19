/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Morse table against the ITU-R M.1677-1 vector file, text checks, timing in
 * units, practice (quiz and keying on an injected clock).
 */
#include "tests.h"
#include "test_util.h"
#include "tc_morse.h"
#include "tc_utf8.h"

#include <stdlib.h>
#include <string.h>

#ifndef TC_VECTOR_DIR
#error TC_VECTOR_DIR must point at tests/vectors
#endif

static void squash(const char *s, char *out)
{
    for (; *s && *s != '\n' && *s != '\r'; s++)
        if (*s == '.' || *s == '-') *out++ = *s;
    *out = 0;
}

static void units_of(const tc_seq_t *q, char *out, size_t cap)
{
    size_t o = 0;
    for (unsigned i = 0; i < q->n && o + 1 < cap; i++)
        for (unsigned u = 0; u < TC_SEG_UNITS(q->seg[i]) && o + 1 < cap; u++)
            out[o++] = TC_SEG_IS_ON(q->seg[i]) ? '=' : '.';
    out[o] = 0;
}

void test_morse(void)
{
    test_group("morse table");
    FILE *f = fopen(TC_VECTOR_DIR "/itu_m1677_1.txt", "r");
    CHECK(f != NULL);
    char line[128];
    int n_vec = 0;
    while (f && fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r' || line[0] == 0) continue;
        size_t pos = 0, len = strlen(line);
        uint32_t cp;
        CHECK(tc_utf8_next(line, len, &pos, &cp) == TC_U8_OK);
        char want[16], name[64], u[8] = {0};
        squash(line + pos, want);
        tc_utf8_encode(cp, u);
        snprintf(name, sizeof name, "U+%04X '%s'", (unsigned)cp, u);
        ROW_STR(name, want, tc_morse_lookup(cp));
        if (cp >= 'a' && cp <= 'z') {
            snprintf(name, sizeof name, "'%c' upper case", (char)(cp - 32));
            ROW_STR(name, want, tc_morse_lookup(cp - 32));
        }
        {
            uint32_t exp = (cp >= 'a' && cp <= 'z') ? cp - 32 : cp;
            if (cp == 0xE9) exp = 0xC9;
            if (cp == 0xD7) exp = 'X';           /* the multiplication sign shares X's signal */
            snprintf(name, sizeof name, "reverse of %s", want);
            ROW_INT(name, exp, tc_morse_reverse(want));
        }
        n_vec++;
    }
    if (f) fclose(f);
    ROW_INT("vector file entries", 51, n_vec);
    ROW_INT("table has exactly the entries of the vector file", n_vec, tc_morse_table_size());
    ROW_INT("reverse of an unknown pattern", 0, tc_morse_reverse("......."));
    ROW_INT("reverse of the empty pattern", 0, tc_morse_reverse(""));

    /* characters the table does not have are refused, never dropped */
    struct { const char *label; const char *s; uint32_t cp; } refused[] = {
        {"exclamation mark", "a!", '!'}, {"semicolon", "a;", ';'}, {"underscore", "_", '_'},
        {"ampersand", "&", '&'}, {"dollar", "$", '$'},
        {"a umlaut", "\xC3\xA4", 0xE4}, {"o umlaut", "\xC3\xB6", 0xF6}, {"sharp s", "\xC3\x9F", 0xDF},
        {"euro", "\xE2\x82\xAC", 0x20AC}, {"emoji", "\xF0\x9F\x98\x80", 0x1F600},
        {"tab", "a\tb", '\t'},
    };
    for (size_t i = 0; i < sizeof refused / sizeof refused[0]; i++) {
        tc_morse_check_t c = tc_morse_check(refused[i].s);
        char name[64];
        snprintf(name, sizeof name, "%s is refused", refused[i].label);
        ROW_INT(name, TC_MORSE_BAD_CHAR, c.status);
        snprintf(name, sizeof name, "%s: code point named", refused[i].label);
        ROW_INT(name, refused[i].cp, c.cp);
    }
    ROW_INT("empty text", TC_MORSE_EMPTY, tc_morse_check("").status);
    ROW_INT("only spaces", TC_MORSE_EMPTY, tc_morse_check("    ").status);
    ROW_INT("bad UTF-8", TC_MORSE_BAD_UTF8, tc_morse_check("a\xFF").status);
    char t[80];
    memset(t, 'e', 65); t[65] = 0;
    ROW_INT("65 characters too long", TC_MORSE_TOO_LONG, tc_morse_check(t).status);
    t[64] = 0;
    ROW_INT("64 characters fit", TC_MORSE_OK, tc_morse_check(t).status);

    test_group("morse timing");
    tc_seq_t q;
    char u[512];
    ROW_INT("build E", TC_MORSE_OK, tc_morse_build(&q, "E", false));
    units_of(&q, u, sizeof u); ROW_STR("E = one dot", "=", u);
    tc_morse_build(&q, "T", false);
    units_of(&q, u, sizeof u); ROW_STR("T = one dash is 3 units", "===", u);
    tc_morse_build(&q, "A", false);
    units_of(&q, u, sizeof u); ROW_STR("A: dot, 1 unit gap, dash", "=.===", u);
    tc_morse_build(&q, "SOS", false);
    units_of(&q, u, sizeof u); ROW_STR("SOS as letters: 3 units between letters", "=.=.=...===.===.===...=.=.=", u);
    tc_morse_build(&q, "E E", false);
    units_of(&q, u, sizeof u); ROW_STR("two words: 7 units", "=.......=", u);
    tc_morse_build(&q, "  E    E  ", false);
    units_of(&q, u, sizeof u); ROW_STR("runs of spaces and outer spaces collapse", "=.......=", u);
    tc_morse_build(&q, "ET", false);
    units_of(&q, u, sizeof u); ROW_STR("ET: letter gap 3", "=...===", u);
    ROW_INT("no repeat gap by default", 0, q.repeat_units);
    tc_morse_build(&q, "ET", true);
    ROW_INT("repeat gap is 14 units", 14, q.repeat_units);
    ROW_INT("last segment is a mark", 1, TC_SEG_IS_ON(q.seg[q.n - 1]));
    tc_morse_build(&q, "5", false);
    units_of(&q, u, sizeof u); ROW_STR("5 = five dots", "=.=.=.=.=", u);
    tc_morse_build(&q, "0", false);
    units_of(&q, u, sizeof u); ROW_STR("0 = five dashes", "===.===.===.===.===", u);
    tc_morse_build(&q, "\xC3\x89", false);
    units_of(&q, u, sizeof u); ROW_STR("E acute: ..-..", "=.=.===.=.=", u);
    ROW_INT("lower case e acute is accepted", TC_MORSE_OK, tc_morse_check("\xC3\xA9").status);
    ROW_INT("a refused text does not build", TC_MORSE_BAD_CHAR, tc_morse_build(&q, "a!", false));
    ROW_INT("and leaves an empty sequence", 0, q.n);
    /* the longest text: 64 times 0 (five dashes) with spaces between fits */
    char longt[TC_MORSE_TEXT_MAX + 1];
    for (int i = 0; i < 64; i++) longt[i] = '0';
    longt[64] = 0;
    ROW_INT("64 zeros build", TC_MORSE_OK, tc_morse_build(&q, longt, true));
    ROW_LE("segments used of the buffer", TC_SEQ_MAX_SEGS, q.n);
    /* every character alone: unit counts follow the pattern */
    int wrong = 0;
    for (unsigned c = 'A'; c <= 'Z'; c++) {
        char one[2] = { (char)c, 0 };
        const char *code = tc_morse_lookup(c);
        unsigned want_units = 0;
        for (const char *p = code; *p; p++) want_units += (*p == '-' ? 3u : 1u) + (p[1] ? 1u : 0u);
        tc_morse_build(&q, one, false);
        if (tc_seq_units(&q) != want_units) wrong++;
    }
    ROW_INT("A..Z alone: total units = marks plus inner gaps", 0, wrong);
}
