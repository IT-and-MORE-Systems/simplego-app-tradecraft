/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_tap.h"

#include <string.h>

#include "tc_utf8.h"

/* the square, row by row; K is not in it (it shares the cell of C) */
static const char k_square[5][6] = { "ABCDE", "FGHIJ", "LMNOP", "QRSTU", "VWXYZ" };

char tc_tap_letter(unsigned row, unsigned col)
{
    if (row < 1 || row > 5 || col < 1 || col > 5) return 0;
    return k_square[row - 1][col - 1];
}

bool tc_tap_cell(uint32_t cp, uint8_t *row, uint8_t *col)
{
    if (cp >= 'a' && cp <= 'z') cp = cp - 'a' + 'A';
    if (cp < 'A' || cp > 'Z') return false;
    if (cp == 'K') cp = 'C';
    for (unsigned r = 0; r < 5; r++)
        for (unsigned c = 0; c < 5; c++)
            if ((uint32_t)k_square[r][c] == cp) {
                *row = (uint8_t)(r + 1);
                *col = (uint8_t)(c + 1);
                return true;
            }
    return false;
}

tc_tap_check_t tc_tap_check(const char *utf8)
{
    tc_tap_check_t r = { TC_TAP_OK, 0, 0, 0 };
    size_t len = utf8 ? strlen(utf8) : 0, pos = 0, letters = 0;
    while (pos < len) {
        size_t at = pos;
        uint32_t cp;
        if (tc_utf8_next(utf8, len, &pos, &cp) != TC_U8_OK) {
            r.status = TC_TAP_BAD_UTF8; r.offset = at; return r;
        }
        if (++r.chars > TC_TAP_MAX_CHARS) {
            r.status = TC_TAP_TOO_LONG; r.offset = at; return r;
        }
        if (cp == ' ') continue;
        uint8_t a, b;
        if (!tc_tap_cell(cp, &a, &b)) {
            r.status = TC_TAP_BAD_CHAR; r.offset = at; r.cp = cp; return r;
        }
        letters++;
    }
    if (letters == 0) r.status = TC_TAP_EMPTY;
    return r;
}

tc_tap_status_t tc_tap_encode(tc_tapcode_t *code, const char *utf8)
{
    memset(code, 0, sizeof(*code));
    tc_tap_check_t c = tc_tap_check(utf8);
    if (c.status != TC_TAP_OK) return c.status;
    size_t len = strlen(utf8), pos = 0;
    bool pending_break = false, any = false;
    while (pos < len) {
        uint32_t cp;
        (void)tc_utf8_next(utf8, len, &pos, &cp);
        if (cp == ' ') { if (any) pending_break = true; continue; }
        if (pending_break) {
            code->row[code->n] = 0; code->col[code->n] = 0; code->n++;
            pending_break = false;
        }
        uint8_t r = 0, k = 0;
        (void)tc_tap_cell(cp, &r, &k);
        code->row[code->n] = r;
        code->col[code->n] = k;
        code->is_k[code->n] = (cp == 'K' || cp == 'k');
        code->n++;
        any = true;
    }
    return TC_TAP_OK;
}

tc_tap_decode_t tc_tap_decode(const uint8_t *row, const uint8_t *col, size_t n,
                              char *out, size_t cap)
{
    tc_tap_decode_t r = { 0, 0, false };
    size_t o = 0;
    for (size_t i = 0; i < n && o + 2 <= cap; i++) {
        if (row[i] == 0 && col[i] == 0) { out[o++] = ' '; continue; }
        char l = tc_tap_letter(row[i], col[i]);
        if (!l) { r.bad = true; out[o++] = '?'; continue; }
        out[o++] = l;
        r.letters++;
        if (l == 'C') r.ambiguous++;
    }
    if (cap > 0) out[o < cap ? o : cap - 1] = 0;
    return r;
}

static bool group(tc_seq_t *q, unsigned taps)
{
    for (unsigned i = 0; i < taps; i++) {
        if (i && !tc_seq_add(q, false, TC_TAP_GAP_TAP)) return false;
        if (!tc_seq_add(q, true, 1)) return false;
    }
    return true;
}

bool tc_tap_seq_cell(tc_seq_t *q, unsigned row, unsigned col)
{
    memset(q, 0, sizeof(*q));
    if (row < 1 || row > 5 || col < 1 || col > 5) return false;
    if (!(group(q, row) && tc_seq_add(q, false, TC_TAP_GAP_GROUP) && group(q, col))) {
        memset(q, 0, sizeof(*q));
        return false;
    }
    q->repeat_units = TC_TAP_GAP_WORD;       /* a loop pauses like a word gap */
    return true;
}

bool tc_tap_seq_build(tc_seq_t *q, const tc_tapcode_t *code)
{
    memset(q, 0, sizeof(*q));
    unsigned pending = 0;
    for (unsigned i = 0; i < code->n; i++) {
        if (code->row[i] == 0) { pending = TC_TAP_GAP_WORD; continue; }
        if (pending && !tc_seq_add(q, false, pending)) goto fail;
        if (!group(q, code->row[i]) || !tc_seq_add(q, false, TC_TAP_GAP_GROUP) ||
            !group(q, code->col[i])) goto fail;
        pending = TC_TAP_GAP_LETTER;
    }
    if (q->n == 0) return false;
    q->repeat_units = TC_TAP_GAP_WORD;
    return true;
fail:
    memset(q, 0, sizeof(*q));
    return false;
}
