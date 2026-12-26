/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Section 2: the tap code. Three tabs: send (text to taps, played as flashes),
 * receive (enter row and column, read the text), trainer (a letter is played,
 * the user taps its cell).
 */
#include "tc_morse.h"
#include "tc_tap.h"
#include "tc_slide.h"
#include "tc_ui_priv.h"
#include "tc_utf8.h"

#define CELL   46
#define GX     58                       /* left edge of the cells in the pane */
#define GY_SEND 104
#define GY_REST 40

typedef struct {
    lv_obj_t *cell[5][5];
    lv_obj_t *cell_lbl[5][5];
    lv_obj_t *col_hdr[5], *row_hdr[5];
} grid_t;

static grid_t g_send, g_rx, g_tr;
static lv_obj_t *tx_ta, *tx_card, *tx_dot, *tx_where, *tx_pairs_card, *tx_pairs, *tx_note1, *tx_note2;
static lv_obj_t *tx_hint, *tx_play;
static lv_obj_t *rx_hint, *rx_row[5], *rx_col[5], *rx_cur, *rx_card, *rx_text, *rx_note, *rx_space, *rx_del;
static lv_obj_t *tr_hint, *tr_dot, *tr_play, *tr_next, *tr_result;

static tc_tapcode_t code;
static tc_tap_status_t code_status = TC_TAP_EMPTY;
/* the large buffers live while the App's page does (tc_ui_tap_wipe) */
static tc_seq_t *seq;
static tc_seqplay_t player;
static unsigned *seg_letter;               /* TC_SEQ_MAX_SEGS */
static bool playing;
/* receive */
static uint8_t rx_r[TC_TAP_MAX_CHARS], rx_c[TC_TAP_MAX_CHARS];
static size_t rx_n;
static int rx_pending_row;               /* 0 = none */
/* trainer */
static tc_rng_t rng;
static int tr_row, tr_col;               /* the letter played, 1..5 */
static int tr_state;                     /* 0 idle, 1 asked, 2 right, 3 wrong */
static int tr_answer_row, tr_answer_col;
static bool tr_due;                     /* the new letter's taps wait for the page to stand */

static uint32_t clk(void *ctx) { (void)ctx; return tc_ui_now(); }

/* ---- the square ------------------------------------------------------------------ */

static void grid_build(lv_obj_t *p, grid_t *g, int gy, bool clickable, lv_event_cb_t cb, int obj_base)
{
    for (int i = 0; i < 5; i++) {
        char d[2] = { (char)('1' + i), 0 };
        g->col_hdr[i] = mk_label(p, &tc_font_inter_500_15, TC_C_TEXT_SECOND);
        lv_label_set_text(g->col_hdr[i], d);
        at_center(g->col_hdr[i], GX + i * CELL + CELL / 2, gy - 14);
        g->row_hdr[i] = mk_label(p, &tc_font_inter_500_15, TC_C_TEXT_SECOND);
        lv_label_set_text(g->row_hdr[i], d);
        at_center(g->row_hdr[i], GX - 16, gy + i * CELL + CELL / 2);
    }
    for (int r = 0; r < 5; r++)
        for (int c = 0; c < 5; c++) {
            lv_obj_t *o = mk_box(p, GX + c * CELL, gy + r * CELL, CELL - 4, CELL - 4);
            lv_obj_set_style_radius(o, 10, 0);
            lv_obj_set_style_bg_color(o, TC_COL(TC_C_SURFACE), 0);
            lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
            lv_obj_set_style_border_color(o, TC_COL(TC_C_TILE_BORDER), 0);
            lv_obj_set_style_border_width(o, 1, 0);
            lv_obj_t *l = mk_label(o, &tc_font_inter_600_20, TC_C_TEXT);
            char s[8];
            if (r == 0 && c == 2) snprintf(s, sizeof s, "C/K");
            else snprintf(s, sizeof s, "%c", tc_tap_letter((unsigned)r + 1, (unsigned)c + 1));
            lv_label_set_text(l, s);
            if (r == 0 && c == 2) lv_obj_set_style_text_font(l, &tc_font_inter_600_14, 0);
            lv_obj_center(l);
            g->cell[r][c] = o;
            g->cell_lbl[r][c] = l;
            if (clickable) {
                lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
                lv_obj_add_event_cb(o, cb, LV_EVENT_CLICKED, (void *)(intptr_t)(r * 5 + c));
                UI.obj[obj_base + r * 5 + c] = o;
            }
        }
}

