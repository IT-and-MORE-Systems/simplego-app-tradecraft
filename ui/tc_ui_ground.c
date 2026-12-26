/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Section 3: ground-to-air signals and body signals. Tabs: the five ICAO
 * symbols, more symbols (field manuals and symbols rescuers lay), body
 * signals. A tap on a tile opens a detail card.
 */
#include "tc_slide.h"
#include "tc_ui_priv.h"

#define MAXT 40
static lv_obj_t *icao_note, *more_note, *body_note, *body_head2;
static lv_obj_t *tile[MAXT];
static int tile_item[MAXT];            /* >= 0 ground index, <= -2 body index (-2 - i) */
static int n_tiles;
static lv_obj_t *reply[4];
static lv_obj_t *d_fig, *d_title, *d_text, *d_lay_h, *d_lay, *d_conf, *d_motion, *d_close, *d_src;
static lv_obj_t *d_pic;

static void layout_detail(void);

static const char *lang_str(const char *en, const char *de) { return UI.app->lang == TC_LANG_DE ? de : en; }

static void card_gone(int arg) { (void)arg; show(UI.detail, false); }

bool tc_ui_ground_card_close(void)
{
    if (!UI.detail || lv_obj_has_flag(UI.detail, LV_OBJ_FLAG_HIDDEN)) return false;
    tc_slide(TC_SLIDE_SINK, UI.detail, card_gone, 0);
    return true;
}

static void detail_close(lv_event_t *e) { (void)e; (void)tc_ui_ground_card_close(); }

static void detail_open_ground(const tc_ground_t *g)
{
    if (d_pic) lv_obj_delete(d_pic);
    d_pic = mk_symbol(d_fig, 0, 0, 200, g->poly, TC_C_GOLD_TOP, 12);
    lv_label_set_text(d_title, lang_str(g->label_en, g->label_de));
    lv_label_set_text(d_text, lang_str(g->en, g->de));
    const char *lay = g->lay_en ? lang_str(g->lay_en, g->lay_de) : "";
    const char *conf = g->conf_en ? lang_str(g->conf_en, g->conf_de) : "";
    lv_label_set_text(d_lay, lay);
    lv_label_set_text(d_conf, conf);
    show(d_lay_h, g->lay_en != NULL);
    lv_label_set_text(d_lay_h, tr(TC_T_GND_HOW));
    lv_label_set_text(d_motion, "");
    const char *src = g->set == TC_GND_ICAO ? "ICAO Annex 12 (2024)" :
                      g->set == TC_GND_RESCUERS ? "ICAO Annex 12 (2024), rescue units" : "US Army FM 21-76 (1957), not ICAO";
    lv_label_set_text(d_src, src);
    show(UI.detail, true);
    layout_detail();
}

static void detail_open_body(const tc_body_t *b)
{
    if (d_pic) lv_obj_delete(d_pic);
    d_pic = mk_figure(d_fig, 0, 0, 200, b->arm_l, b->arm_r, TC_C_GOLD_TOP, 10, false);
    lv_label_set_text(d_title, lang_str(b->label_en, b->label_de));
    lv_label_set_text(d_text, lang_str(b->en, b->de));
    lv_label_set_text(d_lay, "");
    lv_label_set_text(d_conf, tr(TC_T_GND_DRAWN_NOTE));
    show(d_lay_h, false);
    const char *m = lang_str(b->motion_en, b->motion_de);
    char buf[200];
    snprintf(buf, sizeof buf, "%s%s%s", m[0] ? tr(TC_T_GND_MOTION) : "", m[0] ? ": " : "", m);
    lv_label_set_text(d_motion, buf);
    lv_label_set_text(d_src, "");
    show(UI.detail, true);
    layout_detail();
}

static void card_open(int k)
{
    int it = tile_item[k];
    if (it >= 0) detail_open_ground(&tc_ground[it]);
    else detail_open_body(&tc_body[-2 - it]);
}

