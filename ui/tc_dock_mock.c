/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * MOCK OF THE HOST'S DOCK: see tc_dock_mock.h. Not part of the App.
 * Numbers are those of the Dock reference (1 u = 1 px on the 480 px screen).
 */
#include "tc_dock_mock.h"

#include "tc_images.h"
#include "tc_theme.h"

#define DOCK_W        480
#define DOCK_H        TC_DOCK_H                   /* 92 */
#define DOCK_CY       (DOCK_H / 2)                /* 46: the one centre line */
#define GO_D          66
#define GO_TOP        (DOCK_CY - GO_D / 2)        /* 13 */
#define GO_X          ((DOCK_W - GO_D) / 2)       /* 207 */
#define GO_M          24                          /* glow margin of the disc image */
#define CHEV_W        10
#define CHEV_H        18
#define CHEV_TOP      (DOCK_CY - CHEV_H / 2)      /* 37 */
#define CHEV_STEP     12
#define CHEV_GAP      10                          /* between the chevrons and GO */
#define H_W           68
#define H_H           44
#define H_VIS         42
#define H_TOP         (DOCK_CY - H_H / 2)         /* 24 */
#define H_M           24                          /* glow margin of the handle image */
#define IC_REST       25                          /* icon centre from the box's inner edge */
#define IC_BOX        40                          /* 24 u glyph + 8 u glow on each side */

static tc_dock_geo_t s_geo;

static lv_obj_t *img(lv_obj_t *parent, const lv_image_dsc_t *src, int x, int y)
{
    lv_obj_t *im = lv_image_create(parent);
    lv_image_set_src(im, src);
    lv_obj_set_pos(im, x, y);
    lv_obj_remove_flag(im, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return im;
}

static lv_area_t area(int x, int y, int w, int h)
{
    lv_area_t a = { x, y, x + w - 1, y + h - 1 };
    return a;
}

void tc_dock_mock_create(lv_obj_t *parent)
{
    const int top = TC_AREA_H;                     /* the Dock starts under the App area */
    s_geo.dock = area(0, top, DOCK_W, DOCK_H);

    /* the sky: one fixed, seeded star field drawn at the real resolution */
    img(parent, &tc_dock_img_sky, 0, top);
    lv_obj_t *hair = lv_obj_create(parent);        /* hairline 1 u #1E1E21 on top */
    lv_obj_remove_style_all(hair);
    lv_obj_set_pos(hair, 0, top);
    lv_obj_set_size(hair, DOCK_W, 1);
    lv_obj_set_style_bg_color(hair, lv_color_hex(0x1E1E21), 0);
    lv_obj_set_style_bg_opa(hair, LV_OPA_COVER, 0);
    lv_obj_remove_flag(hair, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    s_geo.hairline = area(0, top, DOCK_W, 1);

    /* chevrons: 10 x 18, 2 u apart, 10 u from GO, fading outwards (the Phone's 51, 115, 204) */
    static const int opa[6] = { 51, 115, 204, 204, 115, 51 };
    for (int i = 0; i < 3; i++) {
        int xl = GO_X - CHEV_GAP - 3 * CHEV_STEP + 2 + i * CHEV_STEP;
        int xr = GO_X + GO_D + CHEV_GAP + i * CHEV_STEP;
        lv_obj_t *l = img(parent, &tc_dock_img_chev_l, xl, top + CHEV_TOP);
        lv_obj_set_style_image_opa(l, (lv_opa_t)opa[i], 0);
        lv_obj_t *r = img(parent, &tc_dock_img_chev_r, xr, top + CHEV_TOP);
        lv_obj_set_style_image_opa(r, (lv_opa_t)opa[3 + i], 0);
        s_geo.chev[i] = area(xl, top + CHEV_TOP, CHEV_W, CHEV_H);
        s_geo.chev[3 + i] = area(xr, top + CHEV_TOP, CHEV_W, CHEV_H);
        s_geo.chev_opa[i] = opa[i];
        s_geo.chev_opa[3 + i] = opa[3 + i];
    }

    /* GO: the disc with rim, gradient and glow, and the word */
    img(parent, &tc_dock_img_go_disc, GO_X - GO_M, top + GO_TOP - GO_M);
    img(parent, &tc_dock_img_go_label, GO_X, top + GO_TOP);
    s_geo.go = area(GO_X, top + GO_TOP, GO_D, GO_D);

    /* the side handles: half pills flush to the screen edge, 42 u visible */
    int xr_box = DOCK_W - H_VIS;                   /* 438 */
    int xl_box = H_VIS - H_W;                      /* -26 */
    img(parent, &tc_dock_img_handle_r, xr_box - H_M, top + H_TOP - H_M);
    img(parent, &tc_dock_img_handle_l, xl_box - H_M, top + H_TOP - H_M);
    s_geo.handle[1] = area(xr_box, top + H_TOP, H_W, H_H);
    s_geo.handle[0] = area(xl_box, top + H_TOP, H_W, H_H);

    /* icons: 24 u glyph, resting 25 u from the box's inner edge, on the centre line */
    int cxr = xr_box + IC_REST;                    /* the inner edge of the right handle is its left edge */
    int cxl = xl_box + H_W - IC_REST;              /* the inner edge of the left handle is its right edge */
    img(parent, &tc_dock_img_icon_moon, cxr - IC_BOX / 2, top + DOCK_CY - IC_BOX / 2);
    img(parent, &tc_dock_img_icon_bell, cxl - IC_BOX / 2, top + DOCK_CY - IC_BOX / 2);
    s_geo.icon[1] = area(cxr - 12, top + DOCK_CY - 12, 24, 24);
    s_geo.icon[0] = area(cxl - 12, top + DOCK_CY - 12, 24, 24);
}

void tc_dock_mock_geometry(tc_dock_geo_t *g) { *g = s_geo; }
