/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * The page's movements. Nothing changes from one frame to the next: what goes
 * and what comes are taken as pictures, and the pictures slide.
 *
 *   sections side by side      a strip that also follows the finger
 *   a page of its own          comes from the right over the old one, which
 *                              gives way a little; back the other way
 *   a card or a list           comes from below, and goes down again
 *   another question or phrase the old one out to the left, the new one in
 *
 * Whatever a page needs time for (it is built, its texts are set, its
 * pictures are taken) happens before the first frame, while the old one
 * stands. Curves and times are the SimpleGo template's.
 */
#ifndef TC_SLIDE_H
#define TC_SLIDE_H

#include "lvgl.h"

typedef enum {
    TC_SLIDE_PUSH,      /* the new page from the right */
    TC_SLIDE_POP,       /* the old page away to the right */
    TC_SLIDE_RISE,      /* `part` shows and comes from below */
    TC_SLIDE_SINK,      /* `part` goes down and is hidden */
    TC_SLIDE_NEXT       /* the new content of `part` from the right */
} tc_slide_t;

/* every_frame: something moves, the host draws a frame at each refresh of
 * the display (may be NULL); `area` is the page */
void tc_slide_init(lv_obj_t *area, void (*every_frame)(void *ctx, bool on), void *ctx);
void tc_slide_end(void);            /* what moves is there at once */
void tc_slide_done(void);           /* the page goes: nothing is left */

/* Do `change`, and let it move. part: what moves (RISE, SINK, NEXT), else
 * NULL. Without memory for the pictures the change shows at once. */
void tc_slide(tc_slide_t how, lv_obj_t *part, void (*change)(int arg), int arg);

/* The strip of a page's sections. part gives section i's object; take shows
 * it with its content, standing still, for its picture; settle makes it the
 * chosen one, at the end. */
typedef struct {
    int n;                          /* how many sections, 0: none now */
    int now;                        /* the chosen one */
    lv_obj_t *(*part)(int i);
    lv_obj_t *(*take)(int i);
    void (*settle)(int i);
    void (*moved)(int v);           /* where the strip is, 1024 a section: for the line under the names */
} tc_strip_t;
void tc_strip_set(const tc_strip_t *s);
void tc_strip_go(int i);
/* a finger that moves sideways on the page takes the strip along; not from
 * `but` (a text field, a key that is held) */
void tc_strip_finger(const lv_obj_t *const *but, int n);

bool tc_slide_busy(void);

/* a colour on its way: 0..1024 of `on`, about 280 ms */
void tc_tint(lv_obj_t *obj, bool on, void (*paint)(lv_obj_t *obj, int v));
uint32_t tc_mix(uint32_t a, uint32_t b, int v);

#endif
