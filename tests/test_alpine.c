/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Alpine distress signal timer on an injected clock.
 */
#include "tests.h"
#include "test_util.h"
#include "tc_alpine.h"

/* count the rising edges of the flash polling every `step` ms from 0 to `to` */
static void edges(tc_alpine_t *a, fake_clock_t *c, uint32_t to, uint32_t step,
                  uint32_t *at, int cap, int *n)
{
    bool prev = false;
    *n = 0;
    for (uint32_t t = 0; t <= to; t += step) {
        c->t = 1000000u + t;
        tc_alpine_view_t v = tc_alpine_poll(a);
        if (v.flash && !prev && *n < cap) at[(*n)++] = t;
        prev = v.flash;
    }
}

void test_alpine(void)
{
    test_group("alpine distress signal");
    ROW_INT("distress: signals per minute", 6, tc_alpine_signals(TC_ALPINE_DISTRESS));
    ROW_INT("answer: signals per minute", 3, tc_alpine_signals(TC_ALPINE_ANSWER));
    ROW_INT("distress: interval 10 s", 10000, tc_alpine_interval_ms(TC_ALPINE_DISTRESS));
    ROW_INT("answer: interval 20 s", 20000, tc_alpine_interval_ms(TC_ALPINE_ANSWER));
    ROW_INT("pause is one minute", 60000, TC_ALPINE_PAUSE_MS);
    ROW_INT("cycle is two minutes", 120000, TC_ALPINE_CYCLE_MS);

    fake_clock_t clk = { 1000000 };
    tc_alpine_t a;
    tc_alpine_init(&a, fake_clock_now, &clk);
    ROW_BOOL("not running before start", false, tc_alpine_poll(&a).running);

    uint32_t at[64];
    int n;
    clk.t = 1000000u;
    tc_alpine_start(&a, TC_ALPINE_DISTRESS);
    edges(&a, &clk, 10 * 60000u - 50u, 50, at, 64, &n);
    ROW_INT("distress, 10 minutes: five cycles of six signals", 30, n);
    const uint32_t want_d[] = {0, 10000, 20000, 30000, 40000, 50000, 120000, 130000};
    for (int i = 0; i < 8; i++) {
        char name[64];
        snprintf(name, sizeof name, "distress signal %d starts at (ms)", i + 1);
        ROW_INT(name, want_d[i], at[i]);
    }
    int in_pause = 0;
    for (int i = 0; i < n; i++) if ((at[i] % 120000u) >= 60000u) in_pause++;
    ROW_INT("no signal in any minute of pause", 0, in_pause);
    for (int m = 0; m < 10; m++) {
        int cnt = 0;
        for (int i = 0; i < n; i++) if (at[i] / 60000u == (uint32_t)m) cnt++;
        char name[64];
        snprintf(name, sizeof name, "distress minute %d: signals", m + 1);
        ROW_INT(name, (m % 2 == 0) ? 6 : 0, cnt);
    }

    clk.t = 1000000u;
    tc_alpine_start(&a, TC_ALPINE_ANSWER);
    edges(&a, &clk, 10 * 60000u - 50u, 50, at, 64, &n);
    ROW_INT("answer, 10 minutes: five cycles of three signals", 15, n);
    const uint32_t want_a[] = {0, 20000, 40000, 120000, 140000, 160000};
    for (int i = 0; i < 6; i++) {
        char name[64];
        snprintf(name, sizeof name, "answer signal %d starts at (ms)", i + 1);
        ROW_INT(name, want_a[i], at[i]);
    }

    /* the flash lasts one second */
    clk.t = 1000000u;
    tc_alpine_start(&a, TC_ALPINE_DISTRESS);
    clk.t = 1000000u + 999;   ROW_BOOL("flash still on at 999 ms", true, tc_alpine_poll(&a).flash);
    clk.t = 1000000u + 1000;  ROW_BOOL("flash off at 1000 ms", false, tc_alpine_poll(&a).flash);
    clk.t = 1000000u + 10000; ROW_BOOL("second flash at 10 s", true, tc_alpine_poll(&a).flash);

    /* the view */
    clk.t = 1000000u + 25000;
    tc_alpine_view_t v = tc_alpine_poll(&a);
    ROW_INT("t=25 s: signal number", 3, v.signal_no);
    ROW_INT("t=25 s: to the next signal", 5000, v.ms_to_next);
    ROW_BOOL("t=25 s: not in the pause", false, v.pause);
    clk.t = 1000000u + 55000;
    v = tc_alpine_poll(&a);
    ROW_INT("t=55 s: signal number 6", 6, v.signal_no);
    ROW_INT("t=55 s: the next signal is in the next cycle, in 65 s", 65000, v.ms_to_next);
    clk.t = 1000000u + 60000;
    v = tc_alpine_poll(&a);
    ROW_BOOL("t=60 s: pause begins", true, v.pause);
    ROW_INT("t=60 s: 60 s until the next signal", 60000, v.ms_to_next);
    clk.t = 1000000u + 119999;
    v = tc_alpine_poll(&a);
    ROW_BOOL("t=119.999 s: still pause", true, v.pause);
    ROW_INT("t=119.999 s: 1 ms to go", 1, v.ms_to_next);
    clk.t = 1000000u + 120000;
    v = tc_alpine_poll(&a);
    ROW_INT("t=120 s: second cycle", 1, v.cycle);
    ROW_BOOL("t=120 s: flash", true, v.flash);
    ROW_INT("t=120 s: signal number 1", 1, v.signal_no);

    tc_alpine_stop(&a);
    ROW_BOOL("stopped", false, tc_alpine_poll(&a).running);
    ROW_BOOL("stopped: no flash", false, tc_alpine_poll(&a).flash);

    /* clock wrap */
    clk.t = 0xFFFFFFFFu - 4999u;
    tc_alpine_start(&a, TC_ALPINE_DISTRESS);
    clk.t += 10001u;                     /* wraps; 10.001 s after the start */
    v = tc_alpine_poll(&a);
    ROW_INT("clock wrap: second signal", 2, v.signal_no);
    ROW_BOOL("clock wrap: flash on", true, v.flash);
}
