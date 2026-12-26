/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Section 8: Morse. Tabs: the ITU table (tap a character to see it flash),
 * key a character, name a pattern. Where the host offers SOS Light (installed
 * and active), the table has "Open SOS Light" below it; otherwise nothing.
 */
#include "tc_morse.h"
#include "tc_slide.h"
#include "tc_ui_priv.h"

#define TILE_W  140
#define TILE_H  42
#define TILE_H_SOS  38              /* room for "Open SOS Light" below */

static lv_obj_t *tile[TC_MORSE_PRACTICE_COUNT], *tile_pat[TC_MORSE_PRACTICE_COUNT];
static lv_obj_t *t_note, *t_rules, *t_sos;
static lv_obj_t *k_q, *k_big, *k_pat, *k_dot, *k_key, *k_res, *k_hint, *k_show, *k_next, *k_unit;
static lv_obj_t *n_pat, *n_q, *n_choice[4], *n_res, *n_next;

static tc_seq_t *seq;                 /* while the App's page lives */
static tc_seqplay_t player;
static int flash_tile = -1;           /* table: the tile that flashes   */
static bool flash_dot;                /* key tab: the "show me" dot     */
static bool playing;
static tc_key_t key;
static uint32_t key_unit = TC_KEY_UNIT_DEFAULT_MS;
static tc_rng_t rng;
static uint32_t k_target;             /* the character to key           */
static int k_state;                   /* 0 asking, 1 right, 2 wrong, 3 unknown */
static char k_keyed[TC_KEY_MAX + 2];
static tc_morse_q_t quiz;
static int n_state;                   /* 0 asking, 1 right, 2 wrong */
static int n_picked;

static uint32_t clk(void *ctx) { (void)ctx; return tc_ui_now(); }

static void ch_str(uint32_t cp, char *out) { out[0] = (char)cp; out[1] = 0; }

/* ---- play a character as flashes ----------------------------------------------------------- */

static void play_char(uint32_t cp)
{
    char s[2];
    ch_str(cp, s);
    if (tc_morse_build(seq, s, false) != TC_MORSE_OK) return;
    tc_seqplay_start(&player, seq, TC_UNIT_MS, false);
    playing = true;
}

/* ---- table ----------------------------------------------------------------------------------- */

static void tile_click(lv_event_t *e)
{
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    flash_tile = i;
    play_char(tc_morse_practice_char((unsigned)i));
    tc_ui_refresh();
}

static void sos_click(lv_event_t *e)
{
    (void)e;
    if (UI.cfg.sos_open) UI.cfg.sos_open(UI.cfg.ctx);
}

/* the tiles, smaller while the button below them shows */
static void layout_tiles(bool sos)
{
    int h = sos ? TILE_H_SOS : TILE_H, up = (TILE_H - h) / 2;
    for (int i = 0; i < (int)TC_MORSE_PRACTICE_COUNT; i++) {
        lv_obj_set_pos(tile[i], TC_MARGIN + i % 3 * (TILE_W + 5), 38 + i / 3 * (h + 1));
        lv_obj_set_height(tile[i], h);
        lv_obj_set_y(lv_obj_get_child(tile[i], 0), (TILE_H - lh(&tc_font_inter_600_20)) / 2 - 1 - up);
        lv_obj_set_y(tile_pat[i], -up);
    }
}

