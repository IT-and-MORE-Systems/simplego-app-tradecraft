/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Flash rate of every flashing view: at least 400 ms between two light-on
 * edges (at most 2.5 per second on average) and never more than 3 light-on
 * edges in any window of one second (photosensitivity).
 */
#include "tests.h"
#include "test_util.h"
#include "tc_alpine.h"
#include "tc_hex.h"
#include "tc_morse.h"
#include "tc_tap.h"

#include <string.h>

#define MAX_EDGES 4000

typedef struct {
    uint32_t t[MAX_EDGES];
    int n;
} edges_t;

typedef struct { uint32_t min_interval; int max_per_sec; int n; } rate_t;

static rate_t rate_of(const edges_t *e)
{
    rate_t r = { 0xFFFFFFFFu, 0, e->n };
    for (int i = 1; i < e->n; i++) {
        uint32_t d = e->t[i] - e->t[i - 1];
        if (d < r.min_interval) r.min_interval = d;
    }
    for (int i = 0; i < e->n; i++) {
        int cnt = 0;
        for (int j = i; j < e->n && e->t[j] - e->t[i] < 1000u; j++) cnt++;
        if (cnt > r.max_per_sec) r.max_per_sec = cnt;
    }
    return r;
}

static void add_edge(edges_t *e, uint32_t t) { if (e->n < MAX_EDGES) e->t[e->n++] = t; }

static rate_t run_seq(const tc_seq_t *q, bool loop, uint32_t unit, uint32_t ms)
{
    fake_clock_t clk = { 777 };
    tc_seqplay_t p;
    edges_t e = { {0}, 0 };
    tc_seqplay_init(&p, fake_clock_now, &clk);
    tc_seqplay_start(&p, q, unit, loop);
    bool prev = false;
    for (uint32_t t = 0; t < ms; t += 5) {
        clk.t = 777 + t;
        tc_seqview_t v = tc_seqplay_poll(&p);
        if (v.on && !prev) add_edge(&e, t);
        prev = v.on;
    }
    return rate_of(&e);
}

static rate_t run_hex(const char *text, uint32_t period, bool loop, uint32_t ms)
{
    fake_clock_t clk = { 4242 };
    tc_hexplay_t p;
    edges_t e = { {0}, 0 };
    tc_hexplay_init(&p, fake_clock_now, &clk);
    if (tc_hexplay_start(&p, text, period, loop) != TC_HEX_OK) return (rate_t){0, 0, -1};
    bool prev = false;
    int8_t prev_nib = -2;
    for (uint32_t t = 0; t < ms; t += 5) {
        clk.t = 4242 + t;
        tc_hexview_t v = tc_hexplay_poll(&p);
        /* a new light is a new onset: off to on, or another character */
        if (v.lit && (!prev || (v.nibble != prev_nib))) add_edge(&e, t);
        prev = v.lit;
        prev_nib = v.lit ? v.nibble : -2;
    }
    return rate_of(&e);
}

