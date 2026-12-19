/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * International Alpine Distress Signal (see docs/SOURCES.md):
 *   distress  six signals within one minute, evenly spaced (one every 10 s),
 *             then one minute of pause, then the same again, until help comes
 *   answer    three signals within one minute (one every 20 s), then a pause
 *             of one minute
 * A signal is a call, a whistle blast or a light. Here it is a large flash
 * on the screen of TC_ALPINE_FLASH_MS. The timer runs on an injected clock.
 */
#ifndef TC_ALPINE_H
#define TC_ALPINE_H

#include "tc_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { TC_ALPINE_DISTRESS = 0, TC_ALPINE_ANSWER = 1 } tc_alpine_mode_t;

#define TC_ALPINE_WINDOW_MS     60000u     /* the minute with the signals  */
#define TC_ALPINE_PAUSE_MS      60000u     /* the minute of pause          */
#define TC_ALPINE_CYCLE_MS      (TC_ALPINE_WINDOW_MS + TC_ALPINE_PAUSE_MS)
#define TC_ALPINE_FLASH_MS      1000u
#define TC_ALPINE_DISTRESS_N    6u
#define TC_ALPINE_ANSWER_N      3u
#define TC_ALPINE_DISTRESS_INTERVAL_MS  (TC_ALPINE_WINDOW_MS / TC_ALPINE_DISTRESS_N)
#define TC_ALPINE_ANSWER_INTERVAL_MS    (TC_ALPINE_WINDOW_MS / TC_ALPINE_ANSWER_N)

typedef struct {
    tc_now_fn now;
    void *ctx;
    tc_alpine_mode_t mode;
    bool running;
    uint32_t start;
} tc_alpine_t;

typedef struct {
    bool running;
    bool flash;              /* a signal is shown right now               */
    bool pause;              /* in the minute of pause                    */
    unsigned signal_no;      /* number of the current or last signal, 1.. */
    unsigned signals;        /* signals per minute of this mode (6 or 3)  */
    unsigned cycle;          /* finished cycles                           */
    uint32_t ms_to_next;     /* until the next signal (or the next cycle) */
    uint32_t ms_in_cycle;
} tc_alpine_view_t;

void tc_alpine_init(tc_alpine_t *a, tc_now_fn now, void *ctx);
void tc_alpine_start(tc_alpine_t *a, tc_alpine_mode_t mode);
void tc_alpine_stop(tc_alpine_t *a);
tc_alpine_view_t tc_alpine_poll(const tc_alpine_t *a);

unsigned tc_alpine_signals(tc_alpine_mode_t m);
uint32_t tc_alpine_interval_ms(tc_alpine_mode_t m);

#ifdef __cplusplus
}
#endif
#endif /* TC_ALPINE_H */
