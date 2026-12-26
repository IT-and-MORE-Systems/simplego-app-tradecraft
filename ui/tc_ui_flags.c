/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Section 6: flag semaphore and the International Code of Signals flags. Our
 * own drawings; a tap on a tile opens a detail card.
 */
#include "tc_slide.h"
#include "tc_ui_priv.h"

static lv_obj_t *sema_note, *flag_note, *spec_head;
static lv_obj_t *sema_tile[26], *flag_tile[26], *spec_tile[3];
static lv_obj_t *d_fig, *d_title, *d_text, *d_text2, *d_text3, *d_close, *d_pic;

static const char *ls(const char *en, const char *de) { return UI.app->lang == TC_LANG_DE ? de : en; }

static void layout_detail(void)
{
    int y = 244;
    lv_obj_t *seq[] = { d_title, d_text, d_text2, d_text3 };
    for (int i = 0; i < 4; i++) {
        const char *t = lv_label_get_text(seq[i]);
        if (!t || !t[0]) continue;
        lv_obj_set_pos(seq[i], TC_MARGIN, y);
        lv_obj_update_layout(seq[i]);
        y += lv_obj_get_height(seq[i]) + (i == 0 ? 6 : 10);
    }
    lv_obj_set_pos(d_close, TC_MARGIN, TC_AREA_H - Y_DIV1 - 1 - 50 - 14);
}

static void card_gone(int arg) { (void)arg; show(UI.flag_detail, false); }

bool tc_ui_flags_card_close(void)
{
    if (!UI.flag_detail || lv_obj_has_flag(UI.flag_detail, LV_OBJ_FLAG_HIDDEN)) return false;
    tc_slide(TC_SLIDE_SINK, UI.flag_detail, card_gone, 0);
    return true;
}

static void detail_close(lv_event_t *e) { (void)e; (void)tc_ui_flags_card_close(); }

static void open_sema(int idx)
{
    if (d_pic) lv_obj_delete(d_pic);
    int al, ar;
    char title[24] = "", t1[160] = "", t2[160] = "";
    if (idx < 26) {
        const tc_sema_t *s = &tc_sema[idx];
        al = s->arm_l; ar = s->arm_r;
        snprintf(title, sizeof title, "%c", s->letter);
        if (s->digit) { char dd[8]; snprintf(dd, sizeof dd, "%c", s->digit); snprintf(t1, sizeof t1, tr(TC_T_FL_DIGIT), dd); }
        if (s->letter == 'J') snprintf(t1, sizeof t1, "%s", tr(TC_T_FL_LETTERS_SIGN));
    } else {
        const tc_sema_special_t *s = &tc_sema_specials[idx - 26 + (idx - 26 >= 1 ? 1 : 0)];
        al = s->arm_l; ar = s->arm_r;
        static const tc_text_id_t nm[4] = { TC_T_FL_REST, TC_T_FL_LETTERS_SIGN, TC_T_FL_NUMERALS, TC_T_FL_ANNUL };
        static const tc_text_id_t tx[4] = { TC_T_FL_REST_TEXT, TC_T_FL_LETTERS_SIGN, TC_T_FL_NUMERALS_TEXT, TC_T_FL_ANNUL_TEXT };
        int k = (int)(s - tc_sema_specials);
        snprintf(title, sizeof title, "%s", tr(nm[k]));
        snprintf(t1, sizeof t1, "%s", tr(tx[k]));
    }
    d_pic = mk_figure(d_fig, 0, 0, 200, al, ar, TC_C_GOLD_TOP, 10, true);
    lv_label_set_text(d_title, title);
    lv_label_set_text(d_text, t1);
    lv_label_set_text(d_text2, t2);
    lv_label_set_text(d_text3, tr(TC_T_FL_SEMA_NOTE));
    show(UI.flag_detail, true);
    layout_detail();
}

