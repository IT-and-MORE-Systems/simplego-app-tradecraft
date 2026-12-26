/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Section 1: the hex board. Three tabs: send, receive, how it works.
 */
#include <math.h>

#include "tc_hex.h"
#include "tc_ui_priv.h"
#include "tc_utf8.h"

#define RING_R      118
#define RING_D      44
#define RING_CY_TX  222                 /* ring centre inside the send pane */
#define RING_CY_RX  186

typedef struct {
    lv_obj_t *c[16];
    lv_obj_t *l[16];
} ring_t;

static ring_t tx_ring, rx_ring;
static lv_obj_t *tx_ta, *tx_card, *tx_center, *tx_info, *tx_hint;
static lv_obj_t *tx_pace_lbl, *tx_pace_val, *tx_minus, *tx_plus, *tx_repeat, *tx_start;
static lv_obj_t *rx_hint, *rx_center, *rx_chars, *rx_card, *rx_text, *rx_status;
static lv_obj_t *rx_del, *rx_clear, *how_p[4];
static tc_hexplay_t play;
static uint8_t rx[TC_HEX_MAX_NIBBLES];
static size_t rx_n;
static bool too_long;
static int shown_lit = -2;              /* -1 none, 0..15 one, 16 all */

static uint32_t clk(void *ctx) { (void)ctx; return tc_ui_now(); }

/* ---- the ring --------------------------------------------------------------- */

