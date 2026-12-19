/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Small drawn things: the Morse pattern of a character (true proportions:
 * dash 3 units, dot 1 unit, gap 1 unit), more are added by the sections that
 * need pictograms.
 */
#include "tc_ui_priv.h"

/* A dots-and-dashes row centred (or left aligned) in `box`. unit is the width of a dot. */
void pattern_set(lv_obj_t *box, const char *code, int unit, int gap, uint32_t color, bool centre)
{
    lv_obj_clean(box);
    int n = (int)strlen(code), w = 0;
    for (int i = 0; i < n; i++) w += (code[i] == '-' ? 3 : 1) * unit + (i ? gap : 0);
    int bw = lv_obj_get_width(box), bh = lv_obj_get_height(box);
    int x = centre ? (bw - w) / 2 : 0;
    for (int i = 0; i < n; i++) {
        int mw = (code[i] == '-' ? 3 : 1) * unit;
        lv_obj_t *m = mk_box(box, x, (bh - unit) / 2, mw, unit);
        lv_obj_set_style_radius(m, unit / 2, 0);
        lv_obj_set_style_bg_color(m, TC_COL(color), 0);
        lv_obj_set_style_bg_opa(m, LV_OPA_COVER, 0);
        x += mw + gap;
    }
}

/* ---- pictograms drawn from our own coordinates --------------------------------- */

#include <math.h>

typedef struct {
    int kind;                       /* 0 symbol, 1 figure */
    const int8_t *poly;
    int arm_l, arm_r;
    uint32_t color;
    int width;
    bool flags;
} pic_t;

static void line(lv_layer_t *layer, double x1, double y1, double x2, double y2, uint32_t color, int w)
{
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1.x = (lv_value_precise_t)x1;
    d.p1.y = (lv_value_precise_t)y1;
    d.p2.x = (lv_value_precise_t)x2;
    d.p2.y = (lv_value_precise_t)y2;
    d.color = lv_color_hex(color);
    d.width = w;
    d.round_start = 1;
    d.round_end = 1;
    lv_draw_line(layer, &d);
}

static void tri(lv_layer_t *layer, double x1, double y1, double x2, double y2, double x3, double y3, uint32_t color)
{
    lv_draw_triangle_dsc_t d;
    lv_draw_triangle_dsc_init(&d);
    d.p[0].x = (lv_value_precise_t)x1; d.p[0].y = (lv_value_precise_t)y1;
    d.p[1].x = (lv_value_precise_t)x2; d.p[1].y = (lv_value_precise_t)y2;
    d.p[2].x = (lv_value_precise_t)x3; d.p[2].y = (lv_value_precise_t)y3;
    d.color = lv_color_hex(color);
    d.opa = LV_OPA_COVER;
    lv_draw_triangle(layer, &d);
}

static void disc(lv_layer_t *layer, double cx, double cy, double r, uint32_t color)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(color);
    d.bg_opa = LV_OPA_COVER;
    d.radius = LV_RADIUS_CIRCLE;
    lv_area_t a = { (int32_t)(cx - r), (int32_t)(cy - r), (int32_t)(cx + r), (int32_t)(cy + r) };
    lv_draw_rect(layer, &d, &a);
}

static void figure_draw(lv_layer_t *layer, const lv_area_t *a, const pic_t *p)
{
    double S = (double)(a->x2 - a->x1 + 1);
    double ox = a->x1, oy = a->y1;
    int w = p->width;
    double sx = ox + S * 0.5, sy = oy + S * 0.36;          /* shoulders */
    double hy = oy + S * 0.68;                               /* hips */
    disc(layer, sx, oy + S * 0.19, S * 0.075, p->color);
    line(layer, sx, sy, sx, hy, p->color, w);
    line(layer, sx, hy, sx - S * 0.13, oy + S * 0.99, p->color, w);
    line(layer, sx, hy, sx + S * 0.13, oy + S * 0.99, p->color, w);
    const int ang[2] = { p->arm_l, p->arm_r };
    for (int i = 0; i < 2; i++) {
        double r = ang[i] * 3.14159265358979323846 / 180.0;
        double L = S * 0.31;
        double ex = sx + L * sin(r), ey = sy - L * cos(r);
        line(layer, sx, sy, ex, ey, p->color, w);
        if (p->flags) {                                      /* a semaphore flag: square, red and yellow */
            double f = S * 0.21, dx = sin(r), dy = -cos(r), px = -dy, py = dx;
            double hx = ex, hy2 = ey, tx = ex + dx * f, ty = ey + dy * f;
            double c1x = hx + px * f / 2, c1y = hy2 + py * f / 2, c2x = hx - px * f / 2, c2y = hy2 - py * f / 2;
            double c3x = tx - px * f / 2, c3y = ty - py * f / 2, c4x = tx + px * f / 2, c4y = ty + py * f / 2;
            tri(layer, c1x, c1y, c2x, c2y, c3x, c3y, 0xC8102E);
            tri(layer, c1x, c1y, c3x, c3y, c4x, c4y, 0xFFD100);
        }
    }
}

static void pic_draw(lv_event_t *e)
{
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_obj_t *o = lv_event_get_target_obj(e);
    const pic_t *p = lv_obj_get_user_data(o);
    if (!p) return;
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    if (p->kind == 1) { figure_draw(layer, &a, p); return; }
    double S = (double)(a.x2 - a.x1 + 1), pad = S * 0.08;
    double W = S - 2 * pad;
    double px = 0, py = 0;
    bool have = false;
    for (const int8_t *q = p->poly; q[0] != -2; q += 2) {
        if (q[0] == -1) { have = false; continue; }
        double x = a.x1 + pad + W * q[0] / 100.0, y = a.y1 + pad + W * q[1] / 100.0;
        if (have) line(layer, px, py, x, y, p->color, p->width);
        px = x; py = y; have = true;
    }
}

