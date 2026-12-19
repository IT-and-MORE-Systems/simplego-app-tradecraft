/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Morse practice: the quiz and the keying classifier on an injected clock.
 */
#include "tests.h"
#include "test_util.h"
#include "tc_morse.h"

#include <string.h>

/* key a pattern exactly: press 1 or 3 units, gap 1 unit; returns the view
 * `after_units` units after the last release */
static tc_keyview_t key_pattern(tc_key_t *k, fake_clock_t *c, const char *pat,
                                uint32_t unit, double after_units)
{
    for (const char *p = pat; *p; p++) {
        tc_key_press(k);
        c->t += (*p == '-' ? 3u : 1u) * unit;
        tc_key_release(k);
        if (p[1]) c->t += unit;
    }
    c->t += (uint32_t)(after_units * unit);
    return tc_key_poll(k);
}

void test_morse_practice(void)
{
    test_group("morse practice");
    ROW_INT("practice set has 36 characters", 36, TC_MORSE_PRACTICE_COUNT);
    ROW_INT("first is A", 'A', tc_morse_practice_char(0));
    ROW_INT("26th is Z", 'Z', tc_morse_practice_char(25));
    ROW_INT("27th is 0", '0', tc_morse_practice_char(26));
    ROW_INT("last is 9", '9', tc_morse_practice_char(35));
    ROW_INT("past the end", 0, tc_morse_practice_char(36));

    /* quiz: always a valid question */
    tc_rng_t rng;
    tc_rng_seed(&rng, 12345);
    int bad = 0, seen[256] = {0};
    int where[4] = {0};
    for (int i = 0; i < 5000; i++) {
        tc_morse_q_t q;
        tc_morse_quiz(&rng, &q);
        if (q.correct > 3 || q.choice[q.correct] != q.target) bad++;
        if (!tc_morse_lookup(q.target)) bad++;
        for (int a = 0; a < 4; a++) {
            if (!tc_morse_lookup(q.choice[a])) bad++;
            for (int b = a + 1; b < 4; b++) if (q.choice[a] == q.choice[b]) bad++;
        }
        where[q.correct]++;
        seen[q.target & 0xFF]++;
    }
    ROW_INT("5000 quiz questions: target among four different valid choices", 0, bad);
    int uncovered = 0;
    for (unsigned i = 0; i < 36; i++) if (!seen[tc_morse_practice_char(i) & 0xFF]) uncovered++;
    ROW_INT("every practice character comes up", 0, uncovered);
    int skew = 0;
    for (int i = 0; i < 4; i++) if (where[i] < 900) skew++;
    ROW_INT("the right answer is spread over all four places", 0, skew);
    tc_rng_t r1, r2;
    tc_rng_seed(&r1, 7); tc_rng_seed(&r2, 7);
    tc_morse_q_t qa, qb;
    tc_morse_quiz(&r1, &qa); tc_morse_quiz(&r2, &qb);
    ROW_BOOL("same seed, same question", true, memcmp(&qa, &qb, sizeof qa) == 0);
    tc_rng_seed(&r1, 0);
    ROW_BOOL("seed 0 still runs", true, tc_rng_next(&r1) != 0);

    /* keying with the ITU rule, unit 240 ms */
    fake_clock_t clk = { 1000 };
    tc_key_t key;
    const uint32_t U = 240;
    int wrong = 0, wrong_early = 0;
    for (unsigned i = 0; i < 36; i++) {
        uint32_t cp = tc_morse_practice_char(i);
        tc_key_init(&key, fake_clock_now, &clk, U);
        tc_keyview_t v = key_pattern(&key, &clk, tc_morse_lookup(cp), U, 2.9);
        if (v.complete) wrong_early++;                 /* 2.9 units: letter not over yet */
        clk.t += (uint32_t)(0.2 * U);
        v = tc_key_poll(&key);
        if (!v.complete || v.cp != cp || strcmp(v.pattern, tc_morse_lookup(cp)) != 0) wrong++;
    }
    ROW_INT("all 36 characters keyed exactly are recognised", 0, wrong);
    ROW_INT("not complete before 3 units of pause", 0, wrong_early);

    tc_key_init(&key, fake_clock_now, &clk, U);
    tc_key_press(&key); clk.t += U * 2 - 1; tc_key_release(&key);
    ROW_STR("press of 2 units minus 1 ms is a dot", ".", tc_key_poll(&key).pattern);
    tc_key_clear(&key);
    tc_key_press(&key); clk.t += U * 2; tc_key_release(&key);
    ROW_STR("press of exactly 2 units is a dash", "-", tc_key_poll(&key).pattern);
    tc_key_clear(&key);
    tc_key_press(&key); clk.t += 10; tc_key_release(&key);
    ROW_STR("a 10 ms tap is a dot", ".", tc_key_poll(&key).pattern);
    ROW_BOOL("not complete right after the press", false, tc_key_poll(&key).complete);
    clk.t += 3 * U - 1;
    ROW_BOOL("not complete 1 ms before 3 units", false, tc_key_poll(&key).complete);
    clk.t += 1;
    ROW_BOOL("complete at 3 units", true, tc_key_poll(&key).complete);
    ROW_INT("a dot alone is E", 'E', tc_key_poll(&key).cp);
    /* a new press after the letter is over starts a new letter */
    tc_key_press(&key); clk.t += 3 * U; tc_key_release(&key);
    ROW_STR("new letter after the pause", "-", tc_key_poll(&key).pattern);
    /* an unknown pattern is complete but has no character */
    tc_key_init(&key, fake_clock_now, &clk, U);
    tc_keyview_t v = key_pattern(&key, &clk, "......", U, 3.5);
    ROW_BOOL("unknown pattern: complete", true, v.complete);
    ROW_INT("unknown pattern: no character", 0, v.cp);
    /* too many signals */
    tc_key_init(&key, fake_clock_now, &clk, U);
    v = key_pattern(&key, &clk, ".........", U, 3.5);
    ROW_BOOL("nine signals: overflow flagged", true, v.overflow);
    ROW_INT("nine signals: no character", 0, v.cp);
    ROW_INT("pattern kept to the maximum", TC_KEY_MAX, strlen(v.pattern));
    /* release without press, double press */
    tc_key_init(&key, fake_clock_now, &clk, U);
    tc_key_release(&key);
    ROW_INT("release without press does nothing", 0, tc_key_poll(&key).pattern[0]);
    tc_key_press(&key); tc_key_press(&key); clk.t += 100; tc_key_release(&key);
    ROW_STR("double press counts once", ".", tc_key_poll(&key).pattern);
    /* unit limits */
    tc_key_init(&key, fake_clock_now, &clk, 1);
    ROW_INT("unit raised to the minimum", TC_KEY_UNIT_MIN_MS, key.unit_ms);
    tc_key_init(&key, fake_clock_now, &clk, 99999);
    ROW_INT("unit lowered to the maximum", TC_KEY_UNIT_MAX_MS, key.unit_ms);
    /* clock wrap while keying */
    clk.t = 0xFFFFFFFFu - U;
    tc_key_init(&key, fake_clock_now, &clk, U);
    v = key_pattern(&key, &clk, ".-", U, 3.2);
    ROW_INT("clock wrap: dot dash is A", 'A', v.cp);
}