static void build_table(lv_obj_t *p)
{
    t_note = mk_label(p, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    t_rules = mk_label(p, &tc_font_inter_400_13, TC_C_TEXT_DISABLED);
    for (unsigned i = 0; i < TC_MORSE_PRACTICE_COUNT; i++) {
        int col = (int)(i % 3), row = (int)(i / 3);
        lv_obj_t *t = mk_box(p, TC_MARGIN + col * (TILE_W + 5), 38 + row * (TILE_H + 1), TILE_W, TILE_H);
        lv_obj_set_style_radius(t, 10, 0);
        lv_obj_set_style_bg_color(t, TC_COL(TC_C_SURFACE), 0);
        lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(t, TC_COL(TC_C_TILE_BORDER), 0);
        lv_obj_set_style_border_width(t, 1, 0);
        lv_obj_add_flag(t, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(t, tile_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_t *l = mk_label(t, &tc_font_inter_600_20, TC_C_TEXT);
        char s[2];
        ch_str(tc_morse_practice_char(i), s);
        lv_label_set_text(l, s);
        lv_obj_set_pos(l, 10, (TILE_H - lh(&tc_font_inter_600_20)) / 2 - 1);
        lv_obj_t *pb = mk_box(t, 38, 0, TILE_W - 46, TILE_H);
        pattern_set(pb, tc_morse_lookup(tc_morse_practice_char(i)), 5, 4, TC_C_GOLD_TOP, false);
        tile[i] = t;
        tile_pat[i] = pb;
        UI.obj[TC_UI_OBJ_MO_TILE0 + (int)i] = t;
    }
    t_sos = mk_button(p, TC_MARGIN, 514, CONTENT_W, 50, false);
    lv_obj_add_event_cb(t_sos, sos_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_MO_SOS] = t_sos;
    show(t_sos, false);
}

static void tile_style(int i, bool on)
{
    lv_obj_set_style_bg_color(tile[i], TC_COL(on ? TC_C_GOLD : TC_C_SURFACE), 0);
    lv_obj_set_style_border_color(tile[i], TC_COL(on ? TC_C_GOLD_LIGHT : TC_C_TILE_BORDER), 0);
    lv_obj_set_style_text_color(lv_obj_get_child(tile[i], 0), TC_COL(on ? TC_C_BACKGROUND : TC_C_TEXT), 0);
    pattern_set(tile_pat[i], tc_morse_lookup(tc_morse_practice_char((unsigned)i)), 5, 4,
                on ? TC_C_BACKGROUND : TC_C_GOLD_TOP, false);
}

static void refresh_table(void)
{
    lv_label_set_text(t_note, tr(TC_T_MO_TABLE_NOTE));
    at_left(t_note, TC_MARGIN, 8);
    lv_label_set_text(t_rules, tr(TC_T_MO_RULES));
    at_left(t_rules, TC_MARGIN, 26);
    bool sos = UI.cfg.sos_offered && UI.cfg.sos_offered(UI.cfg.ctx);
    layout_tiles(sos);
    show(t_sos, sos);
    if (sos) button_set_text(t_sos, tr(TC_T_MO_OPEN_SOS));
    bool on = false;
    if (playing) {
        tc_seqview_t v = tc_seqplay_poll(&player);
        if (v.running) on = v.on; else { playing = false; flash_tile = -1; }
    }
    for (int i = 0; i < TC_MORSE_PRACTICE_COUNT; i++) tile_style(i, on && i == flash_tile);
}

/* ---- key it ------------------------------------------------------------------------------------- */

static void k_new(void)
{
    quiz.target = 0;
    tc_morse_quiz(&rng, &quiz);
    k_target = quiz.target;
    k_state = 0;
    k_keyed[0] = 0;
    tc_key_clear(&key);
}

static void key_event(lv_event_t *e)
{
    lv_event_code_t c = lv_event_get_code(e);
    if (k_state != 0 && k_state != 3) return;
    if (c == LV_EVENT_PRESSED) { k_state = 0; tc_key_press(&key); }
    if (c == LV_EVENT_RELEASED || c == LV_EVENT_PRESS_LOST) tc_key_release(&key);
    tc_ui_refresh();
}

static void show_click(lv_event_t *e)
{
    (void)e;
    play_char(k_target);
    flash_dot = true;
    tc_ui_refresh();
}

static void k_other(int arg) { (void)arg; k_new(); tc_ui_refresh(); }

static void knext_click(lv_event_t *e)
{
    (void)e;
    if (!tc_slide_busy()) tc_slide(TC_SLIDE_NEXT, UI.pane[TC_SEC_MORSE][1], k_other, 0);
}

static void build_key(lv_obj_t *p)
{
    k_q = mk_label(p, &tc_font_inter_500_17, TC_C_TEXT_SECOND);
    k_big = mk_label(p, &tc_font_big_96, TC_C_GOLD_TOP);
    k_dot = mk_box(p, TC_SCREEN_W - TC_MARGIN - 40, 14, 40, 40);
    lv_obj_set_style_radius(k_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(k_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(k_dot, 2, 0);
    k_pat = mk_box(p, TC_MARGIN, 190, CONTENT_W, 30);
    k_key = mk_box(p, TC_SCREEN_W / 2 - 78, 236, 156, 156);
    lv_obj_set_style_radius(k_key, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(k_key, TC_COL(TC_C_GOLD_FILL), 0);
    lv_obj_set_style_bg_opa(k_key, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(k_key, TC_COL(TC_C_GOLD), 0);
    lv_obj_set_style_border_width(k_key, 3, 0);
    lv_obj_set_style_shadow_color(k_key, TC_COL(TC_C_GOLD), 0);
    lv_obj_set_style_shadow_opa(k_key, LV_OPA_30, 0);
    lv_obj_set_style_shadow_width(k_key, 26, 0);
    lv_obj_add_flag(k_key, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(k_key, key_event, LV_EVENT_ALL, NULL);
    lv_obj_t *kl = mk_label(k_key, &tc_font_inter_600_28, TC_C_GOLD_LIGHT);
    lv_label_set_text(kl, "TAP");
    lv_obj_center(kl);
    UI.obj[TC_UI_OBJ_MO_KEY] = k_key;
    k_res = mk_para(p, TC_MARGIN, 408, CONTENT_W, &tc_font_inter_600_20, TC_C_TEXT);
    k_hint = mk_label(p, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    k_unit = mk_label(p, &tc_font_inter_400_13, TC_C_TEXT_DISABLED);
    k_show = mk_button(p, TC_MARGIN, 506, 204, 52, false);
    lv_obj_add_event_cb(k_show, show_click, LV_EVENT_CLICKED, NULL);
    k_next = mk_button(p, TC_MARGIN + 216, 506, 204, 52, false);
    lv_obj_add_event_cb(k_next, knext_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_MO_SHOW] = k_show;
    UI.obj[TC_UI_OBJ_MO_NEXT] = k_next;
}

static void refresh_key(void)
{
    if (!k_target) k_new();
    lv_label_set_text(k_q, tr(TC_T_MO_KEY_Q));
    at_left(k_q, TC_MARGIN, 14);
    char s[2];
    ch_str(k_target, s);
    lv_label_set_text(k_big, s);
    at_center(k_big, TC_SCREEN_W / 2, 118);
    bool on = false;
    if (playing && flash_dot) {
        tc_seqview_t v = tc_seqplay_poll(&player);
        if (v.running) on = v.on; else { playing = false; flash_dot = false; }
    }
    lv_obj_set_style_bg_color(k_dot, TC_COL(on ? TC_C_GOLD_TOP : TC_C_SURFACE), 0);
    lv_obj_set_style_border_color(k_dot, TC_COL(on ? TC_C_GOLD_LIGHT : TC_C_TILE_BORDER), 0);

    tc_keyview_t v = tc_key_poll(&key);
    pattern_set(k_pat, v.pattern, 12, 8, TC_C_TEXT, true);
    bool pressed = key.down;
    lv_obj_set_style_bg_color(k_key, TC_COL(pressed ? TC_C_GOLD : TC_C_GOLD_FILL), 0);
    lv_obj_set_style_text_color(lv_obj_get_child(k_key, 0), TC_COL(pressed ? TC_C_BACKGROUND : TC_C_GOLD_LIGHT), 0);

    char r[160] = "";
    uint32_t col = TC_C_TEXT;
    if (k_state == 1) { snprintf(r, sizeof r, "%s", tr(TC_T_MO_RIGHT)); col = TC_C_GOLD_TOP; }
    if (k_state == 2) { snprintf(r, sizeof r, tr(TC_T_MO_WRONG), k_keyed); col = TC_C_WARNING; }
    if (k_state == 3) { snprintf(r, sizeof r, "%s", tr(TC_T_MO_UNKNOWN)); col = TC_C_WARNING; }
    lv_label_set_text(k_res, r);
    lv_obj_set_style_text_color(k_res, TC_COL(col), 0);
    lv_label_set_text(k_hint, tr(TC_T_MO_KEY_HINT));
    at_left(k_hint, TC_MARGIN, 480);
    char u[48];
    snprintf(u, sizeof u, tr(TC_T_MO_UNIT), (int)key_unit);
    lv_label_set_text(k_unit, u);
    at_right(k_unit, TC_SCREEN_W - TC_MARGIN, 480);
    button_set_text(k_show, tr(TC_T_MO_SHOW));
    button_set_text(k_next, tr(TC_T_MO_NEXT));
}

static void tick_key(void)
{
    bool changed = false;
    if (playing && flash_dot) {
        static bool last = false;
        tc_seqview_t v = tc_seqplay_poll(&player);
        if (!v.running || v.on != last) { last = v.on; changed = true; }
    }
    if (k_state == 0 && !key.down && key.n > 0) {
        tc_keyview_t v = tc_key_poll(&key);
        if (v.complete) {
            snprintf(k_keyed, sizeof k_keyed, "%s", v.pattern);
            if (v.cp == 0) k_state = 3;
            else k_state = (v.cp == k_target) ? 1 : 2;
            if (k_state == 3) tc_key_clear(&key);
            changed = true;
        }
    }
    if (changed) tc_ui_refresh();
}

/* ---- name it -------------------------------------------------------------------------------------- */

static void n_new(void)
{
    tc_morse_quiz(&rng, &quiz);
    n_state = 0;
    n_picked = -1;
}

static void choice_click(lv_event_t *e)
{
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (n_state != 0) return;
    n_picked = i;
    n_state = (i == quiz.correct) ? 1 : 2;
    tc_ui_refresh();
}

static void n_other(int arg) { (void)arg; n_new(); tc_ui_refresh(); }

static void nnext_click(lv_event_t *e)
{
    (void)e;
    if (!tc_slide_busy()) tc_slide(TC_SLIDE_NEXT, UI.pane[TC_SEC_MORSE][2], n_other, 0);
}

static void build_name(lv_obj_t *p)
{
    n_q = mk_label(p, &tc_font_inter_500_17, TC_C_TEXT_SECOND);
    n_pat = mk_box(p, TC_MARGIN, 60, CONTENT_W, 70);
    for (int i = 0; i < 4; i++) {
        n_choice[i] = mk_button(p, TC_MARGIN + (i % 2) * 216, 190 + (i / 2) * 96, 204, 82, false);
        lv_obj_set_style_radius(n_choice[i], 22, 0);
        lv_obj_t *l = lv_obj_get_child(n_choice[i], 0);
        lv_obj_set_style_text_font(l, &tc_font_inter_600_28, 0);
        lv_obj_add_event_cb(n_choice[i], choice_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        UI.obj[TC_UI_OBJ_MO_CHOICE0 + i] = n_choice[i];
    }
    n_res = mk_para(p, TC_MARGIN, 396, CONTENT_W, &tc_font_inter_600_20, TC_C_TEXT);
    n_next = mk_button(p, TC_MARGIN, 470, CONTENT_W, 52, false);
    lv_obj_add_event_cb(n_next, nnext_click, LV_EVENT_CLICKED, NULL);
}

static void refresh_name(void)
{
    if (!quiz.target) n_new();
    lv_label_set_text(n_q, tr(TC_T_MO_NAME_Q));
    at_center(n_q, TC_SCREEN_W / 2, 22);
    pattern_set(n_pat, tc_morse_lookup(quiz.target), 22, 14, TC_C_GOLD_TOP, true);
    for (int i = 0; i < 4; i++) {
        char s[2];
        ch_str(quiz.choice[i], s);
        button_set_text(n_choice[i], s);
        bool is_ok = (i == quiz.correct), picked = (i == n_picked);
        button_set_active(n_choice[i], n_state != 0 && is_ok);
        if (n_state == 2 && picked) button_set_wrong(n_choice[i], true);
        else if (n_state == 0) button_set_wrong(n_choice[i], false);
    }
    char r[96] = "";
    uint32_t col = TC_C_TEXT;
    if (n_state == 1) { snprintf(r, sizeof r, "%s", tr(TC_T_MO_RIGHT)); col = TC_C_GOLD_TOP; }
    if (n_state == 2) { char s[2]; ch_str(quiz.target, s); snprintf(r, sizeof r, tr(TC_T_MO_NAME_WRONG), s); col = TC_C_WARNING; }
    lv_label_set_text(n_res, r);
    lv_obj_set_style_text_color(n_res, TC_COL(col), 0);
    button_set_text(n_next, tr(TC_T_MO_NEXT));
}

/* ---- interface -------------------------------------------------------------------------------------- */

void tc_ui_morse_build(lv_obj_t *pane[])
{
    if (!seq) seq = lv_malloc_zeroed(sizeof *seq);
    tc_seqplay_init(&player, clk, NULL);
    tc_key_init(&key, clk, NULL, key_unit);
    tc_rng_seed(&rng, 1969u);
    k_target = 0;
    memset(&quiz, 0, sizeof quiz);
    playing = false;
    flash_tile = -1;
    build_table(pane[0]);
    build_key(pane[1]);
    build_name(pane[2]);
}

void tc_ui_morse_refresh(void)
{
    switch (UI.app->tab[TC_SEC_MORSE]) {
    case 0: refresh_table(); break;
    case 1: refresh_key(); break;
    default: refresh_name(); break;
    }
}

void tc_ui_morse_tick(void)
{
    unsigned tab = UI.app->tab[TC_SEC_MORSE];
    if (tab == 0 && playing) {
        static bool last = false;
        tc_seqview_t v = tc_seqplay_poll(&player);
        if (!v.running || v.on != last) { last = v.on; tc_ui_refresh(); }
    } else if (tab == 1) {
        tick_key();
    }
}

uint32_t tc_ui_morse_target(void) { return k_target; }
int tc_ui_morse_quiz_correct(void) { return quiz.correct; }

bool tc_ui_morse_playing(void) { return playing; }

void tc_ui_morse_wipe(void)
{
    lv_free(seq);
    seq = NULL;
    memset(&player, 0, sizeof player);
}

void tc_ui_morse_leave(void)
{
    tc_seqplay_stop(&player);
    playing = false;
    flash_tile = -1;
    flash_dot = false;
}
