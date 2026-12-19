/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Tap code: the square against the vector file, the C/K rule, round trips,
 * refused characters, pause rules in units.
 */
#include "tests.h"
#include "test_util.h"
#include "tc_tap.h"

#include <stdlib.h>
#include <string.h>

#ifndef TC_VECTOR_DIR
#error TC_VECTOR_DIR must point at tests/vectors
#endif

static void units_of(const tc_seq_t *q, char *out, size_t cap)
{
    /* '=' on and '.' off, one character per unit */
    size_t o = 0;
    for (unsigned i = 0; i < q->n && o + 1 < cap; i++)
        for (unsigned u = 0; u < TC_SEG_UNITS(q->seg[i]) && o + 1 < cap; u++)
            out[o++] = TC_SEG_IS_ON(q->seg[i]) ? '=' : '.';
    out[o] = 0;
}

void test_tap(void)
{
    test_group("tap code");
    FILE *f = fopen(TC_VECTOR_DIR "/tap_code.txt", "r");
    CHECK(f != NULL);
    int n_vec = 0, letters_seen[26] = {0};
    char line[256];
    while (f && fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        char l; int r, c;
        if (sscanf(line, "%c %d %d", &l, &r, &c) != 3) { CHECK(0); continue; }
        char name[64];
        uint8_t gr = 0, gc = 0;
        bool ok = tc_tap_cell((uint32_t)l, &gr, &gc);
        snprintf(name, sizeof name, "cell of %c: found", l);
        ROW_BOOL(name, true, ok);
        snprintf(name, sizeof name, "cell of %c: row", l);
        ROW_INT(name, r, gr);
        snprintf(name, sizeof name, "cell of %c: column", l);
        ROW_INT(name, c, gc);
        char lc = (char)(l - 'A' + 'a');
        ok = tc_tap_cell((uint32_t)lc, &gr, &gc);
        snprintf(name, sizeof name, "cell of %c (lower case)", lc);
        ROW_INT(name, r * 10 + c, ok ? gr * 10 + gc : -1);
        if (l != 'K') {
            snprintf(name, sizeof name, "letter at row %d column %d", r, c);
            ROW_INT(name, l, tc_tap_letter((unsigned)r, (unsigned)c));
        }
        letters_seen[l - 'A']++;
        n_vec++;
    }
    if (f) fclose(f);
    ROW_INT("vector file has 26 letters (25 cells plus K)", 26, n_vec);
    int missing = 0;
    for (int i = 0; i < 26; i++) if (letters_seen[i] != 1) missing++;
    ROW_INT("every letter A..Z once in the vector file", 0, missing);
    ROW_INT("letter at row 0 (none)", 0, tc_tap_letter(0, 1));
    ROW_INT("letter at row 6 (none)", 0, tc_tap_letter(6, 1));
    ROW_INT("letter at column 6 (none)", 0, tc_tap_letter(1, 6));

    /* the C/K rule */
    tc_tapcode_t code;
    ROW_INT("encode CK", TC_TAP_OK, tc_tap_encode(&code, "CK"));
    ROW_INT("C and K are the same cell: rows", code.row[0], code.row[1]);
    ROW_INT("C and K are the same cell: columns", code.col[0], code.col[1]);
    ROW_BOOL("K is remembered as typed", true, code.is_k[1] && !code.is_k[0]);
    char out[80];
    uint8_t r1[] = {1}, c1[] = {3};
    tc_tap_decode_t d = tc_tap_decode(r1, c1, 1, out, sizeof out);
    ROW_STR("decode row 1 column 3", "C", out);
    ROW_INT("decode: a C is reported as maybe K", 1, d.ambiguous);
    tc_tap_encode(&code, "KICK");
    {
        char back[80];
        d = tc_tap_decode(code.row, code.col, code.n, back, sizeof back);
        ROW_STR("KICK comes back as CICC (K sent as C)", "CICC", back);
        ROW_INT("KICK: three letters could be K", 3, d.ambiguous);
    }

    /* round trip of all letters, both cases, and sentences */
    const char *texts[] = {
        "ABCDEFGHIJLMNOPQRSTUVWXYZ", "abcdefghijlmnopqrstuvwxyz",
        "HELP", "we need water", "Meet at the old mill", "SOS", "x", "  padded  text  ",
    };
    const char *want[] = {
        "ABCDEFGHIJLMNOPQRSTUVWXYZ", "ABCDEFGHIJLMNOPQRSTUVWXYZ",
        "HELP", "WE NEED WATER", "MEET AT THE OLD MILL", "SOS", "X", "PADDED TEXT",
    };
    for (size_t i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        char name[96], back[TC_TAP_MAX_CHARS + 1];
        ROW_INT("encode", TC_TAP_OK, tc_tap_encode(&code, texts[i]));
        d = tc_tap_decode(code.row, code.col, code.n, back, sizeof back);
        snprintf(name, sizeof name, "round trip \"%s\"", texts[i]);
        ROW_STR(name, want[i], back);
        ROW_BOOL("no bad pair", false, d.bad);
    }
    char all[27];
    for (int i = 0; i < 26; i++) all[i] = (char)('A' + i);
    all[26] = 0;
    tc_tap_encode(&code, all);
    char back[40];
    tc_tap_decode(code.row, code.col, code.n, back, sizeof back);
    ROW_STR("whole alphabet round trip (K shows as C)", "ABCDEFGHIJCLMNOPQRSTUVWXYZ", back);

    /* refused input */
    tc_tap_check_t ck = tc_tap_check("HELP 112");
    ROW_INT("digit is refused", TC_TAP_BAD_CHAR, ck.status);
    ROW_INT("refused character is named", '1', ck.cp);
    ROW_INT("its offset", 5, ck.offset);
    ck = tc_tap_check("gr\xC3\xBC\xC3\x9F");
    ROW_INT("umlaut is refused, not dropped", TC_TAP_BAD_CHAR, ck.status);
    ROW_INT("the umlaut code point", 0xFC, ck.cp);
    ROW_INT("punctuation refused", TC_TAP_BAD_CHAR, tc_tap_check("hi!").status);
    ROW_INT("empty", TC_TAP_EMPTY, tc_tap_check("").status);
    ROW_INT("only spaces", TC_TAP_EMPTY, tc_tap_check("   ").status);
    ROW_INT("bad UTF-8", TC_TAP_BAD_UTF8, tc_tap_check("a\xC3").status);
    char t65[66];
    memset(t65, 'a', 65); t65[65] = 0;
    ROW_INT("65 characters too long", TC_TAP_TOO_LONG, tc_tap_check(t65).status);
    t65[64] = 0;
    ROW_INT("64 characters fit", TC_TAP_OK, tc_tap_check(t65).status);
    ROW_INT("encode keeps the code empty on refusal", 0, (tc_tap_encode(&code, "x1"), code.n));

    /* pauses in units: tap 1, gap between taps 1, row/column 3, letter 7, word 14 */
    tc_seq_t q;
    char u[256];
    tc_tap_encode(&code, "H");
    ROW_BOOL("build H", true, tc_tap_seq_build(&q, &code));
    units_of(&q, u, sizeof u);
    ROW_STR("H = row 2 column 3: ==.=...=.=.=", "=.=...=.=.=", u);
    tc_tap_encode(&code, "AB");
    tc_tap_seq_build(&q, &code);
    units_of(&q, u, sizeof u);
    ROW_STR("AB: letter gap is 7 units", "=...=.......=...=.=", u);
    tc_tap_encode(&code, "A B");
    tc_tap_seq_build(&q, &code);
    units_of(&q, u, sizeof u);
    ROW_STR("A B: word gap is 14 units", "=...=..............=...=.=", u);
    tc_tap_seq_cell(&q, 5, 5);
    units_of(&q, u, sizeof u);
    ROW_STR("cell 5/5 (Z) alone", "=.=.=.=.=...=.=.=.=.=", u);
    ROW_INT("longest letter is 21 units", 21, tc_seq_units(&q));
    ROW_BOOL("cell 0/3 refused", false, tc_tap_seq_cell(&q, 0, 3));
    /* 64 letters of the longest kind fit the sequence buffer */
    memset(t65, 'z', 64); t65[64] = 0;
    tc_tap_encode(&code, t65);
    ROW_BOOL("64 times Z fits the buffer", true, tc_tap_seq_build(&q, &code));
    ROW_LE("segments used", TC_SEQ_MAX_SEGS, q.n);
}