static void pic_delete(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target_obj(e);
    void *u = lv_obj_get_user_data(o);
    if (u) lv_free(u);
    lv_obj_set_user_data(o, NULL);
}

static lv_obj_t *mk_pic(lv_obj_t *parent, int x, int y, int size, pic_t *tmpl)
{
    lv_obj_t *o = mk_box(parent, x, y, size, size);
    pic_t *p = lv_malloc(sizeof(pic_t));
    *p = *tmpl;
    lv_obj_set_user_data(o, p);
    lv_obj_add_event_cb(o, pic_draw, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_add_event_cb(o, pic_delete, LV_EVENT_DELETE, NULL);
    return o;
}

/* a ground symbol: poly is the table's polyline list */
lv_obj_t *mk_symbol(lv_obj_t *parent, int x, int y, int size, const int8_t *poly, uint32_t color, int width)
{
    pic_t t = { 0, poly, 0, 0, color, width, false };
    return mk_pic(parent, x, y, size, &t);
}

/* a stick figure with the given arm angles (degrees clockwise from up, as seen by the viewer) */
lv_obj_t *mk_figure(lv_obj_t *parent, int x, int y, int size, int arm_l, int arm_r, uint32_t color, int width, bool flags)
{
    pic_t t = { 1, NULL, arm_l, arm_r, color, width, flags };
    return mk_pic(parent, x, y, size, &t);
}

/* ---- signal flags ------------------------------------------------------------------ */

typedef struct { const tc_flag_t *f; uint32_t notch_bg; } flag_pic_t;

static uint32_t flag_rgb(int c)
{
    switch (c) {
    case TC_COL_RED: return 0xC8102E;
    case TC_COL_BLUE: return 0x003DA5;
    case TC_COL_YELLOW: return 0xFFD100;
    case TC_COL_WHITE: return 0xF5F5F5;
    default: return 0x101010;
    }
}

static void flag_draw(lv_event_t *e)
{
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_obj_t *o = lv_event_get_target_obj(e);
    const flag_pic_t *fp = lv_obj_get_user_data(o);
    if (!fp) return;
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    double w = a.x2 - a.x1 + 1, h = a.y2 - a.y1 + 1, sx = w / 300.0, sy = h / 200.0;
    for (unsigned i = 0; i < fp->f->n_prims; i++) {
        const tc_prim_t *p = &fp->f->prims[i];
        uint32_t col = flag_rgb(p->colour);
        if (p->kind == TC_PRIM_RECT) {
            lv_draw_rect_dsc_t d;
            lv_draw_rect_dsc_init(&d);
            d.bg_color = lv_color_hex(col);
            d.bg_opa = LV_OPA_COVER;
            lv_area_t r = { (int32_t)(a.x1 + p->v[0] * sx + 0.5), (int32_t)(a.y1 + p->v[1] * sy + 0.5),
                            (int32_t)(a.x1 + (p->v[0] + p->v[2]) * sx - 0.5), (int32_t)(a.y1 + (p->v[1] + p->v[3]) * sy - 0.5) };
            lv_draw_rect(layer, &d, &r);
        } else if (p->kind == TC_PRIM_CIRCLE) {
            lv_draw_rect_dsc_t d;
            lv_draw_rect_dsc_init(&d);
            d.bg_color = lv_color_hex(col);
            d.bg_opa = LV_OPA_COVER;
            d.radius = LV_RADIUS_CIRCLE;
            double r = p->v[2] * (sx < sy ? sx : sy);
            lv_area_t ar = { (int32_t)(a.x1 + p->v[0] * sx - r), (int32_t)(a.y1 + p->v[1] * sy - r),
                             (int32_t)(a.x1 + p->v[0] * sx + r), (int32_t)(a.y1 + p->v[1] * sy + r) };
            lv_draw_rect(layer, &d, &ar);
        } else {
            int pts = p->n / 2;
            for (int k = 1; k + 1 < pts; k++)            /* fan of triangles: our polygons are convex */
                tri(layer, a.x1 + p->v[0] * sx, a.y1 + p->v[1] * sy, a.x1 + p->v[2 * k] * sx, a.y1 + p->v[2 * k + 1] * sy,
                    a.x1 + p->v[2 * k + 2] * sx, a.y1 + p->v[2 * k + 3] * sy, col);
        }
    }
    if (fp->f->swallowtail)
        tri(layer, a.x1 + 300 * sx + 1, a.y1 - 1, a.x1 + 200 * sx, a.y1 + 100 * sy, a.x1 + 300 * sx + 1, a.y1 + 200 * sy + 1, fp->notch_bg);
}

static void flag_delete(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target_obj(e);
    void *u = lv_obj_get_user_data(o);
    if (u) lv_free(u);
    lv_obj_set_user_data(o, NULL);
}

lv_obj_t *mk_flag(lv_obj_t *parent, int x, int y, int w, int h, const tc_flag_t *f, uint32_t notch_bg)
{
    lv_obj_t *o = mk_box(parent, x, y, w, h);
    flag_pic_t *p = lv_malloc(sizeof(flag_pic_t));
    p->f = f;
    p->notch_bg = notch_bg;
    lv_obj_set_user_data(o, p);
    lv_obj_add_event_cb(o, flag_draw, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_add_event_cb(o, flag_delete, LV_EVENT_DELETE, NULL);
    return o;
}