static void open_flag(int idx)
{
    if (d_pic) lv_obj_delete(d_pic);
    const tc_flag_t *f = &tc_flags[idx];
    lv_obj_set_size(d_fig, 270, 180);
    lv_obj_set_pos(d_fig, TC_SCREEN_W / 2 - 135, 20);
    d_pic = mk_flag(d_fig, 0, 0, 270, 180, f, TC_C_BACKGROUND);
    char title[64];
    snprintf(title, sizeof title, "%c  %s", f->letter, f->name);
    lv_label_set_text(d_title, title);
    lv_label_set_text(d_text, f->en ? ls(f->en, f->de) : tr(TC_T_FL_NO_MEANING));
    char alt[320] = "";
    if (f->alt_en) snprintf(alt, sizeof alt, "%s: %s", tr(TC_T_FL_ALT_NOTE), ls(f->alt_en, f->alt_de));
    lv_label_set_text(d_text2, alt);
    lv_label_set_text(d_text3, tr(TC_T_FL_FLAGS_NOTE));
    show(UI.flag_detail, true);
    lv_obj_set_pos(d_title, TC_MARGIN, 214);
    layout_detail();
    lv_obj_set_pos(d_title, TC_MARGIN, 214);
    int y = 214 + lh(&tc_font_inter_600_28) + 6;
    lv_obj_t *seq[] = { d_text, d_text2, d_text3 };
    for (int i = 0; i < 3; i++) {
        lv_obj_set_pos(seq[i], TC_MARGIN, y);
        lv_obj_update_layout(seq[i]);
        const char *t = lv_label_get_text(seq[i]);
        if (t && t[0]) y += lv_obj_get_height(seq[i]) + 10;
    }
}

static void sema_card(int idx)
{
    lv_obj_set_size(d_fig, 200, 200);
    lv_obj_set_pos(d_fig, TC_SCREEN_W / 2 - 100, 14);
    open_sema(idx);
}

static void sema_click(lv_event_t *e)
{
    if (!tc_slide_busy()) tc_slide(TC_SLIDE_RISE, UI.flag_detail, sema_card, (int)(intptr_t)lv_event_get_user_data(e));
}

static void flag_click(lv_event_t *e)
{
    if (!tc_slide_busy()) tc_slide(TC_SLIDE_RISE, UI.flag_detail, open_flag, (int)(intptr_t)lv_event_get_user_data(e));
}

