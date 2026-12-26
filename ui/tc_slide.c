/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_slide.h"

#include <string.h>

/* LVGL's inside, by path: its umbrella header needs the drivers of every
 * drawing unit of the build */
#include "src/indev/lv_indev_private.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include "src/misc/lv_area_private.h"
#include "tc_ui_priv.h"

#define ONE         1024
#define IN_MS       760
#define BACK_MS     680
#define SMALL_MS    420
#define FINGER_MS   640
#define TINT_MS     280
#define GIVE_WAY    144         /* the page under the new one moves by this */
#define DRAG_MIN    12
#define PICS        3

typedef struct {
    lv_draw_buf_t *buf;
    lv_obj_t *img;
} pic_t;

enum { IDLE, MOVE, STRIP };     /* what S.box shows */

static struct {
    lv_obj_t *area;
    void (*every)(void *ctx, bool on);
    void *ctx;
    lv_timer_t *timer;
    /* the running one */
    int what;
    lv_obj_t *box;              /* over the place, clips, takes the touches */
    pic_t pic[PICS];
    bool tiled;                 /* the pictures cover the box */
    uint32_t t0, ms;
    int from, to, v;
    bool running, fast;
    int (*ease)(int);
    tc_slide_t how;
    lv_obj_t *part;
    int w, h;                   /* the way of the pictures */
    int px, py;                 /* where a part's picture stands in the box */
    /* the strip */
    tc_strip_t strip;
    bool down, drag, refused;
    lv_point_t start;
    uint32_t start_t;
    int start_v;
} S;

/* ---- curves ------------------------------------------------------------------ */

static float cubic(float a, float b, float t)
{
    float u = 1.0f - t;
    return 3.0f * a * t * u * u + 3.0f * b * t * t * u + t * t * t;
}

static int bezier(int t, float x1, float y1, float x2, float y2)
{
    if (t <= 0) return 0;
    if (t >= ONE) return ONE;
    float x = (float)t / (float)ONE, lo = 0.0f, hi = 1.0f, s = x;
    for (int i = 0; i < 16; i++) {
        s = (lo + hi) * 0.5f;
        if (cubic(x1, x2, s) < x) lo = s;
        else hi = s;
    }
    return (int)(cubic(y1, y2, s) * (float)ONE + 0.5f);
}

static int ease_page(int t) { return bezier(t, 0.45f, 0.05f, 0.15f, 1.0f); }
static int ease_side(int t) { return bezier(t, 0.32f, 0.72f, 0.0f, 1.0f); }

/* ---- pictures ------------------------------------------------------------------- */

static void pics_free(void)
{
    for (int i = 0; i < PICS; i++) {
        if (S.pic[i].img) lv_obj_delete(S.pic[i].img);
        if (S.pic[i].buf) {
            lv_image_cache_drop(S.pic[i].buf);
            lv_draw_buf_destroy(S.pic[i].buf);
        }
        S.pic[i] = (pic_t){ NULL, NULL };
    }
}

/* the object as it shows now, as a picture in the box */
static bool pic_take(int i, lv_obj_t *obj)
{
    lv_obj_update_layout(obj);
    lv_draw_buf_t *b = lv_snapshot_take(obj, LV_COLOR_FORMAT_RGB888);
    if (!b) return false;
    lv_obj_t *im = lv_image_create(S.box);
    lv_image_set_src(im, b);
    S.pic[i] = (pic_t){ b, im };
    return true;
}

/* The box has an opaque ground: LVGL draws nothing under it. Where the
 * pictures cover the box its ground is not drawn either. */
static void box_ground(lv_event_t *e)
{
    if (S.tiled) lv_event_stop_processing(e);
}