/* mode 1 gold, 3 amber (a wrong answer) */
static void grid_mark_cell(grid_t *g, int row, int col, int mode)
{
    if (row < 1 || col < 1) return;
    lv_obj_t *o = g->cell[row - 1][col - 1], *l = g->cell_lbl[row - 1][col - 1];
    if (mode == 3) {
        lv_obj_set_style_bg_color(o, TC_COL(0x2A1A0A), 0);
        lv_obj_set_style_border_color(o, TC_COL(TC_C_WARNING), 0);
        lv_obj_set_style_text_color(l, TC_COL(TC_C_WARNING), 0);
    } else {
        lv_obj_set_style_bg_color(o, TC_COL(TC_C_GOLD), 0);
        lv_obj_set_style_border_color(o, TC_COL(TC_C_GOLD_LIGHT), 0);
        lv_obj_set_style_text_color(l, TC_COL(TC_C_BACKGROUND), 0);
    }
}

static void grid_clear(grid_t *g)
{
    for (int r = 0; r < 5; r++)
        for (int c = 0; c < 5; c++) {
            lv_obj_set_style_bg_color(g->cell[r][c], TC_COL(TC_C_SURFACE), 0);
            lv_obj_set_style_border_color(g->cell[r][c], TC_COL(TC_C_TILE_BORDER), 0);
            lv_obj_set_style_text_color(g->cell_lbl[r][c], TC_COL(TC_C_TEXT), 0);
        }
}

static void grid_mark(grid_t *g, int row, int col, int mode)
{
    grid_clear(g);
    grid_mark_cell(g, row, col, mode);
}