static void tile_click(lv_event_t *e)
{
    if (!tc_slide_busy()) tc_slide(TC_SLIDE_RISE, UI.detail, card_open, (int)(intptr_t)lv_event_get_user_data(e));
}

static lv_obj_t *mk_tile(lv_obj_t *p, int x, int y, int w, int h, int item)
{
    lv_obj_t *t = mk_box(p, x, y, w, h);
    lv_obj_set_style_radius(t, 14, 0);
    lv_obj_set_style_bg_color(t, TC_COL(TC_C_SURFACE), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(t, TC_COL(TC_C_TILE_BORDER), 0);
    lv_obj_set_style_border_width(t, 1, 0);
    lv_obj_add_flag(t, LV_OBJ_FLAG_CLICKABLE);
    tile[n_tiles] = t;
    tile_item[n_tiles] = item;
    lv_obj_add_event_cb(t, tile_click, LV_EVENT_CLICKED, (void *)(intptr_t)n_tiles);
    UI.obj[TC_UI_OBJ_TILE0 + n_tiles] = t;
    n_tiles++;
    return t;
}

static lv_obj_t *tile_label(lv_obj_t *t, const lv_font_t *f, int y, int w, const char *text, uint32_t col)
{
    lv_obj_t *l = mk_label(t, f, col);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(l, w);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, text);
    lv_obj_set_pos(l, 0, y);
    return l;
}

