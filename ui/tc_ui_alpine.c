/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Section 4: the alpine distress signal. A large flash gives the rhythm.
 */
#include "tc_alpine.h"
#include "tc_slide.h"
#include "tc_ui_priv.h"

#define CIRCLE_D   240
#define CIRCLE_CY  190

static lv_obj_t *btn_mode[2], *circle, *num, *l1, *l2, *btn_start, *rule, *kinds, *notcall;
static tc_alpine_t timer;
static int mode;                                /* 0 distress, 1 answer */

static uint32_t clk(void *ctx) { (void)ctx; return tc_ui_now(); }

static void mode_take(int m)
{
    mode = m;
    tc_alpine_stop(&timer);
    tc_ui_refresh();
}

/* the rule below changes with it */
static void mode_click(lv_event_t *e)
{
    int m = (int)(intptr_t)lv_event_get_user_data(e);
    if (tc_slide_busy()) return;
    if (m != mode) tc_slide(TC_SLIDE_NEXT, rule, mode_take, m);
    else mode_take(m);
}

static void start_click(lv_event_t *e)
{
    (void)e;
    if (timer.running) tc_alpine_stop(&timer);
    else tc_alpine_start(&timer, mode == 1 ? TC_ALPINE_ANSWER : TC_ALPINE_DISTRESS);
    tc_ui_refresh();
}

void tc_ui_alpine_build(lv_obj_t *pane[])
{
    lv_obj_t *p = pane[0];
    tc_alpine_init(&timer, clk, NULL);
    mode = 0;
    for (int i = 0; i < 2; i++) {
        btn_mode[i] = mk_button(p, TC_MARGIN + i * 216, 6, 204, 46, false);
        lv_obj_add_event_cb(btn_mode[i], mode_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }
    UI.obj[TC_UI_OBJ_ALP_DISTRESS] = btn_mode[0];
    UI.obj[TC_UI_OBJ_ALP_ANSWER] = btn_mode[1];
    circle = mk_box(p, TC_SCREEN_W / 2 - CIRCLE_D / 2, CIRCLE_CY - CIRCLE_D / 2, CIRCLE_D, CIRCLE_D);
    lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(circle, 3, 0);
    lv_obj_set_style_shadow_color(circle, TC_COL(TC_C_GOLD), 0);
    lv_obj_set_style_shadow_width(circle, 60, 0);
    num = mk_label(circle, &tc_font_big_96, TC_C_TEXT_DISABLED);
    l1 = mk_label(p, &tc_font_inter_600_28, TC_C_TEXT);
    l2 = mk_label(p, &tc_font_inter_500_20, TC_C_TEXT_SECOND);
    for (lv_obj_t *l = l1; l; l = (l == l1 ? l2 : NULL)) {
        lv_obj_set_width(l, CONTENT_W);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    }
    btn_start = mk_button(p, TC_MARGIN, 396, CONTENT_W, 56, true);
    lv_obj_add_event_cb(btn_start, start_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_ALP_START] = btn_start;
    rule = mk_para(p, TC_MARGIN, 466, CONTENT_W, &tc_font_inter_500_17, TC_C_TEXT);
    kinds = mk_para(p, TC_MARGIN, 544, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    notcall = mk_para(p, TC_MARGIN, 590, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_DISABLED);
}

void tc_ui_alpine_refresh(void)
{
    button_set_text(btn_mode[0], tr(TC_T_ALP_DISTRESS));
    button_set_text(btn_mode[1], tr(TC_T_ALP_ANSWER));
    button_set_active(btn_mode[0], mode == 0);
    button_set_active(btn_mode[1], mode == 1);

    tc_alpine_view_t v = tc_alpine_poll(&timer);
    unsigned total = tc_alpine_signals(mode == 1 ? TC_ALPINE_ANSWER : TC_ALPINE_DISTRESS);
    bool flash = v.running && v.flash;
    lv_obj_set_style_bg_color(circle, TC_COL(flash ? TC_C_GOLD_LIGHT : TC_C_SURFACE), 0);
    lv_obj_set_style_border_color(circle, TC_COL(flash ? TC_C_GOLD_LIGHT : (v.running ? TC_C_GOLD : TC_C_TILE_BORDER)), 0);
    lv_obj_set_style_shadow_opa(circle, flash ? LV_OPA_80 : LV_OPA_TRANSP, 0);
    char s[8] = "";
    if (v.running && !v.pause) snprintf(s, sizeof s, "%u", v.signal_no);
    lv_label_set_text(num, s);
    lv_obj_set_style_text_color(num, TC_COL(flash ? TC_C_BACKGROUND : TC_C_TEXT_SECOND), 0);
    lv_obj_center(num);

    char a[64] = "", b[64] = "";
    if (!v.running) {
        snprintf(a, sizeof a, "%s", tr(TC_T_ALP_READY));
        snprintf(b, sizeof b, tr(TC_T_ALP_SIGNAL_OF), 0, (int)total);
        b[0] = 0;
    } else if (v.pause) {
        snprintf(a, sizeof a, tr(TC_T_ALP_PAUSE), (int)((v.ms_to_next + 999) / 1000));
    } else {
        snprintf(a, sizeof a, tr(TC_T_ALP_SIGNAL_OF), (int)v.signal_no, (int)total);
        snprintf(b, sizeof b, tr(TC_T_ALP_NEXT_IN), (int)((v.ms_to_next + 999) / 1000));
    }
    lv_label_set_text(l1, a);
    lv_label_set_text(l2, b);
    lv_obj_set_pos(l1, TC_MARGIN, 338 - lh(&tc_font_inter_600_28) / 2);
    lv_obj_set_pos(l2, TC_MARGIN, 366);
    button_set_text(btn_start, v.running ? tr(TC_T_ALP_STOP) : tr(TC_T_ALP_START));
    lv_label_set_text(rule, tr(mode == 1 ? TC_T_ALP_RULE_ANSWER : TC_T_ALP_RULE_DISTRESS));
    lv_label_set_text(kinds, tr(TC_T_ALP_KINDS));
    lv_label_set_text(notcall, tr(TC_T_ALP_NOT_CALL));
}

void tc_ui_alpine_tick(void)
{
    if (!timer.running) return;
    static bool last_flash;
    static unsigned last_sig, last_sec = (unsigned)-1;
    static bool last_pause;
    tc_alpine_view_t v = tc_alpine_poll(&timer);
    unsigned sec = (v.ms_to_next + 999) / 1000;
    if (v.flash != last_flash || v.signal_no != last_sig || sec != last_sec || v.pause != last_pause) {
        last_flash = v.flash; last_sig = v.signal_no; last_sec = sec; last_pause = v.pause;
        tc_ui_refresh();
    }
}

void tc_ui_alpine_leave(void) { tc_alpine_stop(&timer); }
bool tc_ui_alpine_playing(void) { return timer.running; }
