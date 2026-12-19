/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_alpine.h"

#include <string.h>

unsigned tc_alpine_signals(tc_alpine_mode_t m)
{
    return m == TC_ALPINE_ANSWER ? TC_ALPINE_ANSWER_N : TC_ALPINE_DISTRESS_N;
}

uint32_t tc_alpine_interval_ms(tc_alpine_mode_t m)
{
    return m == TC_ALPINE_ANSWER ? TC_ALPINE_ANSWER_INTERVAL_MS
                                 : TC_ALPINE_DISTRESS_INTERVAL_MS;
}

void tc_alpine_init(tc_alpine_t *a, tc_now_fn now, void *ctx)
{
    memset(a, 0, sizeof(*a));
    a->now = now;
    a->ctx = ctx;
}

void tc_alpine_start(tc_alpine_t *a, tc_alpine_mode_t mode)
{
    a->mode = mode;
    a->running = true;
    a->start = a->now(a->ctx);      /* the first signal is at once */
}

void tc_alpine_stop(tc_alpine_t *a) { a->running = false; }

tc_alpine_view_t tc_alpine_poll(const tc_alpine_t *a)
{
    tc_alpine_view_t v;
    memset(&v, 0, sizeof v);
    v.signals = tc_alpine_signals(a->mode);
    if (!a->running) return v;
    v.running = true;
    uint64_t t = tc_elapsed(a->now(a->ctx), a->start);
    uint32_t iv = tc_alpine_interval_ms(a->mode);
    v.cycle = (unsigned)(t / TC_ALPINE_CYCLE_MS);
    uint32_t c = (uint32_t)(t % TC_ALPINE_CYCLE_MS);
    v.ms_in_cycle = c;
    if (c >= TC_ALPINE_WINDOW_MS) {                      /* minute of pause */
        v.pause = true;
        v.signal_no = v.signals;
        v.ms_to_next = TC_ALPINE_CYCLE_MS - c;
        return v;
    }
    unsigned k = c / iv;                                 /* 0-based signal  */
    if (k >= v.signals) k = v.signals - 1;
    uint32_t into = c - k * iv;
    v.signal_no = k + 1;
    v.flash = (into < TC_ALPINE_FLASH_MS);
    if (k + 1 < v.signals) v.ms_to_next = (k + 1) * iv - c;
    else v.ms_to_next = TC_ALPINE_CYCLE_MS - c;          /* next cycle      */
    return v;
}
