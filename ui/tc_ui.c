/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_slide.h"
#include "tc_ui_priv.h"

#ifndef TC_NO_DOCK_MOCK
#include "tc_dock_mock.h"
#endif

tc_ui_t UI;
static bool s_alive;
static bool s_building;     /* a builder's own refresh waits for the outer one */

static lv_timer_t *s_timer;
static uint32_t s_quiet;    /* since when nothing was touched and nothing moved */

/* the sections that are not built yet are built one by one while the page
 * stands, so that the first visit slides at once */
#define AHEAD_MS    700

static void build_section(int s);

void tc_ui_shutdown(void) { s_alive = false; }

static void leave_sections(void)
{
    tc_ui_hex_leave();
    tc_ui_tap_leave();
    tc_ui_alpine_leave();
    tc_ui_morse_leave();
}

/* what was typed is overwritten where it stands */
static void wipe_field(lv_obj_t *ta)
{
    if (!ta) return;
    char *t = (char *)lv_textarea_get_text(ta);
    if (t[0]) memset(t, ' ', strlen(t));
    lv_textarea_set_text(ta, "");
}

void tc_ui_destroy(void)
{
    if (!UI.app) return;
    s_alive = false;
    leave_sections();
    wipe_field(tc_ui_hex_ta());
    wipe_field(tc_ui_tap_ta());
    wipe_field(tc_ui_spell_ta());
    tc_ui_hex_wipe();
    tc_ui_tap_wipe();
    tc_ui_morse_wipe();
    tc_ui_spell_wipe();
    tc_slide_done();
    if (s_timer) lv_timer_delete(s_timer);
    s_timer = NULL;
    memset(&UI, 0, sizeof(UI));
}

bool tc_ui_signalling(void)
{
    if (!s_alive) return false;
    switch (UI.app->page) {
    case TC_SEC_HEX: return tc_ui_hex_playing();
    case TC_SEC_TAP: return tc_ui_tap_playing();
    case TC_SEC_ALPINE: return tc_ui_alpine_playing();
    case TC_SEC_MORSE: return tc_ui_morse_playing();
    default: return false;
    }
}

static void to_start(int arg)
{
    (void)arg;
    leave_sections();
    tc_app_back(UI.app);
    tc_ui_refresh();
}

/* an open card or list first, then the section */
bool tc_ui_back(void)
{
    if (!s_alive) return false;
    if (tc_slide_busy()) return true;
    if (tc_ui_ground_card_close() || tc_ui_flags_card_close() || tc_ui_phrases_list_close()) return true;
    if (UI.app->page == TC_PAGE_START) return false;
    tc_slide(TC_SLIDE_POP, NULL, to_start, 0);
    return true;
}

uint32_t tc_ui_now(void)
{
    return UI.cfg.now ? UI.cfg.now(UI.cfg.now_ctx) : lv_tick_get();
}

/* ---- helpers --------------------------------------------------------------- */

lv_obj_t *mk_label(lv_obj_t *parent, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, TC_COL(color), 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
    return l;
}

int lh(const lv_font_t *f) { return (int)lv_font_get_line_height(f); }

void at_left(lv_obj_t *l, int x, int cy)
{
    lv_obj_update_layout(l);
    lv_obj_set_pos(l, x, cy - lv_obj_get_height(l) / 2);
}

void at_right(lv_obj_t *l, int right_x, int cy)
{
    lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
    lv_obj_update_layout(l);
    lv_obj_set_pos(l, right_x - lv_obj_get_width(l), cy - lv_obj_get_height(l) / 2);
}

void at_center(lv_obj_t *l, int cx, int cy)
{
    lv_obj_update_layout(l);
    lv_obj_set_pos(l, cx - lv_obj_get_width(l) / 2, cy - lv_obj_get_height(l) / 2);
}

void label_wrap(lv_obj_t *l, int w)
{
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(l, w);
}

lv_obj_t *mk_para(lv_obj_t *parent, int x, int y, int w, const lv_font_t *f, uint32_t color)
{
    lv_obj_t *l = mk_label(parent, f, color);
    label_wrap(l, w);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_style_text_line_space(l, 3, 0);
    return l;
}

