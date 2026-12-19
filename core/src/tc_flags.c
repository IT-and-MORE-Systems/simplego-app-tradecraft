/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_flags.h"

/* is (px,py) inside the convex polygon v[0..n/2) ? (either winding) */
static bool in_poly(const int16_t *v, int n, int px, int py)
{
    int pos = 0, neg = 0;
    int pts = n / 2;
    for (int i = 0; i < pts; i++) {
        int x1 = v[2 * i], y1 = v[2 * i + 1];
        int x2 = v[2 * ((i + 1) % pts)], y2 = v[2 * ((i + 1) % pts) + 1];
        long c = (long)(x2 - x1) * (py - y1) - (long)(y2 - y1) * (px - x1);
        if (c > 0) pos++;
        else if (c < 0) neg++;
    }
    return pos == 0 || neg == 0;
}

int tc_flag_colour_at(const tc_flag_t *f, int x, int y)
{
    if (x < 0 || y < 0 || x > 299 || y > 199) return TC_COL_NONE;
    if (f->swallowtail) {
        static const int16_t notch[6] = { 300, 0, 200, 100, 300, 200 };
        if (in_poly(notch, 6, x, y)) return TC_COL_NONE;
    }
    int col = TC_COL_NONE;
    for (unsigned i = 0; i < f->n_prims; i++) {
        const tc_prim_t *p = &f->prims[i];
        bool in = false;
        switch (p->kind) {
        case TC_PRIM_RECT:
            in = x >= p->v[0] && x < p->v[0] + p->v[2] && y >= p->v[1] && y < p->v[1] + p->v[3];
            break;
        case TC_PRIM_CIRCLE: {
            long dx = x - p->v[0], dy = y - p->v[1];
            in = dx * dx + dy * dy <= (long)p->v[2] * p->v[2];
            break;
        }
        default:
            in = in_poly(p->v, p->n, x, y);
        }
        if (in) col = p->colour;
    }
    return col;
}

const tc_flag_t *tc_flag_find(char letter)
{
    if (letter >= 'a' && letter <= 'z') letter = (char)(letter - 32);
    for (size_t i = 0; i < tc_flag_count; i++) if (tc_flags[i].letter == letter) return &tc_flags[i];
    return NULL;
}

const tc_sema_t *tc_sema_find(char letter)
{
    if (letter >= 'a' && letter <= 'z') letter = (char)(letter - 32);
    for (size_t i = 0; i < tc_sema_count; i++) if (tc_sema[i].letter == letter) return &tc_sema[i];
    return NULL;
}