void test_flash(void)
{
    test_group("flash rate");
    ROW_INT("rule: minimum between onsets (ms)", 400, TC_MIN_ONSET_MS);
    ROW_INT("rule: at most 2.5 flashes per second", 25, TC_MAX_FLASHES_PER_SEC_X10);

    /* morse: every character alone and doubled, looped, shortest unit asked */
    uint32_t worst_min = 0xFFFFFFFFu;
    int worst_cnt = 0;
    for (unsigned c = 0; c < 128; c++) {
        if (!tc_morse_lookup(c) || (c >= 'a' && c <= 'z')) continue;
        char s[4] = { (char)c, (char)c, 0, 0 };
        for (int dbl = 0; dbl < 2; dbl++) {
            s[dbl ? 2 : 1] = 0;
            tc_seq_t q;
            if (tc_morse_build(&q, s, true) != TC_MORSE_OK) continue;
            rate_t r = run_seq(&q, true, 1, 40000);          /* unit 1 ms is raised to 200 */
            if (r.min_interval < worst_min) worst_min = r.min_interval;
            if (r.max_per_sec > worst_cnt) worst_cnt = r.max_per_sec;
        }
    }
    ROW_GE("morse, every character alone and doubled, looped: shortest onset interval (ms)", 400, worst_min);
    ROW_LE("morse, same: most onsets in any second", 3, worst_cnt);

    tc_seq_t q;
    tc_morse_build(&q, "IIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIII", true);
    rate_t r = run_seq(&q, true, 200, 60000);
    ROW_GE("morse, 64 times I: shortest onset interval (ms)", 400, r.min_interval);
    ROW_LE("morse, 64 times I: most onsets in any second", 3, r.max_per_sec);
    ROW_BOOL("morse, 64 times I: the highest average rate is 2.5 per second", true,
             r.min_interval == 400);
    tc_morse_build(&q, "5 5", true);
    r = run_seq(&q, true, 200, 60000);
    ROW_GE("morse, 5 (dots only) across the repeat gap (ms)", 400, r.min_interval);

    /* tap code: every cell alone, looped */
    worst_min = 0xFFFFFFFFu; worst_cnt = 0;
    for (unsigned row = 1; row <= 5; row++) for (unsigned col = 1; col <= 5; col++) {
        tc_tap_seq_cell(&q, row, col);
        r = run_seq(&q, true, 1, 60000);
        if (r.min_interval < worst_min) worst_min = r.min_interval;
        if (r.max_per_sec > worst_cnt) worst_cnt = r.max_per_sec;
    }
    ROW_GE("tap code, all 25 cells looped: shortest onset interval (ms)", 400, worst_min);
    ROW_LE("tap code, all 25 cells looped: most onsets in any second", 3, worst_cnt);
    tc_tapcode_t code;
    tc_tap_encode(&code, "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA");
    tc_tap_seq_build(&q, &code);
    r = run_seq(&q, true, 200, 90000);
    ROW_GE("tap code, text of A (one tap each group): onset interval (ms)", 400, r.min_interval);
    ROW_LE("tap code, text of A: most onsets in any second", 3, r.max_per_sec);

    /* hex board: shortest period, all identical characters, loop */
    r = run_hex("\x11\x11\x11\x11\x11\x11\x11\x11", 1, true, 90000);
    ROW_GE("hex board at the shortest period asked (1 ms): onset interval (ms)", 400, r.min_interval);
    ROW_LE("hex board at the shortest period: onsets in any second", 3, r.max_per_sec);
    ROW_GE("hex board at the minimum period: onset interval (ms)", 400, run_hex("AAAAAAAAAAAAAAAA", TC_HEX_PERIOD_MIN_MS, true, 90000).min_interval);
    worst_min = 0xFFFFFFFFu; worst_cnt = 0;
    const uint32_t periods[] = { 450, 500, 600, 750, 1000, 1500, 3000 };
    for (size_t i = 0; i < sizeof periods / sizeof periods[0]; i++) {
        r = run_hex("\x01\x11\x22\x7F\x7E", periods[i], true, 120000);
        if (r.min_interval < worst_min) worst_min = r.min_interval;
        if (r.max_per_sec > worst_cnt) worst_cnt = r.max_per_sec;
    }
    ROW_GE("hex board, 7 paces: shortest onset interval (ms)", 400, worst_min);
    ROW_LE("hex board, 7 paces: most onsets in any second", 3, worst_cnt);
    r = run_hex("\x11", 500, false, 20000);
    ROW_INT("hex board 0x11 at 500 ms: onset intervals are at least the pace", 500, r.min_interval);

    /* alpine: one flash every 10 s at most */
    fake_clock_t clk = { 1 };
    tc_alpine_t a;
    tc_alpine_init(&a, fake_clock_now, &clk);
    tc_alpine_start(&a, TC_ALPINE_DISTRESS);
    edges_t e = { {0}, 0 };
    bool prev = false;
    for (uint32_t t = 0; t < 600000u; t += 20) {
        clk.t = 1 + t;
        bool f = tc_alpine_poll(&a).flash;
        if (f && !prev) add_edge(&e, t);
        prev = f;
    }
    r = rate_of(&e);
    ROW_GE("alpine distress: onset interval (ms)", 10000, r.min_interval);
    ROW_LE("alpine distress: onsets in any second", 1, r.max_per_sec);
}
