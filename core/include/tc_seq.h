/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * A signal as a list of segments (on or off, a number of units) and a player
 * that walks it on an injected clock. Morse and the tap code both use it.
 * One unit is TC_UNIT_MS; with 200 ms the shortest on+off pair is 400 ms,
 * so the flash rate is at most 2.5 per second (TC_MIN_ONSET_MS).
 */
#ifndef TC_SEQ_H
#define TC_SEQ_H

#include "tc_common.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TC_UNIT_MS        200u
#define TC_UNIT_MS_MIN    200u        /* hard lower limit (flash rate)    */

#define TC_SEG_ON         0x80u
#define TC_SEG_UNITS(s)   ((unsigned)((s) & 0x7Fu))
#define TC_SEG_IS_ON(s)   (((s) & TC_SEG_ON) != 0u)
#define TC_SEQ_MAX_SEGS   1400

typedef struct {
    uint8_t  seg[TC_SEQ_MAX_SEGS];
    uint16_t n;                  /* number of segments, the last is a mark */
    uint8_t  repeat_units;       /* silence before a repeat (0: no repeat)  */
} tc_seq_t;

/* append a segment; false if full or units is 0 or above 127 */
bool tc_seq_add(tc_seq_t *q, bool on, unsigned units);
unsigned tc_seq_units(const tc_seq_t *q);

typedef struct {
    const tc_seq_t *q;
    tc_now_fn now;
    void *ctx;
    uint32_t unit_ms;
    uint32_t start;
    bool running;
    bool loop;
    bool done;                   /* played once to the end, no loop        */
} tc_seqplay_t;

typedef struct {
    bool running;
    bool on;                     /* light on right now                     */
    bool done;
    unsigned seg;                /* index of the segment now playing       */
    unsigned pass;               /* how many full passes are finished      */
    uint32_t ms_to_change;       /* time until on/off changes              */
} tc_seqview_t;

void tc_seqplay_init(tc_seqplay_t *p, tc_now_fn now, void *ctx);
/* The unit is clamped to at least TC_UNIT_MS_MIN. q must outlive playing. */
void tc_seqplay_start(tc_seqplay_t *p, const tc_seq_t *q, uint32_t unit_ms, bool loop);
void tc_seqplay_stop(tc_seqplay_t *p);
tc_seqview_t tc_seqplay_poll(tc_seqplay_t *p);

#ifdef __cplusplus
}
#endif
#endif /* TC_SEQ_H */
