/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_seq.h"

bool tc_seq_add(tc_seq_t *q, bool on, unsigned units)
{
    if (q->n >= TC_SEQ_MAX_SEGS || units == 0 || units > 0x7Fu) return false;
    q->seg[q->n++] = (uint8_t)((on ? TC_SEG_ON : 0u) | units);
    return true;
}

unsigned tc_seq_units(const tc_seq_t *q)
{
    unsigned t = 0;
    for (unsigned i = 0; i < q->n; i++) t += TC_SEG_UNITS(q->seg[i]);
    return t;
}

void tc_seqplay_init(tc_seqplay_t *p, tc_now_fn now, void *ctx)
{
    p->q = NULL;
    p->now = now;
    p->ctx = ctx;
    p->unit_ms = TC_UNIT_MS;
    p->start = 0;
    p->running = false;
    p->loop = false;
    p->done = false;
}

void tc_seqplay_start(tc_seqplay_t *p, const tc_seq_t *q, uint32_t unit_ms, bool loop)
{
    p->q = q;
    p->unit_ms = unit_ms < TC_UNIT_MS_MIN ? TC_UNIT_MS_MIN : unit_ms;
    p->loop = loop;
    p->done = false;
    p->start = p->now(p->ctx);
    p->running = (q != NULL && q->n > 0);
}

void tc_seqplay_stop(tc_seqplay_t *p)
{
    p->running = false;
    p->done = false;
}

tc_seqview_t tc_seqplay_poll(tc_seqplay_t *p)
{
    tc_seqview_t v = { false, false, p->done, 0, 0, 0 };
    if (!p->running) return v;
    const tc_seq_t *q = p->q;
    uint64_t pass_units = tc_seq_units(q);
    uint64_t cycle_units = pass_units + (p->loop ? q->repeat_units : 0u);
    uint64_t t = (uint64_t)tc_elapsed(p->now(p->ctx), p->start);
    uint64_t cycle_ms = cycle_units * p->unit_ms;
    uint64_t in_cycle = t;
    if (p->loop) {
        v.pass = (unsigned)(t / cycle_ms);
        in_cycle = t % cycle_ms;
    } else if (t >= pass_units * p->unit_ms) {
        p->running = false;
        p->done = true;
        v.done = true;
        v.pass = 1;
        return v;
    }
    v.running = true;
    uint64_t acc = 0;
    for (unsigned i = 0; i < q->n; i++) {
        uint64_t len = (uint64_t)TC_SEG_UNITS(q->seg[i]) * p->unit_ms;
        if (in_cycle < acc + len) {
            v.on = TC_SEG_IS_ON(q->seg[i]);
            v.seg = i;
            v.ms_to_change = (uint32_t)(acc + len - in_cycle);
            return v;
        }
        acc += len;
    }
    /* the repeat gap */
    v.on = false;
    v.seg = q->n;
    v.ms_to_change = (uint32_t)(cycle_ms - in_cycle);
    return v;
}
