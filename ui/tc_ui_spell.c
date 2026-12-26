/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Section 5: ICAO spelling alphabet and radio words. Tabs: spell a text,
 * the alphabet with digits, the radio procedure words.
 */
#include "tc_ui_priv.h"
#include "tc_utf8.h"

#define NTILES 36
#define TW 140
#define TH 46

static lv_obj_t *ta, *card, *res, *note, *unknown_note;
static lv_obj_t *tile[NTILES];
static lv_obj_t *list, *w_row[40], *w_word[40], *w_mean[40], *w_tag[40];
static bool had_unknown;

static void changed(lv_event_t *e) { (void)e; tc_ui_refresh(); }

static const tc_spell_t *find_letter(uint32_t cp)
{
    if (cp >= 'a' && cp <= 'z') cp -= 32;
    for (size_t i = 0; i < tc_spell_letter_count; i++)
        if ((uint32_t)tc_spell_letters[i].letter == cp) return &tc_spell_letters[i];
    return NULL;
}

static const tc_digit_t *find_digit(uint32_t cp)
{
    for (size_t i = 0; i < tc_spell_digit_count; i++)
        if ((uint32_t)tc_spell_digits[i].digit == cp) return &tc_spell_digits[i];
    return NULL;
}

static void build_spell(lv_obj_t *p)
{
    card = mk_textfield(p, TC_MARGIN, 4, CONTENT_W, 62, &ta);
    lv_textarea_set_max_length(ta, 40);
    lv_obj_add_event_cb(ta, changed, LV_EVENT_VALUE_CHANGED, NULL);
    UI.obj[TC_UI_OBJ_SP_TEXT] = ta;
    res = mk_para(p, TC_MARGIN, 84, CONTENT_W, &tc_font_inter_600_28, TC_C_TEXT);
    lv_label_set_recolor(res, true);
    lv_obj_set_style_text_line_space(res, 8, 0);
    unknown_note = mk_para(p, TC_MARGIN, 500, CONTENT_W, &tc_font_inter_400_15, TC_C_WARNING);
    note = mk_para(p, TC_MARGIN, 530, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
}

static void refresh_spell(void)
{
    lv_textarea_set_placeholder_text(ta, tr(TC_T_SP_PLACEHOLDER));
    lv_obj_set_style_border_color(card, TC_COL(lv_obj_has_state(ta, LV_STATE_FOCUSED) ? TC_C_GOLD : TC_C_TILE_BORDER), 0);
    const char *t = lv_textarea_get_text(ta);
    char out[900];
    size_t o = 0, len = strlen(t), pos = 0;
    had_unknown = false;
    out[0] = 0;
    while (pos < len && o + 64 < sizeof out) {
        uint32_t cp;
        if (tc_utf8_next(t, len, &pos, &cp) != TC_U8_OK) break;
        if (cp == ' ') { o += (size_t)snprintf(out + o, sizeof out - o, "\n"); continue; }
        const tc_spell_t *l = find_letter(cp);
        const tc_digit_t *d = find_digit(cp);
        if (l) o += (size_t)snprintf(out + o, sizeof out - o, "%s  ", l->word);
        else if (d) o += (size_t)snprintf(out + o, sizeof out - o, "%s  ", d->word);
        else {
            char ch[8] = { 0 };
            tc_utf8_encode(cp, ch);
            had_unknown = true;
            o += (size_t)snprintf(out + o, sizeof out - o, "#F2A23A ?#  ");
        }
    }
    /* word separators: a space becomes a line break; collapse the double blank */
    lv_label_set_text(res, out);
    lv_label_set_text(unknown_note, had_unknown ? tr(TC_T_SP_NO_WORD) : "");
    lv_label_set_text(note, tr(TC_T_SP_NOTE));
}

static void build_alphabet(lv_obj_t *p)
{
    for (int i = 0; i < NTILES; i++) {
        int col = i % 3, row = i / 3;
        lv_obj_t *t = mk_box(p, TC_MARGIN + col * (TW + 5), 4 + row * (TH + 1), TW, TH);
        lv_obj_set_style_radius(t, 10, 0);
        lv_obj_set_style_bg_color(t, TC_COL(TC_C_SURFACE), 0);
        lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(t, TC_COL(TC_C_TILE_BORDER), 0);
        lv_obj_set_style_border_width(t, 1, 0);
        const char *word, *pron;
        char c[2];
        if (i < 26) { c[0] = tc_spell_letters[i].letter; word = tc_spell_letters[i].word; pron = tc_spell_letters[i].pron; }
        else { c[0] = tc_spell_digits[i - 26].digit; word = tc_spell_digits[i - 26].word; pron = tc_spell_digits[i - 26].pron; }
        c[1] = 0;
        lv_obj_t *l = mk_label(t, &tc_font_inter_600_20, TC_C_GOLD_TOP);
        lv_label_set_text(l, c);
        lv_obj_set_pos(l, 10, (TH - lh(&tc_font_inter_600_20)) / 2 - 1);
        lv_obj_t *w = mk_label(t, &tc_font_inter_500_15, TC_C_TEXT);
        lv_label_set_text(w, word);
        lv_obj_set_pos(w, 34, 5);
        lv_obj_t *pr = mk_label(t, &tc_font_inter_400_13, TC_C_TEXT_SECOND);
        lv_label_set_text(pr, pron);
        lv_obj_set_width(pr, TW - 38);
        lv_obj_set_pos(pr, 34, 5 + lh(&tc_font_inter_500_15));
        tile[i] = t;
    }
}

static void build_words(lv_obj_t *p)
{
    list = mk_box(p, 0, 0, TC_SCREEN_W, PANE_H);
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
    for (size_t i = 0; i < tc_radio_word_count && i < 40; i++) {
        w_row[i] = mk_box(list, 0, 0, TC_SCREEN_W, 10);
        w_word[i] = mk_label(w_row[i], &tc_font_inter_600_17, TC_C_TEXT);
        w_tag[i] = mk_label(w_row[i], &tc_font_inter_400_13, TC_C_TEXT_DISABLED);
        w_mean[i] = mk_para(w_row[i], 0, 0, CONTENT_W, &tc_font_inter_400_15, TC_C_TEXT_SECOND);
    }
}

static void refresh_words(void)
{
    bool de = UI.app->lang == TC_LANG_DE;
    int y = 4;
    for (size_t i = 0; i < tc_radio_word_count && i < 40; i++) {
        const tc_radio_word_t *w = &tc_radio_words[i];
        uint32_t col = TC_C_GOLD_TOP;
        if (w->kind == TC_WORD_AVOID) col = TC_C_WARNING;
        lv_label_set_text(w_word[i], w->word);
        lv_obj_set_style_text_color(w_word[i], TC_COL(col), 0);
        lv_obj_set_pos(w_word[i], TC_MARGIN, 8);
        const char *tag = "";
        if (w->kind == TC_WORD_COMMON) tag = tr(TC_T_SP_NOT_ICAO);
        lv_label_set_text(w_tag[i], tag);
        lv_obj_update_layout(w_tag[i]);
        lv_obj_set_pos(w_tag[i], TC_SCREEN_W - TC_MARGIN - lv_obj_get_width(w_tag[i]), 12);
        lv_label_set_text(w_mean[i], de ? w->de : w->en);
        lv_obj_set_pos(w_mean[i], TC_MARGIN, 8 + lh(&tc_font_inter_600_17) + 2);
        lv_obj_update_layout(w_mean[i]);
        int h = 8 + lh(&tc_font_inter_600_17) + 2 + lv_obj_get_height(w_mean[i]) + 10;
        lv_obj_set_pos(w_row[i], 0, y);
        lv_obj_set_height(w_row[i], h);
        y += h;
    }
}

void tc_ui_spell_build(lv_obj_t *pane[])
{
    build_spell(pane[0]);
    build_alphabet(pane[1]);
    build_words(pane[2]);
}

void tc_ui_spell_refresh(void)
{
    switch (UI.app->tab[TC_SEC_SPELL]) {
    case 0: refresh_spell(); break;
    case 1: break;
    default: refresh_words(); break;
    }
}

lv_obj_t *tc_ui_spell_ta(void) { return ta; }

/* the field goes with the page */
void tc_ui_spell_wipe(void) { ta = NULL; }