static void ring_style(ring_t *r, int i, int state)     /* 0 normal, 1 lit */
{
    lv_obj_t *c = r->c[i], *l = r->l[i];
    bool on = state == 1;
    lv_obj_set_style_bg_color(c, TC_COL(on ? TC_C_GOLD : TC_C_SURFACE), 0);
    lv_obj_set_style_border_color(c, TC_COL(on ? TC_C_GOLD_LIGHT : TC_C_TILE_BORDER), 0);
    lv_obj_set_style_shadow_opa(c, on ? LV_OPA_60 : LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(l, TC_COL(on ? TC_C_BACKGROUND : TC_C_TEXT), 0);
}

static void ring_build(lv_obj_t *parent, ring_t *r, int cy, bool clickable, lv_event_cb_t cb, int obj_base)
{
    for (int i = 0; i < 16; i++) {
        double a = -TC_PI / 2 + i * (TC_PI / 8);
        int x = TC_SCREEN_W / 2 + (int)lround(RING_R * cos(a)) - RING_D / 2;
        int y = cy + (int)lround(RING_R * sin(a)) - RING_D / 2;
        lv_obj_t *c = mk_box(parent, x, y, RING_D, RING_D);
        lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(c, 2, 0);
        lv_obj_set_style_shadow_color(c, TC_COL(TC_C_GOLD), 0);
        lv_obj_set_style_shadow_width(c, 22, 0);
        lv_obj_t *l = mk_label(c, &tc_font_inter_600_28, TC_C_TEXT);
        char ch[2] = { tc_hex_char((unsigned)i), 0 };
        lv_label_set_text(l, ch);
        lv_obj_center(l);
        r->c[i] = c;
        r->l[i] = l;
        ring_style(r, i, 0);
        if (clickable) {
            lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_ext_click_area(c, 4);
            lv_obj_add_event_cb(c, cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
            UI.obj[obj_base + i] = c;
        }
    }
}

static void ring_light(ring_t *r, int lit)               /* -1 none, 16 all */
{
    for (int i = 0; i < 16; i++) ring_style(r, i, (lit == 16 || lit == i) ? 1 : 0);
}

/* ---- display text of a received message: undisplayable characters are named --- */

static void display_text(const char *utf8, char *out, size_t cap)
{
    size_t len = strlen(utf8), pos = 0, o = 0;
    out[0] = 0;
    while (pos < len && o + 24 < cap) {
        uint32_t cp;
        size_t at = pos;
        if (tc_utf8_next(utf8, len, &pos, &cp) != TC_U8_OK) break;
        if (cp == 0xFFFD) {                                 /* invalid byte */
            o += (size_t)snprintf(out + o, cap - o, "#F2A23A ?#");
        } else if (cp >= 0x20 && cp < 0x7F) {
            if (cp == '#') out[o++] = ' ';                  /* '#' is the recolour mark */
            else out[o++] = (char)cp;
        } else if ((cp >= 0xA0 && cp <= 0x17F) || cp == 0x20AC) {
            memcpy(out + o, utf8 + at, pos - at);
            o += pos - at;
        } else {                                            /* valid, but not in the font: name it */
            o += (size_t)snprintf(out + o, cap - o, "#9C9CA3 U+%04X#", (unsigned)cp);
        }
        out[o] = 0;
    }
}

/* ---- send ----------------------------------------------------------------------- */

static void tx_update_buttons(void);

static void stop_play(void)
{
    tc_hexplay_stop(&play);
    shown_lit = -2;
}

static void ta_insert(lv_event_t *e)
{
    const char *txt = lv_event_get_param(e);
    if (!txt || !txt[0] || strcmp(txt, "\b") == 0) return;
    if (strcmp(txt, "\n") == 0) { lv_textarea_set_insert_replace(tx_ta, ""); return; }
    if (strlen(lv_textarea_get_text(tx_ta)) + strlen(txt) > TC_HEX_MAX_BYTES) {
        lv_textarea_set_insert_replace(tx_ta, "");
        too_long = true;
        tc_ui_refresh();
    }
}

static void ta_changed(lv_event_t *e)
{
    (void)e;
    too_long = false;
    stop_play();
    tc_ui_refresh();
}

static void start_click(lv_event_t *e)
{
    (void)e;
    if (play.running) { stop_play(); tc_ui_refresh(); return; }
    tc_hex_status_t st = tc_hexplay_start(&play, lv_textarea_get_text(tx_ta),
                                          tc_app_hex_period_ms(UI.app), UI.app->hex_repeat);
    too_long = (st == TC_HEX_TOO_LONG);
    tc_ui_refresh();
}

static void pace_click(lv_event_t *e)
{
    int d = (int)(intptr_t)lv_event_get_user_data(e);
    tc_app_set_hex_pace(UI.app, UI.app->hex_pace + d);
    if (play.running) {                           /* the new pace applies to the next start */
        stop_play();
    }
    tc_ui_refresh();
}

static void repeat_click(lv_event_t *e)
{
    (void)e;
    UI.app->hex_repeat = !UI.app->hex_repeat;
    stop_play();
    tc_ui_refresh();
}

static void build_send(lv_obj_t *p)
{
    tx_card = mk_textfield(p, TC_MARGIN, 4, CONTENT_W, 62, &tx_ta);
    lv_textarea_set_max_length(tx_ta, 256);
    lv_obj_add_event_cb(tx_ta, ta_insert, LV_EVENT_INSERT, NULL);
    lv_obj_add_event_cb(tx_ta, ta_changed, LV_EVENT_VALUE_CHANGED, NULL);
    UI.obj[TC_UI_OBJ_HEX_TEXT] = tx_ta;

    ring_build(p, &tx_ring, RING_CY_TX, false, NULL, 0);
    tx_center = mk_label(p, &tc_font_big_96, TC_C_GOLD_TOP);
    tx_info = mk_label(p, &tc_font_inter_500_17, TC_C_TEXT_SECOND);
    tx_hint = mk_label(p, &tc_font_inter_400_15, TC_C_WARNING);

    tx_pace_lbl = mk_label(p, &tc_font_inter_500_17, TC_C_TEXT_SECOND);
    tx_minus = mk_button(p, 112, 414, 54, 46, false);
    button_set_text(tx_minus, "-");
    lv_obj_add_event_cb(tx_minus, pace_click, LV_EVENT_CLICKED, (void *)(intptr_t)-1);
    tx_plus = mk_button(p, TC_SCREEN_W - TC_MARGIN - 54, 414, 54, 46, false);
    button_set_text(tx_plus, "+");
    lv_obj_add_event_cb(tx_plus, pace_click, LV_EVENT_CLICKED, (void *)(intptr_t)1);
    tx_pace_val = mk_label(p, &tc_font_inter_600_17, TC_C_TEXT);
    tx_repeat = mk_button(p, TC_MARGIN, 486, 140, 58, false);
    lv_obj_add_event_cb(tx_repeat, repeat_click, LV_EVENT_CLICKED, NULL);
    tx_start = mk_button(p, TC_MARGIN + 152, 486, CONTENT_W - 152, 58, true);
    lv_obj_add_event_cb(tx_start, start_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_HEX_START] = tx_start;
    UI.obj[TC_UI_OBJ_HEX_PACE_PLUS] = tx_plus;
    UI.obj[TC_UI_OBJ_HEX_PACE_MINUS] = tx_minus;
    UI.obj[TC_UI_OBJ_HEX_REPEAT] = tx_repeat;
}

static void tx_update_buttons(void)
{
    bool run = play.running;
    button_set_text(tx_start, run ? tr(TC_T_HEX_STOP) : tr(TC_T_HEX_START));
    button_set_text(tx_repeat, tr(TC_T_HEX_REPEAT));
    button_set_active(tx_repeat, UI.app->hex_repeat);
    char v[48];
    unsigned x10 = tc_app_hex_pace_x10(UI.app);
    snprintf(v, sizeof v, tr(TC_T_HEX_PACE_VALUE), (int)(x10 / 10), (int)(x10 % 10));
    lv_label_set_text(tx_pace_val, v);
    lv_label_set_text(tx_pace_lbl, tr(TC_T_HEX_PACE));
    at_left(tx_pace_lbl, TC_MARGIN, 437);
    at_center(tx_pace_val, (112 + 54 + TC_SCREEN_W - TC_MARGIN - 54) / 2, 437);
}

static void refresh_send(void)
{
    tx_update_buttons();
    lv_textarea_set_placeholder_text(tx_ta, tr(TC_T_HEX_PLACEHOLDER));
    lv_obj_set_style_border_color(tx_card, TC_COL(lv_obj_has_state(tx_ta, LV_STATE_FOCUSED) ? TC_C_GOLD : TC_C_TILE_BORDER), 0);

    bool run = play.running;
    int lit = -1;
    const char *info = "";
    char buf[96];
    char center[2] = { 0, 0 };
    if (run || shown_lit != -2) {
        tc_hexview_t v = tc_hexplay_poll(&play);
        if (v.kind == TC_HEXV_NIBBLE) {
            if (v.lit) { lit = v.nibble; center[0] = tc_hex_char((unsigned)v.nibble); }
            snprintf(buf, sizeof buf, tr(TC_T_HEX_BYTE_OF), v.byte_index + 1, (int)(play.n / 2));
            info = buf;
        } else if (v.kind == TC_HEXV_START) {
            if (v.lit) lit = 16;
            info = tr(TC_T_HEX_MARKER_START);
        } else if (v.kind == TC_HEXV_END) {
            if (v.lit) lit = 16;
            info = tr(TC_T_HEX_MARKER_END);
        } else if (v.kind == TC_HEXV_LOOP_PAUSE) {
            info = "";
        }
    } else {
        info = tr(TC_T_HEX_IDLE_HINT);
    }
    ring_light(&tx_ring, lit);
    shown_lit = lit;
    lv_label_set_text(tx_center, center);
    at_center(tx_center, TC_SCREEN_W / 2, RING_CY_TX);
    lv_label_set_text(tx_info, info);
    at_center(tx_info, TC_SCREEN_W / 2, 382);
    lv_label_set_text(tx_hint, tr(TC_T_HEX_TOO_LONG));
    at_center(tx_hint, TC_SCREEN_W / 2, 560);
    show(tx_hint, too_long);
}

/* ---- receive --------------------------------------------------------------------- */

static void rx_click(lv_event_t *e)
{
    int v = (int)(intptr_t)lv_event_get_user_data(e);
    if (rx_n < TC_HEX_MAX_NIBBLES) rx[rx_n++] = (uint8_t)v;
    tc_ui_refresh();
}

static void rx_del_click(lv_event_t *e) { (void)e; if (rx_n) rx_n--; tc_ui_refresh(); }
static void rx_clear_click(lv_event_t *e) { (void)e; rx_n = 0; tc_ui_refresh(); }

static void build_receive(lv_obj_t *p)
{
    rx_hint = mk_label(p, &tc_font_inter_500_17, TC_C_TEXT_SECOND);
    ring_build(p, &rx_ring, RING_CY_RX, true, rx_click, TC_UI_OBJ_HEX_RX_RING0);
    rx_center = mk_label(p, &tc_font_inter_600_28, TC_C_TEXT_SECOND);
    rx_chars = mk_para(p, TC_MARGIN, 330, CONTENT_W, &tc_font_inter_600_20, TC_C_GOLD_TOP);
    rx_card = mk_card(p, TC_MARGIN, 372, CONTENT_W, 84);
    rx_text = mk_label(rx_card, &tc_font_inter_600_28, TC_C_TEXT);
    lv_label_set_recolor(rx_text, true);
    label_wrap(rx_text, CONTENT_W - 32);
    lv_obj_set_pos(rx_text, 16, 12);
    rx_status = mk_para(p, TC_MARGIN, 466, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    rx_del = mk_button(p, TC_MARGIN, 508, 204, 50, false);
    lv_obj_add_event_cb(rx_del, rx_del_click, LV_EVENT_CLICKED, NULL);
    rx_clear = mk_button(p, TC_MARGIN + 216, 508, 204, 50, false);
    lv_obj_add_event_cb(rx_clear, rx_clear_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_HEX_RX_DELETE] = rx_del;
    UI.obj[TC_UI_OBJ_HEX_RX_CLEAR] = rx_clear;
}

static void refresh_receive(void)
{
    lv_label_set_text(rx_hint, tr(TC_T_HEX_TAP_CHARS));
    at_center(rx_hint, TC_SCREEN_W / 2, 14);
    char c[16];
    snprintf(c, sizeof c, "%u", (unsigned)rx_n);
    lv_label_set_text(rx_center, c);
    at_center(rx_center, TC_SCREEN_W / 2, RING_CY_RX);
    ring_light(&rx_ring, -1);

    char chars[3 * TC_HEX_MAX_NIBBLES + 8];
    size_t o = 0;
    for (size_t i = 0; i < rx_n; i++) {
        chars[o++] = tc_hex_char(rx[i]);
        if ((i & 1u) && i + 1 < rx_n) chars[o++] = ' ';
    }
    chars[o] = 0;
    lv_label_set_text(rx_chars, chars);
    label_wrap(rx_chars, CONTENT_W);
    lv_obj_set_height(rx_chars, 28);

    char text[TC_HEX_TEXT_CAP], disp[TC_HEX_TEXT_CAP * 3 + 64];
    tc_hex_decode_t d = tc_hex_decode(rx, rx_n, text, sizeof text);
    display_text(text, disp, sizeof disp);
    if (rx_n == 0) {
        lv_label_set_text(rx_text, tr(TC_T_HEX_EMPTY_RX));
        lv_obj_set_style_text_color(rx_text, TC_COL(TC_C_TEXT_DISABLED), 0);
    } else {
        lv_label_set_text(rx_text, disp);
        lv_obj_set_style_text_color(rx_text, TC_COL(TC_C_TEXT), 0);
    }
    char st[160] = "";
    uint32_t col = TC_C_TEXT_SECOND;
    if (rx_n) {
        if (d.bad_bytes) {
            snprintf(st, sizeof st, tr(TC_T_HEX_INVALID), (int)d.bad_bytes);
            col = TC_C_WARNING;
        } else if (d.odd) {
            snprintf(st, sizeof st, "%s", tr(TC_T_HEX_ODD));
            col = TC_C_WARNING;
        } else {
            snprintf(st, sizeof st, "%s", tr(TC_T_HEX_VALID));
        }
        if (d.bad_bytes && d.odd) {
            size_t l = strlen(st);
            snprintf(st + l, sizeof st - l, " %s", tr(TC_T_HEX_ODD));
        }
    }
    lv_label_set_text(rx_status, st);
    lv_obj_set_style_text_color(rx_status, TC_COL(col), 0);
    button_set_text(rx_del, tr(TC_T_HEX_DELETE));
    button_set_text(rx_clear, tr(TC_T_HEX_CLEAR));
}

/* ---- how it works ---------------------------------------------------------------- */

static void build_how(lv_obj_t *p)
{
    static const tc_text_id_t ids[4] = { TC_T_HEX_HOW_1, TC_T_HEX_HOW_2, TC_T_HEX_HOW_3, TC_T_HEX_HOW_4 };
    (void)ids;
    for (int i = 0; i < 4; i++) how_p[i] = mk_para(p, TC_MARGIN, 0, CONTENT_W, &tc_font_inter_400_17, TC_C_TEXT);
}

static void refresh_how(void)
{
    static const tc_text_id_t ids[4] = { TC_T_HEX_HOW_1, TC_T_HEX_HOW_2, TC_T_HEX_HOW_3, TC_T_HEX_HOW_4 };
    int y = 8;
    for (int i = 0; i < 4; i++) {
        lv_label_set_text(how_p[i], tr(ids[i]));
        lv_obj_set_pos(how_p[i], TC_MARGIN, y);
        lv_obj_update_layout(how_p[i]);
        y += lv_obj_get_height(how_p[i]) + 18;
    }
}

/* ---- interface ------------------------------------------------------------------- */

void tc_ui_hex_build(lv_obj_t *pane[])
{
    memset(&tx_ring, 0, sizeof tx_ring);
    rx_n = 0;
    too_long = false;
    shown_lit = -2;
    tc_hexplay_init(&play, clk, NULL);
    build_send(pane[0]);
    build_receive(pane[1]);
    build_how(pane[2]);
}

void tc_ui_hex_refresh(void)
{
    switch (UI.app->tab[TC_SEC_HEX]) {
    case 0: refresh_send(); break;
    case 1: refresh_receive(); break;
    default: refresh_how(); break;
    }
}

void tc_ui_hex_tick(void)
{
    if (UI.app->tab[TC_SEC_HEX] != 0) return;
    if (!play.running) {
        if (shown_lit != -2) { shown_lit = -2; tc_ui_refresh(); }    /* finished: back to idle */
        return;
    }
    /* redraw only when the picture changes */
    tc_hexview_t v = tc_hexplay_poll(&play);
    int lit = -1;
    if (v.kind == TC_HEXV_NIBBLE && v.lit) lit = v.nibble;
    else if ((v.kind == TC_HEXV_START || v.kind == TC_HEXV_END) && v.lit) lit = 16;
    static int last_idx = -1, last_kind = -1;
    if (lit != shown_lit || (int)v.index != last_idx || (int)v.kind != last_kind || !play.running) {
        last_idx = v.index;
        last_kind = v.kind;
        tc_ui_refresh();
    }
}

void tc_ui_hex_leave(void)
{
    if (play.running) stop_play();
}

bool tc_ui_hex_playing(void) { return play.running; }

void tc_ui_hex_wipe(void)
{
    memset(rx, 0, sizeof rx);
    rx_n = 0;
    memset(&play, 0, sizeof play);      /* the player holds the text's bytes */
    tx_ta = NULL;                       /* the field goes with the page */
}

lv_obj_t *tc_ui_hex_ta(void) { return tx_ta; }
