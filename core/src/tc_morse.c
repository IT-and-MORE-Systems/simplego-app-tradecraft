/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_morse.h"

#include <string.h>

#include "tc_tables.h"
#include "tc_utf8.h"

static uint32_t fold(uint32_t cp)
{
    if (cp >= 'a' && cp <= 'z') return cp - 'a' + 'A';
    if (cp == 0x00E9) return 0x00C9;
    return cp;
}

const char *tc_morse_lookup(uint32_t cp)
{
    cp = fold(cp);
    for (size_t i = 0; i < tc_morse_count; i++)
        if (tc_morse_table[i].cp == cp) return tc_morse_table[i].code;
    return NULL;
}

size_t tc_morse_table_size(void) { return tc_morse_count; }

uint32_t tc_morse_reverse(const char *pattern)
{
    for (size_t i = 0; i < tc_morse_count; i++)
        if (strcmp(tc_morse_table[i].code, pattern) == 0) return tc_morse_table[i].cp;
    return 0;
}

tc_morse_check_t tc_morse_check(const char *utf8)
{
    tc_morse_check_t r = { TC_MORSE_OK, 0, 0, 0 };
    size_t len = utf8 ? strlen(utf8) : 0, pos = 0, marks = 0;
    while (pos < len) {
        size_t at = pos;
        uint32_t cp;
        if (tc_utf8_next(utf8, len, &pos, &cp) != TC_U8_OK) {
            r.status = TC_MORSE_BAD_UTF8; r.offset = at; return r;
        }
        if (++r.chars > TC_MORSE_TEXT_MAX) {
            r.status = TC_MORSE_TOO_LONG; r.offset = at; return r;
        }
        if (cp == ' ') continue;
        if (!tc_morse_lookup(cp)) {
            r.status = TC_MORSE_BAD_CHAR; r.offset = at; r.cp = cp; return r;
        }
        marks++;
    }
    if (!marks) r.status = TC_MORSE_EMPTY;
    return r;
}

tc_morse_status_t tc_morse_build(tc_seq_t *q, const char *utf8, bool repeat)
{
    memset(q, 0, sizeof(*q));
    tc_morse_check_t c = tc_morse_check(utf8);
    if (c.status != TC_MORSE_OK) return c.status;
    size_t len = strlen(utf8), pos = 0;
    unsigned pending = 0;
    while (pos < len) {
        uint32_t cp;
        (void)tc_utf8_next(utf8, len, &pos, &cp);
        if (cp == ' ') { if (pending) pending = TC_MORSE_GAP_WORD; continue; }
        const char *code = tc_morse_lookup(cp);
        if (pending && !tc_seq_add(q, false, pending)) goto overflow;
        for (const char *p = code; *p; p++) {
            if (p != code && !tc_seq_add(q, false, TC_MORSE_GAP_MARK)) goto overflow;
            if (!tc_seq_add(q, true, *p == '-' ? TC_MORSE_DASH_UNITS : TC_MORSE_DOT_UNITS))
                goto overflow;
        }
        pending = TC_MORSE_GAP_LETTER;
    }
    q->repeat_units = repeat ? TC_MORSE_REPEAT_UNITS : 0;
    return TC_MORSE_OK;
overflow:
    memset(q, 0, sizeof(*q));
    return TC_MORSE_TOO_LONG;
}

/* ---- practice ------------------------------------------------------------- */

uint32_t tc_morse_practice_char(unsigned i)
{
    if (i < 26) return 'A' + i;
    if (i < 36) return '0' + (i - 26);
    return 0;
}

void tc_rng_seed(tc_rng_t *r, uint32_t seed) { r->s = seed ? seed : 0x9E3779B9u; }

uint32_t tc_rng_next(tc_rng_t *r)           /* xorshift32 */
{
    uint32_t x = r->s;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    r->s = x;
    return x;
}

void tc_morse_quiz(tc_rng_t *r, tc_morse_q_t *q)
{
    q->target = tc_morse_practice_char(tc_rng_next(r) % TC_MORSE_PRACTICE_COUNT);
    q->correct = (uint8_t)(tc_rng_next(r) % 4u);
    for (unsigned i = 0; i < 4; i++) {
        if (i == q->correct) { q->choice[i] = q->target; continue; }
        for (;;) {
            uint32_t c = tc_morse_practice_char(tc_rng_next(r) % TC_MORSE_PRACTICE_COUNT);
            bool dup = (c == q->target);
            for (unsigned j = 0; j < i; j++) if (q->choice[j] == c) dup = true;
            if (!dup) { q->choice[i] = c; break; }
        }
    }
}

/* ---- keying ---------------------------------------------------------------- */

void tc_key_init(tc_key_t *k, tc_now_fn now, void *ctx, uint32_t unit_ms)
{
    memset(k, 0, sizeof(*k));
    k->now = now;
    k->ctx = ctx;
    if (unit_ms < TC_KEY_UNIT_MIN_MS) unit_ms = TC_KEY_UNIT_MIN_MS;
    if (unit_ms > TC_KEY_UNIT_MAX_MS) unit_ms = TC_KEY_UNIT_MAX_MS;
    k->unit_ms = unit_ms;
}

void tc_key_clear(tc_key_t *k)
{
    k->n = 0; k->pattern[0] = 0; k->down = false; k->overflow = false;
}

void tc_key_press(tc_key_t *k)
{
    uint32_t now = k->now(k->ctx);
    /* a new press after a finished letter starts a new letter */
    if (!k->down && k->n > 0 && tc_elapsed(now, k->t_up) >= 3u * k->unit_ms)
        tc_key_clear(k);
    if (k->down) return;
    k->down = true;
    k->t_down = now;
}

void tc_key_release(tc_key_t *k)
{
    if (!k->down) return;
    uint32_t now = k->now(k->ctx);
    uint32_t held = tc_elapsed(now, k->t_down);
    k->down = false;
    k->t_up = now;
    if (k->n >= TC_KEY_MAX) { k->overflow = true; return; }
    k->pattern[k->n++] = (held < 2u * k->unit_ms) ? '.' : '-';
    k->pattern[k->n] = 0;
}

tc_keyview_t tc_key_poll(tc_key_t *k)
{
    tc_keyview_t v;
    memset(&v, 0, sizeof v);
    memcpy(v.pattern, k->pattern, sizeof v.pattern);
    v.overflow = k->overflow;
    if (k->n > 0 && !k->down && tc_elapsed(k->now(k->ctx), k->t_up) >= 3u * k->unit_ms) {
        v.complete = true;
        v.cp = k->overflow ? 0 : tc_morse_reverse(k->pattern);
        if (v.cp == 0x00D7) v.cp = 'X';
    }
    return v;
}