void tc_ui_ground_build(lv_obj_t *pane[])
{
    n_tiles = 0;
    /* tab 0: ICAO */
    icao_note = mk_para(pane[0], TC_MARGIN, 6, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    int k = 0;
    for (size_t i = 0; i < tc_ground_count; i++) {
        const tc_ground_t *g = &tc_ground[i];
        if (g->set != TC_GND_ICAO) continue;
        int col = k % 3, row = k / 3;
        lv_obj_t *t = mk_tile(pane[0], TC_MARGIN + col * 143, 50 + row * 176, 134, 166, (int)i);
        mk_symbol(t, 17, 12, 100, g->poly, TC_C_GOLD_TOP, 9);
        tile_label(t, &tc_font_inter_600_17, 122, 134, g->label_en, TC_C_TEXT);
        k++;
    }
    /* tab 1: more */
    more_note = mk_para(pane[1], TC_MARGIN, 6, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    k = 0;
    for (size_t i = 0; i < tc_ground_count; i++) {
        const tc_ground_t *g = &tc_ground[i];
        if (g->set == TC_GND_ICAO) continue;
        int col = k % 5, row = k / 5;
        lv_obj_t *t = mk_tile(pane[1], TC_MARGIN + col * 85, 50 + row * 118, 80, 112, (int)i);
        mk_symbol(t, 10, 8, 60, g->poly, g->set == TC_GND_RESCUERS ? TC_C_TEXT : TC_C_GOLD_TOP, 6);
        tile_label(t, &tc_font_inter_400_13, 72, 80, g->label_en, TC_C_TEXT_SECOND);
        k++;
    }
    /* tab 2: body */
    body_note = mk_para(pane[2], TC_MARGIN, 6, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    for (size_t i = 0; i < tc_body_count; i++) {
        int col = (int)i % 3, row = (int)i / 3;
        lv_obj_t *t = mk_tile(pane[2], TC_MARGIN + col * 143, 34 + row * 128, 134, 120, -2 - (int)i);
        mk_figure(t, 27, 6, 80, tc_body[i].arm_l, tc_body[i].arm_r, TC_C_GOLD_TOP, 4, false);
        tile_label(t, &tc_font_inter_500_15, 90, 134, tc_body[i].label_en, TC_C_TEXT);
    }
    body_head2 = mk_label(pane[2], &tc_font_inter_600_17, TC_C_TEXT);
    for (int i = 0; i < 3; i++) reply[i] = mk_para(pane[2], TC_MARGIN, 450 + i * 40, CONTENT_W, &tc_font_inter_400_13, TC_C_TEXT_SECOND);

    /* the detail card: one for all tiles, above the page */
    UI.detail = mk_box(UI.area, 0, Y_DIV1 + 1, TC_SCREEN_W, TC_AREA_H - Y_DIV1 - 1);
    lv_obj_set_style_bg_color(UI.detail, TC_COL(TC_C_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(UI.detail, LV_OPA_COVER, 0);
    lv_obj_add_flag(UI.detail, LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_CLICKABLE);
    d_fig = mk_box(UI.detail, TC_SCREEN_W / 2 - 100, 14, 200, 200);
    d_title = mk_label(UI.detail, &tc_font_inter_600_28, TC_C_GOLD_TOP);
    d_text = mk_para(UI.detail, TC_MARGIN, 0, CONTENT_W, &tc_font_inter_500_20, TC_C_TEXT);
    d_lay_h = mk_label(UI.detail, &tc_font_inter_600_14, TC_C_TEXT_SECOND);
    d_lay = mk_para(UI.detail, TC_MARGIN, 0, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT);
    d_conf = mk_para(UI.detail, TC_MARGIN, 0, CONTENT_W, &tc_font_inter_400_15, TC_C_WARNING);
    d_motion = mk_para(UI.detail, TC_MARGIN, 0, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    d_src = mk_label(UI.detail, &tc_font_inter_400_13, TC_C_TEXT_DISABLED);
    d_close = mk_button(UI.detail, TC_MARGIN, 0, CONTENT_W, 50, false);
    lv_obj_add_event_cb(d_close, detail_close, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_DETAIL_CLOSE] = d_close;
    d_pic = NULL;
}

static void layout_detail(void)
{
    int y = 222;
    lv_obj_update_layout(d_title);
    lv_obj_set_pos(d_title, TC_MARGIN, y);
    y += lh(&tc_font_inter_600_28) + 6;
    lv_obj_t *seq[] = { d_text, d_lay_h, d_lay, d_conf, d_motion };
    for (int i = 0; i < 5; i++) {
        lv_obj_update_layout(seq[i]);
        if (lv_obj_has_flag(seq[i], LV_OBJ_FLAG_HIDDEN)) continue;
        lv_obj_set_pos(seq[i], TC_MARGIN, y);
        lv_obj_update_layout(seq[i]);
        int h = lv_obj_get_height(seq[i]);
        const char *t = lv_label_get_text(seq[i]);
        if (t && t[0]) y += h + 8;
    }
    lv_obj_set_pos(d_src, TC_MARGIN, TC_AREA_H - Y_DIV1 - 1 - 50 - 14 - 22);
    lv_obj_set_pos(d_close, TC_MARGIN, TC_AREA_H - Y_DIV1 - 1 - 50 - 14);
}

void tc_ui_ground_refresh(void)
{
    bool de = UI.app->lang == TC_LANG_DE;
    lv_label_set_text(icao_note, tr(TC_T_GND_ICAO_NOTE));
    lv_label_set_text(more_note, tr(TC_T_GND_MORE_NOTE));
    lv_label_set_text(body_note, tr(TC_T_GND_BODY_NOTE));
    for (int i = 0; i < n_tiles; i++) {
        int it = tile_item[i];
        lv_obj_t *lab = lv_obj_get_child(tile[i], 1);
        if (it >= 0) lv_label_set_text(lab, de ? tc_ground[it].label_de : tc_ground[it].label_en);
        else lv_label_set_text(lab, de ? tc_body[-2 - it].label_de : tc_body[-2 - it].label_en);
    }
    lv_label_set_text(body_head2, tr(TC_T_GND_FROM_AIRCRAFT));
    lv_obj_set_pos(body_head2, TC_MARGIN, 418);
    for (int i = 0; i < 3 && (size_t)i < tc_aircraft_reply_count; i++)
        lv_label_set_text(reply[i], de ? tc_aircraft_replies[i].de : tc_aircraft_replies[i].en);
    button_set_text(d_close, tr(TC_T_GND_CLOSE));
    layout_detail();
}