static lv_obj_t *mk_dot(lv_obj_t *p, int cx, int cy, int d)
{
    lv_obj_t *o = mk_box(p, cx - d / 2, cy - d / 2, d, d);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(o, TC_COL(TC_C_SURFACE), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(o, TC_COL(TC_C_TILE_BORDER), 0);
    lv_obj_set_style_border_width(o, 2, 0);
    lv_obj_set_style_shadow_color(o, TC_COL(TC_C_GOLD), 0);
    lv_obj_set_style_shadow_width(o, 30, 0);
    lv_obj_set_style_shadow_opa(o, LV_OPA_TRANSP, 0);
    return o;
}

static void dot_light(lv_obj_t *o, bool on)
{
    lv_obj_set_style_bg_color(o, TC_COL(on ? TC_C_GOLD_TOP : TC_C_SURFACE), 0);
    lv_obj_set_style_border_color(o, TC_COL(on ? TC_C_GOLD_LIGHT : TC_C_TILE_BORDER), 0);
    lv_obj_set_style_shadow_opa(o, on ? LV_OPA_70 : LV_OPA_TRANSP, 0);
}

/* ---- send --------------------------------------------------------------------------- */

static void rebuild_code(void)
{
    code_status = tc_tap_encode(&code, lv_textarea_get_text(tx_ta));
    tc_seqplay_stop(&player);
    playing = false;
    if (code_status == TC_TAP_OK && tc_tap_seq_build(seq, &code)) {
        /* which letter each segment belongs to */
        unsigned s = 0, letter = 0;
        bool first = true;
        for (unsigned i = 0; i < code.n; i++) {
            if (code.row[i] == 0) continue;                                   /* the word gap is the gap before the next letter */
            if (!first && s < TC_SEQ_MAX_SEGS) seg_letter[s++] = letter;       /* exactly one gap segment before the letter */
            first = false;
            unsigned n = (unsigned)(2 * code.row[i] - 1 + 1 + 2 * code.col[i] - 1);
            for (unsigned k = 0; k < n && s < TC_SEQ_MAX_SEGS; k++) seg_letter[s++] = i;
            letter = i;
        }
    }
}

static void tx_changed(lv_event_t *e) { (void)e; rebuild_code(); tc_ui_refresh(); }

static void play_click(lv_event_t *e)
{
    (void)e;
    if (playing) { tc_seqplay_stop(&player); playing = false; tc_ui_refresh(); return; }
    if (code_status != TC_TAP_OK) return;
    tc_seqplay_start(&player, seq, TC_UNIT_MS, false);
    playing = true;
    tc_ui_refresh();
}

static void build_send(lv_obj_t *p)
{
    tx_card = mk_textfield(p, TC_MARGIN, 4, CONTENT_W, 62, &tx_ta);
    lv_textarea_set_max_length(tx_ta, 256);
    lv_obj_add_event_cb(tx_ta, tx_changed, LV_EVENT_VALUE_CHANGED, NULL);
    UI.obj[TC_UI_OBJ_TAP_TEXT] = tx_ta;
    grid_build(p, &g_send, GY_SEND, false, NULL, 0);
    tx_dot = mk_dot(p, 392, GY_SEND + 56, 92);
    tx_where = mk_label(p, &tc_font_inter_500_15, TC_C_TEXT_SECOND);
    tx_pairs_card = mk_card(p, TC_MARGIN, 352, CONTENT_W, 74);
    tx_pairs = mk_para(tx_pairs_card, 14, 8, CONTENT_W - 28, &tc_font_inter_500_17, TC_C_GOLD_TOP);
    tx_note1 = mk_para(p, TC_MARGIN, 436, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    tx_hint = mk_para(p, TC_MARGIN, 436, CONTENT_W, &tc_font_inter_400_15, TC_C_WARNING);
    tx_note2 = mk_para(p, TC_MARGIN, 476, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    tx_play = mk_button(p, TC_MARGIN, 508, CONTENT_W, 58, true);
    lv_obj_add_event_cb(tx_play, play_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_TAP_PLAY] = tx_play;
}

static void refresh_send(void)
{
    lv_textarea_set_placeholder_text(tx_ta, tr(TC_T_TAP_PLACEHOLDER));
    lv_obj_set_style_border_color(tx_card, TC_COL(lv_obj_has_state(tx_ta, LV_STATE_FOCUSED) ? TC_C_GOLD : TC_C_TILE_BORDER), 0);
    int hi_r = 0, hi_c = 0;
    bool on = false;
    char where[48] = "";
    if (playing) {
        tc_seqview_t v = tc_seqplay_poll(&player);
        if (v.running) {
            on = v.on;
            unsigned li = v.seg < seq->n ? seg_letter[v.seg] : 0;
            if (li < code.n && code.row[li]) {
                hi_r = code.row[li];
                hi_c = code.col[li];
                snprintf(where, sizeof where, "%s %d, %s %d", tr(TC_T_TAP_ROW), hi_r, tr(TC_T_TAP_COL), hi_c);
            }
        } else playing = false;
    }
    grid_mark(&g_send, hi_r, hi_c, 1);
    dot_light(tx_dot, on);
    lv_label_set_text(tx_where, where);
    at_center(tx_where, 392, GY_SEND + 56 + 66);

    char pairs[400] = "";
    size_t o = 0;
    for (unsigned i = 0; i < code.n && code_status == TC_TAP_OK && o + 24 < sizeof pairs; i++) {
        if (code.row[i] == 0) { o += (size_t)snprintf(pairs + o, sizeof pairs - o, "  "); continue; }
        char l = tc_tap_letter(code.row[i], code.col[i]);
        if (code.is_k[i]) l = 'K';
        o += (size_t)snprintf(pairs + o, sizeof pairs - o, "%c %d%s%d   ", l, code.row[i], "\xC2\xB7", code.col[i]);
    }
    lv_label_set_text(tx_pairs, pairs);
    lv_label_set_text(tx_note1, tr(TC_T_TAP_CK));
    lv_label_set_text(tx_note2, tr(TC_T_TAP_RULE));
    lv_label_set_text(tx_hint, tr(TC_T_TAP_REFUSED));
    bool refused = (code_status == TC_TAP_BAD_CHAR);
    show(tx_hint, refused);
    show(tx_note1, !refused);
    button_set_text(tx_play, playing ? tr(TC_T_TAP_STOP) : tr(TC_T_TAP_PLAY));
    lv_obj_set_style_opa(tx_play, code_status == TC_TAP_OK || playing ? LV_OPA_COVER : LV_OPA_40, 0);
}

/* ---- receive ------------------------------------------------------------------------- */

static void rx_row_click(lv_event_t *e) { rx_pending_row = (int)(intptr_t)lv_event_get_user_data(e); tc_ui_refresh(); }

static void rx_col_click(lv_event_t *e)
{
    int c = (int)(intptr_t)lv_event_get_user_data(e);
    if (rx_pending_row && rx_n < TC_TAP_MAX_CHARS) {
        rx_r[rx_n] = (uint8_t)rx_pending_row;
        rx_c[rx_n] = (uint8_t)c;
        rx_n++;
    }
    rx_pending_row = 0;
    tc_ui_refresh();
}

static void rx_space_click(lv_event_t *e)
{
    (void)e;
    if (rx_n && rx_r[rx_n - 1] != 0 && rx_n < TC_TAP_MAX_CHARS) { rx_r[rx_n] = 0; rx_c[rx_n] = 0; rx_n++; }
    tc_ui_refresh();
}

static void rx_del_click(lv_event_t *e)
{
    (void)e;
    if (rx_pending_row) rx_pending_row = 0;
    else if (rx_n) rx_n--;
    tc_ui_refresh();
}

static void build_receive(lv_obj_t *p)
{
    rx_hint = mk_label(p, &tc_font_inter_500_17, TC_C_TEXT_SECOND);
    grid_build(p, &g_rx, GY_REST + 24, false, NULL, 0);
    rx_cur = mk_label(p, &tc_font_inter_600_20, TC_C_GOLD_TOP);
    for (int i = 0; i < 5; i++) {
        char d[2] = { (char)('1' + i), 0 };
        rx_row[i] = mk_button(p, TC_MARGIN + i * 86, 308, 74, 46, false);
        button_set_text(rx_row[i], d);
        lv_obj_add_event_cb(rx_row[i], rx_row_click, LV_EVENT_CLICKED, (void *)(intptr_t)(i + 1));
        rx_col[i] = mk_button(p, TC_MARGIN + i * 86, 364, 74, 46, false);
        button_set_text(rx_col[i], d);
        lv_obj_add_event_cb(rx_col[i], rx_col_click, LV_EVENT_CLICKED, (void *)(intptr_t)(i + 1));
        UI.obj[TC_UI_OBJ_TAP_ROW0 + i] = rx_row[i];
        UI.obj[TC_UI_OBJ_TAP_COL0 + i] = rx_col[i];
    }
    rx_card = mk_card(p, TC_MARGIN, 424, CONTENT_W, 62);
    rx_text = mk_label(rx_card, &tc_font_inter_600_28, TC_C_TEXT);
    lv_obj_set_pos(rx_text, 16, 12);
    lv_obj_set_width(rx_text, CONTENT_W - 32);
    rx_note = mk_para(p, TC_MARGIN, 494, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    rx_space = mk_button(p, TC_MARGIN, 520, 204, 46, false);
    lv_obj_add_event_cb(rx_space, rx_space_click, LV_EVENT_CLICKED, NULL);
    rx_del = mk_button(p, TC_MARGIN + 216, 520, 204, 46, false);
    lv_obj_add_event_cb(rx_del, rx_del_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_TAP_SPACE] = rx_space;
    UI.obj[TC_UI_OBJ_TAP_DELETE] = rx_del;
}

static void refresh_receive(void)
{
    lv_label_set_text(rx_hint, tr(TC_T_TAP_RX_HINT));
    at_center(rx_hint, TC_SCREEN_W / 2, 14);
    int hr = 0, hc = 0;
    if (rx_pending_row) hr = rx_pending_row;
    else if (rx_n && rx_r[rx_n - 1]) { hr = rx_r[rx_n - 1]; hc = rx_c[rx_n - 1]; }
    grid_mark(&g_rx, hr, hc, 1);
    char cur[64] = "";
    if (rx_pending_row) snprintf(cur, sizeof cur, "%s %d, %s ?", tr(TC_T_TAP_ROW), rx_pending_row, tr(TC_T_TAP_COL));
    lv_label_set_text(rx_cur, cur);
    lv_label_set_long_mode(rx_cur, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(rx_cur, 140);
    lv_obj_set_pos(rx_cur, 326, GY_REST + 24 + 40);
    lv_label_set_long_mode(rx_cur, LV_LABEL_LONG_WRAP);
    for (int i = 0; i < 5; i++) {
        button_set_active(rx_row[i], rx_pending_row == i + 1);
        button_set_active(rx_col[i], false);
    }
    char text[TC_TAP_MAX_CHARS + 2];
    tc_tap_decode_t d = tc_tap_decode(rx_r, rx_c, rx_n, text, sizeof text);
    if (rx_n == 0) {
        lv_label_set_text(rx_text, tr(TC_T_HEX_EMPTY_RX));
        lv_obj_set_style_text_color(rx_text, TC_COL(TC_C_TEXT_DISABLED), 0);
    } else {
        lv_label_set_text(rx_text, text);
        lv_obj_set_style_text_color(rx_text, TC_COL(TC_C_TEXT), 0);
    }
    lv_label_set_long_mode(rx_text, LV_LABEL_LONG_CLIP);
    lv_label_set_text(rx_note, d.ambiguous ? tr(TC_T_TAP_CK_MAYBE) : "");
    button_set_text(rx_space, tr(TC_T_TAP_SPACE));
    button_set_text(rx_del, tr(TC_T_TAP_DELETE));
}

/* ---- trainer ---------------------------------------------------------------------------- */

static void tr_new_letter(void)
{
    tc_rng_next(&rng);
    uint32_t v = tc_rng_next(&rng) % 25u;
    tr_row = (int)(v / 5u) + 1;
    tr_col = (int)(v % 5u) + 1;
    tr_state = 1;
    tr_due = true;                                  /* its taps begin when the page stands */
}

static void tr_taps(void)
{
    tr_due = false;
    tc_tap_seq_cell(seq, (unsigned)tr_row, (unsigned)tr_col);
    tc_seqplay_start(&player, seq, TC_UNIT_MS, false);
    playing = true;
}

static void tr_other(int arg)
{
    (void)arg;
    playing = false;
    tr_new_letter();
    tc_ui_refresh();
}

static void tr_play_click(lv_event_t *e)
{
    (void)e;
    if (tc_slide_busy()) return;
    if (tr_state >= 2) {
        tc_slide(TC_SLIDE_NEXT, UI.pane[TC_SEC_TAP][2], tr_other, 0);
        return;
    }
    if (tr_state == 0) tr_new_letter();
    tr_taps();                                      /* or the same taps again */
    tc_ui_refresh();
}

static void tr_next_click(lv_event_t *e)
{
    (void)e;
    if (!tc_slide_busy()) tc_slide(TC_SLIDE_NEXT, UI.pane[TC_SEC_TAP][2], tr_other, 0);
}

static void tr_cell_click(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (tr_state != 1) return;
    tr_answer_row = idx / 5 + 1;
    tr_answer_col = idx % 5 + 1;
    tr_state = (tr_answer_row == tr_row && tr_answer_col == tr_col) ? 2 : 3;
    tc_ui_refresh();
}

static void build_trainer(lv_obj_t *p)
{
    tr_hint = mk_label(p, &tc_font_inter_500_17, TC_C_TEXT_SECOND);
    grid_build(p, &g_tr, GY_REST + 24, true, tr_cell_click, TC_UI_OBJ_TAP_CELL0);
    tr_dot = mk_dot(p, 392, GY_REST + 24 + 60, 92);
    tr_result = mk_para(p, TC_MARGIN, 312, CONTENT_W, &tc_font_inter_600_21, TC_C_TEXT);
    tr_play = mk_button(p, TC_MARGIN, 400, CONTENT_W, 58, true);
    lv_obj_add_event_cb(tr_play, tr_play_click, LV_EVENT_CLICKED, NULL);
    tr_next = mk_button(p, TC_MARGIN, 470, CONTENT_W, 50, false);
    lv_obj_add_event_cb(tr_next, tr_next_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_TAP_TRAIN_PLAY] = tr_play;
    UI.obj[TC_UI_OBJ_TAP_TRAIN_NEXT] = tr_next;
}

static void refresh_trainer(void)
{
    lv_label_set_text(tr_hint, tr(TC_T_TAP_TRAIN_Q));
    at_center(tr_hint, TC_SCREEN_W / 2, 14);
    bool on = false;
    if (playing) {
        tc_seqview_t v = tc_seqplay_poll(&player);
        if (v.running) on = v.on; else playing = false;
    }
    dot_light(tr_dot, on);
    grid_clear(&g_tr);
    if (tr_state >= 2) grid_mark_cell(&g_tr, tr_row, tr_col, 1);
    if (tr_state == 3) grid_mark_cell(&g_tr, tr_answer_row, tr_answer_col, 3);
    char r[96] = "";
    uint32_t col = TC_C_TEXT;
    if (tr_state == 1) { snprintf(r, sizeof r, "%s", tr(TC_T_TAP_TRAIN_TAP)); col = TC_C_TEXT_SECOND; }
    if (tr_state == 2) { snprintf(r, sizeof r, "%s", tr(TC_T_TAP_RIGHT)); col = TC_C_GOLD_TOP; }
    if (tr_state == 3) {
        char l[8];
        char ch = tc_tap_letter((unsigned)tr_row, (unsigned)tr_col);
        snprintf(l, sizeof l, "%c", ch);
        snprintf(r, sizeof r, tr(TC_T_TAP_WRONG), ch == 'C' ? "C (K)" : l);
        col = TC_C_WARNING;
    }
    lv_label_set_text(tr_result, r);
    lv_obj_set_style_text_color(tr_result, TC_COL(col), 0);
    button_set_text(tr_play, tr(TC_T_TAP_TRAIN_PLAY));
    button_set_text(tr_next, tr(TC_T_TAP_NEXT));
}

/* ---- interface ----------------------------------------------------------------------------- */

void tc_ui_tap_build(lv_obj_t *pane[])
{
    if (!seq) seq = lv_malloc_zeroed(sizeof *seq);
    if (!seg_letter) seg_letter = lv_malloc_zeroed(TC_SEQ_MAX_SEGS * sizeof *seg_letter);
    tc_seqplay_init(&player, clk, NULL);
    tc_rng_seed(&rng, 20261219u);
    rx_n = 0; rx_pending_row = 0; tr_state = 0; playing = false;
    code_status = TC_TAP_EMPTY;
    memset(&code, 0, sizeof code);
    build_send(pane[0]);
    build_receive(pane[1]);
    build_trainer(pane[2]);
}

void tc_ui_tap_refresh(void)
{
    switch (UI.app->tab[TC_SEC_TAP]) {
    case 0: refresh_send(); break;
    case 1: refresh_receive(); break;
    default: refresh_trainer(); break;
    }
}

void tc_ui_tap_tick(void)
{
    if (tr_due) {
        tr_taps();
        tc_ui_refresh();
    }
    if (!playing) return;
    static bool last_on = false;
    static unsigned last_seg = (unsigned)-1;
    tc_seqview_t v = tc_seqplay_poll(&player);
    if (!v.running || v.on != last_on || v.seg != last_seg) {
        last_on = v.on;
        last_seg = v.seg;
        tc_ui_refresh();
    }
}

void tc_ui_tap_leave(void)
{
    tc_seqplay_stop(&player);
    playing = false;
    tr_due = false;
}

bool tc_ui_tap_playing(void) { return playing; }

void tc_ui_tap_wipe(void)
{
    memset(rx_r, 0, sizeof rx_r);
    memset(rx_c, 0, sizeof rx_c);
    rx_n = 0;
    rx_pending_row = 0;
    memset(&code, 0, sizeof code);
    if (seq) memset(seq, 0, sizeof *seq);
    lv_free(seq);
    lv_free(seg_letter);
    seq = NULL;
    tx_ta = NULL;                       /* the field goes with the page */
    seg_letter = NULL;
}

lv_obj_t *tc_ui_tap_ta(void) { return tx_ta; }