static lv_obj_t *mk_tile(lv_obj_t *p, int x, int y, int w, int h, lv_event_cb_t cb, int idx, int objslot)
{
    lv_obj_t *t = mk_box(p, x, y, w, h);
    lv_obj_set_style_radius(t, 12, 0);
    lv_obj_set_style_bg_color(t, TC_COL(TC_C_SURFACE), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(t, TC_COL(TC_C_TILE_BORDER), 0);
    lv_obj_set_style_border_width(t, 1, 0);
    lv_obj_add_flag(t, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(t, cb, LV_EVENT_CLICKED, (void *)(intptr_t)idx);
    UI.obj[TC_UI_OBJ_TILE0 + objslot] = t;
    return t;
}

void tc_ui_flags_build(lv_obj_t *pane[])
{
    sema_note = mk_para(pane[0], TC_MARGIN, 4, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    for (int i = 0; i < 26; i++) {
        int col = i % 6, row = i / 6;
        lv_obj_t *t = mk_tile(pane[0], TC_MARGIN + col * 71, 32 + row * 84, 66, 78, sema_click, i, TC_UI_OBJ_SEMA0 - TC_UI_OBJ_TILE0 + i);
        mk_figure(t, 5, 3, 56, tc_sema[i].arm_l, tc_sema[i].arm_r, TC_C_GOLD_TOP, 3, true);
        lv_obj_t *l = mk_label(t, &tc_font_inter_600_17, TC_C_TEXT);
        char c[2] = { tc_sema[i].letter, 0 };
        lv_label_set_text(l, c);
        lv_obj_set_pos(l, 33 - 6, 57);
        sema_tile[i] = t;
    }
    spec_head = mk_label(pane[0], &tc_font_inter_600_14, TC_C_TEXT_SECOND);
    static const int sidx[3] = { 3, 2, 0 };      /* numerals, annul, rest (positions in the specials list: 0 rest, 1 letters, 2 numerals, 3 annul) */
    (void)sidx;
    for (int k = 0; k < 3; k++) {
        int sp = k == 0 ? 2 : (k == 1 ? 3 : 0);
        lv_obj_t *t = mk_tile(pane[0], TC_MARGIN + k * 143, 468, 134, 100, sema_click, 26 + (sp > 0 ? sp - 1 : 0), TC_UI_OBJ_SEMA0 - TC_UI_OBJ_TILE0 + 26 + k);
        mk_figure(t, 37, 2, 60, tc_sema_specials[sp].arm_l, tc_sema_specials[sp].arm_r, TC_C_GOLD_TOP, 3, true);
        lv_obj_t *l = mk_label(t, &tc_font_inter_500_15, TC_C_TEXT);
        lv_obj_set_pos(l, 0, 68);
        lv_obj_set_width(l, 134);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
        spec_tile[k] = t;
    }
    flag_note = mk_para(pane[1], TC_MARGIN, 4, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    for (int i = 0; i < 26; i++) {
        int col = i % 6, row = i / 6;
        lv_obj_t *t = mk_tile(pane[1], TC_MARGIN + col * 71, 32 + row * 84, 66, 78, flag_click, i, TC_UI_OBJ_FLAGT0 - TC_UI_OBJ_TILE0 + i);
        mk_flag(t, 7, 7, 52, 35, &tc_flags[i], TC_C_SURFACE);
        lv_obj_t *l = mk_label(t, &tc_font_inter_600_17, TC_C_TEXT);
        char c[2] = { tc_flags[i].letter, 0 };
        lv_label_set_text(l, c);
        lv_obj_set_pos(l, 33 - 6, 50);
        flag_tile[i] = t;
    }

    /* the detail card of this section (the ground section has its own) */
    lv_obj_t *card = mk_box(UI.area, 0, Y_DIV1 + 1, TC_SCREEN_W, TC_AREA_H - Y_DIV1 - 1);
    lv_obj_set_style_bg_color(card, TC_COL(TC_C_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_add_flag(card, LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_CLICKABLE);
    d_fig = mk_box(card, TC_SCREEN_W / 2 - 100, 14, 200, 200);
    d_title = mk_label(card, &tc_font_inter_600_28, TC_C_GOLD_TOP);
    lv_label_set_long_mode(d_title, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(d_title, CONTENT_W);
    d_text = mk_para(card, TC_MARGIN, 0, CONTENT_W, &tc_font_inter_500_20, TC_C_TEXT);
    d_text2 = mk_para(card, TC_MARGIN, 0, CONTENT_W, &tc_font_inter_400_17, TC_C_TEXT_SECOND);
    d_text3 = mk_para(card, TC_MARGIN, 0, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_DISABLED);
    d_close = mk_button(card, TC_MARGIN, 0, CONTENT_W, 50, false);
    lv_obj_add_event_cb(d_close, detail_close, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_FLAG_DETAIL_CLOSE] = d_close;
    UI.flag_detail = card;
    d_pic = NULL;
}

void tc_ui_flags_refresh(void)
{
    lv_label_set_text(sema_note, tr(TC_T_FL_SEMA_NOTE));
    lv_label_set_text(flag_note, tr(TC_T_FL_FLAGS_NOTE));
    lv_label_set_text(spec_head, tr(TC_T_FL_SPECIAL));
    lv_obj_set_pos(spec_head, TC_MARGIN, 444);
    static const tc_text_id_t nm[3] = { TC_T_FL_NUMERALS, TC_T_FL_ANNUL, TC_T_FL_REST };
    for (int k = 0; k < 3; k++) lv_label_set_text(lv_obj_get_child(spec_tile[k], 1), tr(nm[k]));
    button_set_text(d_close, tr(TC_T_FL_CLOSE));
}