void show(lv_obj_t *o, bool on)
{
    if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

lv_obj_t *mk_icon(lv_obj_t *parent, const lv_image_dsc_t *src, uint32_t color)
{
    lv_obj_t *im = lv_image_create(parent);
    lv_image_set_src(im, src);
    lv_obj_set_style_image_recolor(im, TC_COL(color), 0);
    lv_obj_set_style_image_recolor_opa(im, LV_OPA_COVER, 0);
    lv_obj_remove_flag(im, LV_OBJ_FLAG_CLICKABLE);
    return im;
}

lv_obj_t *mk_line(lv_obj_t *parent, int y)
{
    lv_obj_t *l = lv_obj_create(parent);
    lv_obj_remove_style_all(l);
    lv_obj_set_size(l, CONTENT_W, 1);
    lv_obj_set_pos(l, TC_MARGIN, y);
    lv_obj_set_style_bg_color(l, TC_COL(TC_C_LINE), 0);
    lv_obj_set_style_bg_opa(l, LV_OPA_COVER, 0);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return l;
}

lv_obj_t *mk_box(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *b = lv_obj_create(parent);
    lv_obj_remove_style_all(b);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return b;
}

lv_obj_t *mk_card(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *c = mk_box(parent, x, y, w, h);
    lv_obj_set_style_radius(c, 16, 0);
    lv_obj_set_style_bg_color(c, TC_COL(TC_C_SURFACE), 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(c, TC_COL(TC_C_TILE_BORDER), 0);
    lv_obj_set_style_border_width(c, 1, 0);
    return c;
}

lv_obj_t *mk_button(lv_obj_t *parent, int x, int y, int w, int h, bool primary)
{
    lv_obj_t *b = mk_box(parent, x, y, w, h);
    lv_obj_set_style_radius(b, h / 2, 0);
    lv_obj_set_style_bg_color(b, TC_COL(primary ? TC_C_GOLD_FILL : TC_C_SURFACE), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(b, TC_COL(primary ? TC_C_GOLD : TC_C_TILE_BORDER), 0);
    lv_obj_set_style_border_width(b, primary ? 2 : 1, 0);
    if (primary) {
        lv_obj_set_style_shadow_color(b, TC_COL(TC_C_GOLD), 0);
        lv_obj_set_style_shadow_opa(b, LV_OPA_20, 0);
        lv_obj_set_style_shadow_width(b, 18, 0);
    }
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *t = mk_label(b, primary ? &tc_font_inter_600_20 : &tc_font_inter_500_17,
                           primary ? TC_C_GOLD_LIGHT : TC_C_TEXT);
    lv_label_set_long_mode(t, LV_LABEL_LONG_CLIP);
    lv_obj_center(t);
    return b;
}

void button_set_text(lv_obj_t *btn, const char *text)
{
    lv_obj_t *t = lv_obj_get_child(btn, 0);
    lv_label_set_text(t, text);
    lv_obj_center(t);
}

static void button_paint(lv_obj_t *btn, int v)
{
    lv_obj_set_style_border_color(btn, TC_COL(tc_mix(TC_C_TILE_BORDER, TC_C_GOLD, v)), 0);
    lv_obj_set_style_bg_color(btn, TC_COL(tc_mix(TC_C_SURFACE, TC_C_GOLD_FILL, v)), 0);
    lv_obj_set_style_text_color(lv_obj_get_child(btn, 0), TC_COL(tc_mix(TC_C_TEXT, TC_C_GOLD_TOP, v)), 0);
}

/* the choice changes its colours, it does not jump */
void button_set_active(lv_obj_t *btn, bool active) { tc_tint(btn, active, button_paint); }

/* a wrong answer: amber frame and text; off: as an answer that is not chosen */
void button_set_wrong(lv_obj_t *btn, bool wrong)
{
    if (!wrong) {
        button_paint(btn, 0);
        return;
    }
    lv_obj_set_style_border_color(btn, TC_COL(TC_C_WARNING), 0);
    lv_obj_set_style_text_color(lv_obj_get_child(btn, 0), TC_COL(TC_C_WARNING), 0);
}

lv_obj_t *mk_textfield(lv_obj_t *parent, int x, int y, int w, int h, lv_obj_t **ta_out)
{
    lv_obj_t *card = mk_card(parent, x, y, w, h);
    lv_obj_t *ta = lv_textarea_create(card);
    lv_obj_remove_style_all(ta);
    lv_obj_set_size(ta, w - 32, h - 20);
    lv_obj_set_pos(ta, 16, 10);
    lv_textarea_set_one_line(ta, true);
    lv_obj_set_style_text_font(ta, &tc_font_inter_500_21, 0);
    lv_obj_set_style_text_color(ta, TC_COL(TC_C_TEXT), 0);
    lv_obj_set_style_text_color(ta, TC_COL(TC_C_TEXT_DISABLED), LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_set_style_bg_opa(ta, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_top(ta, (h - 20 - lh(&tc_font_inter_500_21)) / 2, 0);
    lv_obj_set_style_border_width(ta, 0, 0);
    lv_obj_set_style_bg_color(ta, TC_COL(TC_C_GOLD_TOP), LV_PART_CURSOR);
    lv_obj_set_style_bg_opa(ta, LV_OPA_COVER, LV_PART_CURSOR);
    lv_obj_set_style_border_width(ta, 0, LV_PART_CURSOR);
    *ta_out = ta;
    return card;
}

/* ---- frame ------------------------------------------------------------------ */

static const lv_image_dsc_t *const k_sec_icon[TC_SEC_COUNT] = {
    &tc_img_sec_hex, &tc_img_sec_tap, &tc_img_sec_ground, &tc_img_sec_alpine,
    &tc_img_sec_spell, &tc_img_sec_flags, &tc_img_sec_phrases, &tc_img_sec_morse,
};

/* tab labels per section */
static const tc_text_id_t k_tab_text[TC_SEC_COUNT][TC_TABS_MAX] = {
    [TC_SEC_HEX]    = { TC_T_HEX_SEND, TC_T_HEX_RECEIVE, TC_T_HEX_HOW },
    [TC_SEC_TAP]    = { TC_T_TAP_SEND, TC_T_TAP_RECEIVE, TC_T_TAP_TRAIN },
    [TC_SEC_GROUND] = { TC_T_GND_ICAO, TC_T_GND_MORE, TC_T_GND_BODY },
    [TC_SEC_ALPINE] = { TC_T_SEC_ALPINE, 0, 0 },
    [TC_SEC_SPELL]  = { TC_T_SP_SPELL, TC_T_SP_ALPHABET, TC_T_SP_WORDS },
    [TC_SEC_FLAGS]  = { TC_T_FL_SEMA, TC_T_FL_FLAGS, 0 },
    [TC_SEC_PHRASES] = { TC_T_SEC_PHRASES, 0, 0 },
    [TC_SEC_MORSE]  = { TC_T_MO_TABLE, TC_T_MO_KEY, TC_T_MO_NAME },
};

static void back_click(lv_event_t *e)
{
    (void)e;
    if (tc_slide_busy() || tc_ui_back()) return;
    bool closed = tc_app_back(UI.app);
    tc_ui_refresh();
    if (closed && UI.cfg.on_close) UI.cfg.on_close(UI.cfg.ctx);
}

static void to_section(int s)
{
    tc_app_open(UI.app, s);
    tc_ui_refresh();
}

static void row_click(lv_event_t *e)
{
    if (tc_slide_busy()) return;
    int s = (int)(intptr_t)lv_event_get_user_data(e);
    if (!UI.built[s]) build_section(s);         /* while the start page stands */
    tc_slide(TC_SLIDE_PUSH, NULL, to_section, s);
}

/* ---- the sections of a page: one strip ---------------------------------------- */

static lv_obj_t *strip_part(int t) { return UI.pane[UI.app->page][t]; }

/* section t with its content, alone; nothing plays while the page moves */
static lv_obj_t *strip_take(int t)
{
    if (UI.app->tab[UI.app->page] != t || tc_ui_signalling()) {
        leave_sections();
        tc_app_set_tab(UI.app, (unsigned)t);
        tc_ui_refresh();
    }
    return strip_part(t);
}

static void strip_settle(int t) { (void)strip_take(t); }

/* the names and the line under them for a place between two sections */
static void strip_moved(int v)
{
    int n = UI.n_tabs;
    if (n < 2) return;
    int i = LV_CLAMP(0, v, (n - 1) * 1024 - 1) / 1024, f = v - i * 1024;
    /* its front edge runs ahead, its back edge follows */
    int lead = LV_MIN(1024, f * 135 / 100), lag = LV_MAX(0, (f - 266) * 100 / 74);
    int l0 = UI.tab_cx[i] - UI.tab_w[i] / 2, l1 = UI.tab_cx[i + 1] - UI.tab_w[i + 1] / 2;
    int r0 = l0 + UI.tab_w[i], r1 = l1 + UI.tab_w[i + 1];
    int l = l0 + (l1 - l0) * lag / 1024, r = r0 + (r1 - r0) * lead / 1024;
    lv_obj_set_x(UI.tab_ul, l);
    lv_obj_set_width(UI.tab_ul, LV_MAX(r - l, 2));
    for (int k = 0; k < n; k++) {
        int on = 1024 - LV_MIN(1024, LV_ABS(v - k * 1024));
        lv_obj_set_style_text_opa(UI.tab_on[k], (lv_opa_t)(on * 255 / 1024), 0);
        lv_obj_set_style_text_opa(UI.tab[k], (lv_opa_t)(255 - on * 255 / 1024), 0);
    }
}

static void tab_click(lv_event_t *e)
{
    tc_strip_go((int)(intptr_t)lv_event_get_user_data(e));
}

static void build_header(void)
{
    lv_obj_t *a = UI.area;
    UI.chev = mk_icon(a, &tc_img_chevron_down, TC_C_GOLD);
    lv_obj_set_pos(UI.chev, TC_MARGIN - 2, Y_HDR_CY - 12);
    lv_obj_t *hit = mk_box(a, 0, 0, 120, Y_DIV1);
    lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(hit, back_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_CHEVRON] = hit;

    UI.title = mk_label(a, &tc_font_inter_600_28, TC_C_TEXT);
    UI.dot = mk_box(a, 0, 0, 7, 7);
    lv_obj_set_style_radius(UI.dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(UI.dot, TC_COL(TC_C_STATUS_DOT), 0);
    lv_obj_set_style_bg_opa(UI.dot, LV_OPA_COVER, 0);
    UI.st1 = mk_label(a, &tc_font_inter_600_14, TC_C_TEXT);
    UI.st2 = mk_label(a, &tc_font_inter_400_13, TC_C_STATUS_DOT);
    UI.div1 = mk_line(a, Y_DIV1);
}

static void build_tabs(void)
{
    lv_obj_t *a = UI.area;
    for (int i = 0; i < TC_TABS_MAX; i++) {
        UI.tab[i] = mk_label(a, &tc_font_inter_500_20, TC_C_TEXT_SECOND);
        UI.tab_on[i] = mk_label(a, &tc_font_inter_600_20, TC_C_TEXT);
        UI.tab_hit[i] = mk_box(a, 0, Y_TAB_CY - 24, 100, 48);
        lv_obj_add_flag(UI.tab_hit[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(UI.tab_hit[i], tab_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        UI.obj[TC_UI_OBJ_TAB0 + i] = UI.tab_hit[i];
    }
    UI.tab_ul = mk_box(a, 0, Y_TAB_UL, 10, 2);
    lv_obj_set_style_bg_color(UI.tab_ul, TC_COL(TC_C_GOLD), 0);
    lv_obj_set_style_bg_opa(UI.tab_ul, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(UI.tab_ul, 1, 0);
}

static void build_start(void)
{
    lv_obj_t *a = UI.area;
    UI.start = mk_box(a, 0, 0, TC_SCREEN_W, TC_AREA_H);
    UI.intro = mk_label(UI.start, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    const int top = 112, rh = 74;
    for (int s = 0; s < TC_SEC_COUNT; s++) {
        lv_obj_t *r = mk_box(UI.start, 0, top + s * rh, TC_SCREEN_W, rh);
        lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(r, row_click, LV_EVENT_CLICKED, (void *)(intptr_t)s);
        UI.row[s] = r;
        UI.obj[TC_UI_OBJ_ROW0 + s] = r;
        if (s) {
            lv_obj_t *ln = mk_line(r, 0);
            (void)ln;
        }
        lv_obj_t *ic = mk_icon(r, k_sec_icon[s], TC_C_GOLD_TOP);
        lv_obj_set_pos(ic, TC_MARGIN, rh / 2 - 16);
        mk_label(r, &tc_font_inter_600_21, TC_C_TEXT);
        mk_label(r, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
        lv_obj_t *ch = mk_icon(r, &tc_img_chevron_right, TC_C_TEXT_DISABLED);
        lv_obj_set_pos(ch, TC_SCREEN_W - TC_MARGIN - 20, rh / 2 - 12);
        lv_obj_set_style_image_recolor(ch, TC_COL(TC_C_TEXT_DISABLED), 0);
    }
}

void tc_ui_create(lv_obj_t *screen, tc_app_t *app, const tc_ui_cfg_t *cfg)
{
    memset(&UI, 0, sizeof(UI));
    s_alive = false;
    UI.app = app;
    UI.cfg = *cfg;
    UI.screen = screen;
    /* nothing of an earlier screen is kept: the sections are built later */
    tc_ui_hex_wipe();
    tc_ui_tap_wipe();
    tc_ui_morse_wipe();
    tc_ui_spell_wipe();

    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, TC_COL(TC_C_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    /* right-to-left text (Arabic, Persian, Hebrew): the direction of a text is the one of its first
     * strong letter, for every label below. Without this every label is left to right and the words,
     * the final ! ? . and the gap "..." of a right-to-left phrase stand on the wrong side. */
    lv_obj_set_style_base_dir(screen, LV_BASE_DIR_AUTO, 0);

    UI.area = mk_box(screen, 0, 0, TC_SCREEN_W, TC_AREA_H);
    lv_obj_set_style_bg_color(UI.area, TC_COL(TC_C_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(UI.area, LV_OPA_COVER, 0);
    tc_slide_init(UI.area, cfg->every_frame, cfg->ctx);
    build_header();
    build_tabs();
    build_start();

    for (int s = 0; s < TC_SEC_COUNT; s++) {
        UI.page[s] = mk_box(UI.area, 0, 0, TC_SCREEN_W, TC_AREA_H);
        lv_obj_add_flag(UI.page[s], LV_OBJ_FLAG_HIDDEN);
        unsigned nt = tc_section_tab_count((tc_section_t)s);
        for (unsigned t = 0; t < nt; t++) {
            UI.pane[s][t] = nt > 1 ? mk_box(UI.page[s], 0, Y_CONTENT, TC_SCREEN_W, PANE_H)
                                   : mk_box(UI.page[s], 0, Y_CONTENT_1, TC_SCREEN_W, PANE1_H);
            /* a ground of its own: it is taken as a picture when it slides */
            lv_obj_set_style_bg_color(UI.pane[s][t], TC_COL(TC_C_BACKGROUND), 0);
            lv_obj_set_style_bg_opa(UI.pane[s][t], LV_OPA_COVER, 0);
        }
    }
#ifndef TC_NO_DOCK_MOCK
    if (cfg->dock_mock) {                       /* MOCK of the host Dock, see tc_dock_mock.h */
        tc_dock_mock_create(screen);
    }
#endif
    if (s_timer) lv_timer_delete(s_timer);
    s_timer = lv_timer_create((lv_timer_cb_t)tc_ui_tick, 20, NULL);
    s_alive = true;
    s_quiet = tc_ui_now();
    tc_ui_refresh();
}

/* ---- the sections, each built when it first shows ----------------------------- */

/* all eight at once took over a second on the ESP32-P4 at every opening: one
 * after the other while the page stands, or right before it is shown */
static void build_section(int s)
{
    lv_obj_t *ta = NULL;
    s_building = true;
    UI.built[s] = true;
    switch (s) {
    case TC_SEC_HEX: tc_ui_hex_build(UI.pane[s]); ta = tc_ui_hex_ta(); break;
    case TC_SEC_TAP: tc_ui_tap_build(UI.pane[s]); ta = tc_ui_tap_ta(); break;
    case TC_SEC_GROUND: tc_ui_ground_build(UI.pane[s]); break;
    case TC_SEC_ALPINE: tc_ui_alpine_build(UI.pane[s]); break;
    case TC_SEC_SPELL: tc_ui_spell_build(UI.pane[s]); ta = tc_ui_spell_ta(); break;
    case TC_SEC_FLAGS: tc_ui_flags_build(UI.pane[s]); break;
    case TC_SEC_PHRASES: tc_ui_phrases_build(UI.pane[s]); break;
    case TC_SEC_MORSE: tc_ui_morse_build(UI.pane[s]); break;
    default: break;
    }
    s_building = false;
    if (ta && UI.cfg.text_field) UI.cfg.text_field(UI.cfg.ctx, ta);
}

/* ---- refresh ------------------------------------------------------------------ */

static void refresh_header(void)
{
    bool start = UI.app->page == TC_PAGE_START;
    lv_label_set_text(UI.title, start ? tr(TC_T_TITLE) : tr(tc_section_title((tc_section_t)UI.app->page)));
    lv_label_set_text(UI.st1, tr(TC_T_STATUS_1));
    lv_label_set_text(UI.st2, tr(TC_T_STATUS_2));
    lv_obj_update_layout(UI.st1);
    at_right(UI.st1, TC_SCREEN_W - TC_MARGIN, Y_HDR_CY - 11);
    at_right(UI.st2, TC_SCREEN_W - TC_MARGIN, Y_HDR_CY + 11);
    lv_obj_set_pos(UI.dot, lv_obj_get_x(UI.st1) - 14, Y_HDR_CY - 11 - 3);
    /* the title takes the smaller size when it would run into the status text */
    lv_obj_set_style_text_font(UI.title, &tc_font_inter_600_28, 0);
    lv_obj_update_layout(UI.title);
    int room = lv_obj_get_x(UI.st2) - 62 - 10;
    if (lv_obj_get_width(UI.title) > room) {
        lv_obj_set_style_text_font(UI.title, &tc_font_inter_600_21, 0);
        lv_obj_update_layout(UI.title);
    }
    at_left(UI.title, 62, Y_HDR_CY);
}

static void refresh_tabs(void)
{
    int page = UI.app->page;
    unsigned n = page >= 0 ? tc_section_tab_count((tc_section_t)page) : 0;
    bool bar = n > 1;
    for (int i = 0; i < TC_TABS_MAX; i++) {
        bool on = bar && (unsigned)i < n;
        show(UI.tab[i], on);
        show(UI.tab_on[i], on);
        show(UI.tab_hit[i], on);
        if (!on) continue;
        lv_label_set_text(UI.tab[i], tr(k_tab_text[page][i]));
        lv_label_set_text(UI.tab_on[i], tr(k_tab_text[page][i]));
        lv_obj_set_style_text_font(UI.tab[i], n == 3 ? &tc_font_inter_500_17 : &tc_font_inter_500_20, 0);
        lv_obj_set_style_text_font(UI.tab_on[i], n == 3 ? &tc_font_inter_600_17 : &tc_font_inter_600_20, 0);
        int slot = CONTENT_W / (int)n;
        UI.tab_cx[i] = TC_MARGIN + slot * i + slot / 2;
        at_center(UI.tab[i], UI.tab_cx[i], Y_TAB_CY);
        at_center(UI.tab_on[i], UI.tab_cx[i], Y_TAB_CY);
        UI.tab_w[i] = lv_obj_get_width(UI.tab_on[i]) + 28;
        lv_obj_set_pos(UI.tab_hit[i], UI.tab_cx[i] - slot / 2, Y_TAB_CY - 24);
        lv_obj_set_size(UI.tab_hit[i], slot, 48);
    }
    show(UI.tab_ul, bar);
    UI.n_tabs = bar ? (int)n : 0;
    if (UI.strip_page == page + 1) return;          /* the strip knows where it is */
    UI.strip_page = page + 1;
    const tc_strip_t st = { .n = UI.n_tabs, .now = bar ? UI.app->tab[page] : 0, .part = strip_part, .take = strip_take,
                            .settle = strip_settle, .moved = strip_moved };
    tc_strip_set(bar ? &st : NULL);
}

void tc_ui_refresh(void)
{
    if (!s_alive || s_building) return;
    int page = UI.app->page;
    bool start = page == TC_PAGE_START;
    if (!start && page >= 0 && page < TC_SEC_COUNT && !UI.built[page]) build_section(page);
    show(UI.start, start);
    for (int s = 0; s < TC_SEC_COUNT; s++) show(UI.page[s], s == page);

    refresh_header();
    refresh_tabs();

    if (start) {
        lv_label_set_text(UI.intro, tr(TC_T_START_INTRO));
        at_left(UI.intro, TC_MARGIN, Y_TAB_CY + 2);
        for (int s = 0; s < TC_SEC_COUNT; s++) {
            lv_obj_t *r = UI.row[s];
            /* children: [line], icon, title, line, chevron (the first row has no divider) */
            int base = s ? 1 : 0;
            lv_obj_t *t = lv_obj_get_child(r, base + 1), *l = lv_obj_get_child(r, base + 2);
            lv_label_set_text(t, tr(tc_section_title((tc_section_t)s)));
            lv_label_set_text(l, tr(tc_section_line((tc_section_t)s)));
            lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
            lv_obj_set_width(l, 330);
            lv_obj_set_width(t, 330);
            lv_obj_set_pos(t, 82, 12);
            lv_obj_set_pos(l, 82, 12 + lh(&tc_font_inter_600_21) + 4);
        }
        return;
    }
    for (unsigned t = 0; t < tc_section_tab_count((tc_section_t)page); t++)
        show(UI.pane[page][t], UI.app->tab[page] == t);
    switch (page) {
    case TC_SEC_HEX: tc_ui_hex_refresh(); break;
    case TC_SEC_TAP: tc_ui_tap_refresh(); break;
    case TC_SEC_GROUND: tc_ui_ground_refresh(); break;
    case TC_SEC_ALPINE: tc_ui_alpine_refresh(); break;
    case TC_SEC_SPELL: tc_ui_spell_refresh(); break;
    case TC_SEC_FLAGS: tc_ui_flags_refresh(); break;
    case TC_SEC_PHRASES: tc_ui_phrases_refresh(); break;
    case TC_SEC_MORSE: tc_ui_morse_refresh(); break;
    }
}

void tc_ui_tick(void)
{
    if (!s_alive) return;
    /* a finger that moves the page; not one in a text field or on the Morse key */
    const lv_obj_t *but[] = { tc_ui_hex_ta(), tc_ui_tap_ta(), tc_ui_spell_ta(), UI.obj[TC_UI_OBJ_MO_KEY] };
    if (UI.app->page != TC_PAGE_START) tc_strip_finger(but, 4);
    lv_indev_t *in = lv_indev_get_next(NULL);
    if (tc_slide_busy() || (in && lv_indev_get_state(in) == LV_INDEV_STATE_PRESSED)) {
        s_quiet = tc_ui_now();
        if (tc_slide_busy()) return;                /* nothing plays while the page moves */
    } else if (UI.app->page == TC_PAGE_START && tc_ui_now() - s_quiet >= AHEAD_MS) {
        for (int s = 0; s < TC_SEC_COUNT; s++)
            if (!UI.built[s]) {
                build_section(s);
                break;
            }
        s_quiet = tc_ui_now() - AHEAD_MS / 2;       /* a breath, then the next one */
    }
    switch (UI.app->page) {
    case TC_SEC_HEX: tc_ui_hex_tick(); break;
    case TC_SEC_TAP: tc_ui_tap_tick(); break;
    case TC_SEC_ALPINE: tc_ui_alpine_tick(); break;
    case TC_SEC_MORSE: tc_ui_morse_tick(); break;
    default: break;
    }
}

lv_obj_t *tc_ui_obj(tc_ui_obj_t which)
{
    return (unsigned)which < TC_UI_OBJ_COUNT ? UI.obj[which] : NULL;
}

bool tc_ui_moving(void) { return tc_slide_busy(); }