static void box_open(int what, int y, int h)
{
    S.what = what;
    S.box = mk_box(S.area, 0, y, TC_SCREEN_W, h);
    lv_obj_add_flag(S.box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(S.box, LV_OBJ_FLAG_HIDDEN);         /* until its pictures are there */
    lv_obj_set_style_bg_color(S.box, TC_COL(TC_C_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(S.box, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(S.box, box_ground, LV_EVENT_DRAW_MAIN | LV_EVENT_PREPROCESS, NULL);
}

/* frames at the display's rate, and the step before each of them */
static void fast(bool on)
{
    if (S.fast == on) return;
    S.fast = on;
    if (S.every) S.every(S.ctx, on);
    lv_timer_set_period(S.timer, on ? 1 : 10);
}

static void box_close(void)
{
    if (S.what == IDLE) return;
    S.what = IDLE;
    S.running = false;
    pics_free();
    lv_obj_delete(S.box);
    S.box = NULL;
    fast(false);
}

static void box_show(void)
{
    lv_obj_remove_flag(S.box, LV_OBJ_FLAG_HIDDEN);
    fast(true);
}

static void start(int from, int to, uint32_t ms, int (*ease)(int))
{
    S.from = S.v = from;
    S.to = to;
    S.ms = ms;
    S.ease = ease;
    S.t0 = tc_ui_now();
    S.running = true;
}

/* ---- where the pictures are ---------------------------------------------------------- */

static void place(void)
{
    int v = S.v, w = S.w;
    lv_obj_t *a = S.pic[0].img, *b = S.pic[1].img;
    if (S.what == STRIP) {
        for (int i = 0; i < PICS; i++)
            if (S.pic[i].img) lv_obj_set_x(S.pic[i].img, i * w - v * w / ONE);
        if (S.strip.moved) S.strip.moved(v);
        return;
    }
    switch (S.how) {
    case TC_SLIDE_PUSH:                 /* a: the old page, b: the new one over it */
        lv_obj_set_x(a, -GIVE_WAY * v / ONE);
        lv_obj_set_x(b, w - w * v / ONE);
        break;
    case TC_SLIDE_POP:                  /* a: the new page, b: the old one over it */
        lv_obj_set_x(a, -GIVE_WAY + GIVE_WAY * v / ONE);
        lv_obj_set_x(b, w * v / ONE);
        break;
    case TC_SLIDE_RISE:                 /* a: the page, b: the part over it */
        lv_obj_set_pos(b, S.px, S.py + S.h - S.h * v / ONE);
        break;
    case TC_SLIDE_SINK:
        lv_obj_set_pos(b, S.px, S.py + S.h * v / ONE);
        break;
    case TC_SLIDE_NEXT:                 /* side by side */
        lv_obj_set_x(a, S.px - w * v / ONE);
        lv_obj_set_x(b, S.px + w - w * v / ONE);
        break;
    }
}

/* ---- a change that moves ---------------------------------------------------------------- */

void tc_slide(tc_slide_t how, lv_obj_t *part, void (*change)(int arg), int arg)
{
    tc_slide_end();
    lv_obj_t *page = S.area;
    bool in_part = how == TC_SLIDE_NEXT;
    lv_obj_t *what = in_part ? part : page;
    lv_area_t pa, ar;
    lv_obj_update_layout(page);
    lv_obj_get_coords(page, &ar);
    if (part) lv_obj_get_coords(part, &pa);
    else pa = ar;
    S.how = how;
    S.w = TC_SCREEN_W;
    S.h = lv_area_get_height(&pa);
    S.px = pa.x1 - ar.x1;
    S.py = in_part ? 0 : pa.y1 - ar.y1;

    /* the box is not part of the pictures: it is made after the first one */
    lv_draw_buf_t *before = lv_snapshot_take(what, LV_COLOR_FORMAT_RGB888);
    change(arg);
    if (!before) return;
    lv_draw_buf_t *after = NULL;
    if (how == TC_SLIDE_RISE) {
        lv_obj_update_layout(part);
        lv_obj_get_coords(part, &pa);           /* it was hidden before */
        S.px = pa.x1 - ar.x1;
        S.py = pa.y1 - ar.y1;
        S.h = lv_area_get_height(&pa);
        after = lv_snapshot_take(part, LV_COLOR_FORMAT_RGB888);
    } else {
        lv_obj_update_layout(what);
        after = lv_snapshot_take(what, LV_COLOR_FORMAT_RGB888);
    }
    if (!after) {
        lv_draw_buf_destroy(before);
        return;
    }
    if (in_part) box_open(MOVE, pa.y1 - ar.y1, S.h);
    else box_open(MOVE, 0, lv_area_get_height(&ar));
    /* which one lies under the other */
    lv_draw_buf_t *under = before, *over = after;
    if (how == TC_SLIDE_POP || how == TC_SLIDE_SINK) {
        under = after;
        over = before;
    }
    S.pic[0] = (pic_t){ under, lv_image_create(S.box) };
    S.pic[1] = (pic_t){ over, lv_image_create(S.box) };
    lv_image_set_src(S.pic[0].img, under);
    lv_image_set_src(S.pic[1].img, over);
    if (how == TC_SLIDE_SINK) {
        /* the part as it was: the lower rows of the page before */
        lv_image_set_inner_align(S.pic[1].img, LV_IMAGE_ALIGN_TOP_LEFT);
        lv_obj_set_size(S.pic[1].img, TC_SCREEN_W, S.h);
        lv_image_set_offset_y(S.pic[1].img, -S.py);
    }
    S.tiled = !in_part;
    bool back = how == TC_SLIDE_POP || how == TC_SLIDE_SINK;
    start(0, ONE, in_part ? SMALL_MS : back ? BACK_MS : IN_MS, in_part ? ease_side : ease_page);
    place();
    box_show();
}

/* ---- the sections ------------------------------------------------------------------------- */

void tc_strip_set(const tc_strip_t *s)
{
    if (S.what == STRIP) box_close();
    if (s) S.strip = *s;
    else memset(&S.strip, 0, sizeof(S.strip));
    if (S.strip.moved) S.strip.moved(S.strip.now * ONE);
}

/* the pictures of sections a to b, those that are missing */
static bool strip_open(int a, int b)
{
    if (S.what != STRIP) {
        tc_slide_end();
        S.tiled = true;
        S.w = TC_SCREEN_W;
        S.v = S.strip.now * ONE;
        lv_obj_t *p = S.strip.take(S.strip.now);
        lv_area_t pa, ar;
        lv_obj_update_layout(p);
        lv_obj_get_coords(p, &pa);
        lv_obj_get_coords(S.area, &ar);
        box_open(STRIP, pa.y1 - ar.y1, lv_area_get_height(&pa));
    }
    bool ok = true;
    for (int i = LV_MAX(a, 0); i <= b && i < S.strip.n; i++)
        if (!S.pic[i].buf) ok = pic_take(i, S.strip.take(i)) && ok;
    if (!ok) return false;
    place();
    box_show();
    return true;
}

static void strip_settle(int i)
{
    S.strip.now = i;
    S.strip.settle(i);
    box_close();
    if (S.strip.moved) S.strip.moved(i * ONE);
}

static void strip_to(int i, uint32_t ms)
{
    int at = S.what == STRIP ? S.v : S.strip.now * ONE;
    int a = LV_MIN(at / ONE, i), b = LV_MAX((at + ONE - 1) / ONE, i);
    if (!strip_open(a, b)) {
        strip_settle(i);                /* no memory: it is there at once */
        return;
    }
    start(at, i * ONE, ms, ease_side);
}

void tc_strip_go(int i)
{
    if (i < 0 || i >= S.strip.n || (S.what == IDLE && i == S.strip.now)) return;
    strip_to(i, IN_MS);
}

void tc_strip_finger(const lv_obj_t *const *but, int n)
{
    lv_indev_t *in = lv_indev_get_next(NULL);
    while (in && lv_indev_get_type(in) != LV_INDEV_TYPE_POINTER) in = lv_indev_get_next(in);
    if (!in || S.strip.n < 2) return;
    lv_point_t p;
    lv_indev_get_point(in, &p);
    bool down = lv_indev_get_state(in) == LV_INDEV_STATE_PRESSED;
    if (down && !S.down) {
        S.down = true;
        S.drag = false;
        S.start = p;
        S.start_t = tc_ui_now();
        S.start_v = S.what == STRIP ? S.v : S.strip.now * ONE;
        S.refused = S.what == MOVE || !lv_obj_is_visible(S.area);
        /* only what is on the strip itself: no card and no keyboard over it, nothing beside it */
        lv_obj_t *o = in->pointer.act_obj, *top = S.what == STRIP ? S.box : S.strip.part(S.strip.now);
        lv_area_t a;
        lv_obj_get_coords(top, &a);
        if (!lv_area_is_point_on(&a, &p, 0)) S.refused = true;
        bool on = !o;
        for (const lv_obj_t *q = top; q && !on; q = lv_obj_get_parent(q)) on = q == o;      /* nothing on it is there */
        for (lv_obj_t *q = o; q && !on; q = lv_obj_get_parent(q)) {
            for (int i = 0; i < n; i++)
                if (but[i] && q == but[i]) S.refused = true;
            on = q == top;
        }
        if (!on) S.refused = true;
        if (!S.refused && S.what == STRIP) S.running = false;   /* the finger holds it */
        return;
    }
    if (!S.down) return;
    int dx = p.x - S.start.x, dy = p.y - S.start.y;
    if (down) {
        if (S.refused) return;
        if (!S.drag) {
            if (LV_ABS(dy) > DRAG_MIN && LV_ABS(dy) >= LV_ABS(dx)) S.refused = S.what != STRIP;
            if (S.refused || LV_ABS(dx) < DRAG_MIN || LV_ABS(dx) <= LV_ABS(dy)) return;
            S.drag = true;
            lv_indev_wait_release(in);          /* no button under the finger is pressed any more */
        }
        int v = S.start_v - dx * ONE / S.w, end = (S.strip.n - 1) * ONE;
        if (v < 0) v = v * 3 / 10;                          /* at the ends it gives way like rubber */
        if (v > end) v = end + (v - end) * 3 / 10;
        int lo = LV_CLAMP(0, v, end) / ONE;
        S.tiled = v >= 0 && v <= end;
        if (S.what != STRIP || !S.pic[lo].buf || (v > lo * ONE && lo + 1 < S.strip.n && !S.pic[lo + 1].buf)) {
            if (!strip_open(lo, lo + 1)) {
                strip_settle(S.strip.now);      /* no memory: back to where it was */
                S.refused = true;
                return;
            }
        }
        if (v != S.v) {
            S.v = v;
            place();
        }
        return;
    }
    S.down = false;
    if (S.refused || S.what != STRIP) return;
    /* to the nearer one, or where a quick move goes */
    int end = S.strip.n - 1, to = LV_CLAMP(0, (S.v + ONE / 2) / ONE, end);
    if (S.drag && (uint32_t)LV_ABS(dx) * 10 > (tc_ui_now() - S.start_t) * 4) {
        to = dx < 0 ? S.v / ONE + 1 : LV_MAX(S.v, 0) / ONE;
        to = LV_CLAMP(0, to, end);
    }
    S.tiled = S.v >= 0 && S.v <= end * ONE;
    strip_to(to, FINGER_MS);
}

/* ---- the step ------------------------------------------------------------------------------- */

static void step_cb(lv_timer_t *t)
{
    (void)t;
    if (!S.running) return;
    uint32_t at = tc_ui_now() - S.t0;
    if (at >= S.ms) {
        S.running = false;
        S.v = S.to;
        if (S.what == STRIP) strip_settle(S.to / ONE);
        else box_close();
        return;
    }
    int v = S.from + (S.to - S.from) * S.ease((int)(at * ONE / S.ms)) / ONE;
    if (v == S.v) return;
    S.v = v;
    place();
}

void tc_slide_init(lv_obj_t *area, void (*every_frame)(void *ctx, bool on), void *ctx)
{
    tc_slide_done();
    S.area = area;
    S.every = every_frame;
    S.ctx = ctx;
    S.timer = lv_timer_create(step_cb, 10, NULL);
}

void tc_slide_end(void)
{
    if (S.what == STRIP) strip_settle(LV_CLAMP(0, (S.running ? S.to : S.v + ONE / 2) / ONE, S.strip.n - 1));
    else box_close();
}

void tc_slide_done(void)
{
    if (!S.timer) return;
    box_close();
    lv_timer_delete(S.timer);
    memset(&S, 0, sizeof(S));
}

bool tc_slide_busy(void) { return S.what != IDLE; }

/* ---- colours ----------------------------------------------------------------------------------- */

uint32_t tc_mix(uint32_t a, uint32_t b, int v)
{
    uint32_t out = 0;
    for (int sh = 0; sh <= 16; sh += 8) {
        int x = (int)((a >> sh) & 0xFF), y = (int)((b >> sh) & 0xFF);
        out |= (uint32_t)(x + (y - x) * v / ONE) << sh;
    }
    return out;
}

void tc_tint(lv_obj_t *obj, bool on, void (*paint)(lv_obj_t *obj, int v))
{
    /* where it is and where it goes: in the object's own user data */
    intptr_t u = (intptr_t)lv_obj_get_user_data(obj);
    bool known = (u & 0x10000) != 0, was = (u & 0x20000) != 0;
    if (known && was == on) return;
    lv_obj_set_user_data(obj, (void *)(intptr_t)(0x10000 | (on ? 0x20000 : 0)));
    lv_anim_exec_xcb_t cb = (lv_anim_exec_xcb_t)paint;
    lv_anim_delete(obj, cb);
    if (!known) {                       /* the first time it is just so */
        paint(obj, on ? ONE : 0);
        return;
    }
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, cb);
    lv_anim_set_values(&a, on ? 0 : ONE, on ? ONE : 0);
    lv_anim_set_duration(&a, TINT_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}
