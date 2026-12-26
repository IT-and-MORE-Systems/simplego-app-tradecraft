/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Section 7: emergency phrases. One big card with the phrase in the chosen
 * language, to hold up to someone; the 15 phrases as chips; a language
 * sheet. A script without a font in this build says so and shows no wrong
 * glyphs. Every language shows its check status.
 */
#include "tc_phrases.h"
#include "tc_slide.h"
#include "tc_ui_priv.h"

typedef struct { const lv_font_t *big, *name; bool built_in; } script_font_t;

static script_font_t font_of(tc_script_t s)
{
    switch (s) {
    case TC_SCRIPT_LATIN: case TC_SCRIPT_GREEK: case TC_SCRIPT_CYRILLIC:
        return (script_font_t){ &tc_font_phr_latin_44, &tc_font_phr_latin_22, true };
    case TC_SCRIPT_ARABIC:   return (script_font_t){ &tc_font_phr_arabic_44, &tc_font_phr_arabic_22, true };
    case TC_SCRIPT_HEBREW:   return (script_font_t){ &tc_font_phr_hebrew_44, &tc_font_phr_hebrew_22, true };
    case TC_SCRIPT_JAPANESE: return (script_font_t){ &tc_font_phr_japanese_44, &tc_font_phr_japanese_22, true };
    default:                 return (script_font_t){ &tc_font_phr_latin_44, &tc_font_phr_latin_22, false };
    }
}

static const tc_text_id_t k_chip[TC_PHRASE_COUNT] = {
    TC_T_PH_HELP, TC_T_PH_DOCTOR, TC_T_PH_AMBULANCE, TC_T_PH_POLICE, TC_T_PH_FIRE,
    TC_T_PH_HOSPITAL, TC_T_PH_LOST, TC_T_PH_HURT, TC_T_PH_ALLERGIC, TC_T_PH_MEDICINE,
    TC_T_PH_WATER, TC_T_PH_DANGER, TC_T_PH_SOMEONE, TC_T_PH_UNDERSTAND, TC_T_PH_THANKS,
};

static lv_obj_t *btn_lang, *lang_native, *lang_name, *lang_chev;
static lv_obj_t *card, *big, *roman, *own, *status_dot, *status, *hint, *nofont;
static lv_obj_t *chip[TC_PHRASE_COUNT];
static lv_obj_t *sheet, *sheet_title, *sheet_list, *row[30], *row_native[30], *row_name[30], *row_mark[30];

static void list_open(int arg)
{
    (void)arg;
    show(sheet, true);
    tc_ui_refresh();
}

/* lang < 0: the list goes without a choice */
static void list_gone(int lang)
{
    if (lang >= 0) tc_app_set_phrase_lang(UI.app, lang);
    show(sheet, false);
    tc_ui_refresh();
}

static void lang_click(lv_event_t *e)
{
    (void)e;
    if (!tc_slide_busy()) tc_slide(TC_SLIDE_RISE, sheet, list_open, 0);
}

static void phrase_take(int i)
{
    tc_app_set_phrase(UI.app, i);
    tc_ui_refresh();
}

static void chip_click(lv_event_t *e)
{
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (!tc_slide_busy() && UI.app->phrase != i) tc_slide(TC_SLIDE_NEXT, card, phrase_take, i);
}

static void row_click(lv_event_t *e)
{
    if (!tc_slide_busy()) tc_slide(TC_SLIDE_SINK, sheet, list_gone, (int)(intptr_t)lv_event_get_user_data(e));
}

bool tc_ui_phrases_list_close(void)
{
    if (!sheet || UI.app->page != TC_SEC_PHRASES || lv_obj_has_flag(sheet, LV_OBJ_FLAG_HIDDEN)) return false;
    tc_slide(TC_SLIDE_SINK, sheet, list_gone, -1);
    return true;
}

static void sheet_dim_click(lv_event_t *e)
{
    (void)e;
    if (!tc_slide_busy()) (void)tc_ui_phrases_list_close();
}

void tc_ui_phrases_build(lv_obj_t *pane[])
{
    lv_obj_t *p = pane[0];
    btn_lang = mk_button(p, TC_MARGIN, 6, CONTENT_W, 52, false);
    lv_label_set_text(lv_obj_get_child(btn_lang, 0), "");
    lv_obj_add_event_cb(btn_lang, lang_click, LV_EVENT_CLICKED, NULL);
    UI.obj[TC_UI_OBJ_PH_LANG] = btn_lang;
    lang_native = mk_label(btn_lang, &tc_font_phr_latin_22, TC_C_TEXT);
    lang_name = mk_label(btn_lang, &tc_font_inter_400_17, TC_C_TEXT_SECOND);
    lang_chev = mk_icon(btn_lang, &tc_img_chevron_down, TC_C_GOLD_TOP);

    card = mk_card(p, TC_MARGIN, 68, CONTENT_W, 250);
    lv_obj_set_style_border_color(card, TC_COL(TC_C_GOLD), 0);
    lv_obj_set_style_border_opa(card, LV_OPA_50, 0);
    big = mk_label(card, &tc_font_phr_latin_44, TC_C_TEXT);
    lv_obj_set_style_text_align(big, LV_TEXT_ALIGN_CENTER, 0);
    label_wrap(big, CONTENT_W - 32);
    roman = mk_label(card, &tc_font_inter_400_17, TC_C_GOLD_TOP);
    lv_obj_set_style_text_align(roman, LV_TEXT_ALIGN_CENTER, 0);
    label_wrap(roman, CONTENT_W - 32);
    own = mk_label(card, &tc_font_inter_400_17, TC_C_TEXT_SECOND);
    lv_obj_set_style_text_align(own, LV_TEXT_ALIGN_CENTER, 0);
    label_wrap(own, CONTENT_W - 32);
    nofont = mk_label(card, &tc_font_inter_500_17, TC_C_WARNING);
    lv_obj_set_style_text_align(nofont, LV_TEXT_ALIGN_CENTER, 0);
    label_wrap(nofont, CONTENT_W - 32);
    hint = mk_label(p, &tc_font_inter_400_15, TC_C_TEXT_SECOND);

    status_dot = mk_box(p, 0, 0, 8, 8);
    lv_obj_set_style_radius(status_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(status_dot, TC_COL(TC_C_WARNING), 0);
    lv_obj_set_style_bg_opa(status_dot, LV_OPA_COVER, 0);
    status = mk_label(p, &tc_font_inter_500_15, TC_C_WARNING);

    for (int i = 0; i < TC_PHRASE_COUNT; i++) {
        chip[i] = mk_button(p, TC_MARGIN + (i % 3) * 143, 362 + (i / 3) * 46, 134, 40, false);
        lv_obj_add_event_cb(chip[i], chip_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        UI.obj[TC_UI_OBJ_PH_CHIP0 + i] = chip[i];
        lv_obj_t *l = lv_obj_get_child(chip[i], 0);
        lv_obj_set_style_text_font(l, &tc_font_inter_500_14, 0);
    }

    /* the language sheet: covers the whole App area under the header */
    sheet = mk_box(UI.area, 0, Y_DIV1 + 1, TC_SCREEN_W, TC_AREA_H - Y_DIV1 - 1);
    lv_obj_set_style_bg_color(sheet, TC_COL(TC_C_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(sheet, LV_OPA_COVER, 0);
    lv_obj_add_flag(sheet, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(sheet, sheet_dim_click, LV_EVENT_CLICKED, NULL);
    sheet_title = mk_label(sheet, &tc_font_inter_600_20, TC_C_TEXT);
    sheet_list = mk_box(sheet, 0, 44, TC_SCREEN_W, TC_AREA_H - Y_DIV1 - 1 - 44);
    lv_obj_add_flag(sheet_list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(sheet_list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(sheet_list, LV_SCROLLBAR_MODE_OFF);
    size_t n = tc_phrase_lang_count();
    for (size_t i = 0; i < n && i < 30; i++) {
        row[i] = mk_box(sheet_list, 0, (int)i * 54, TC_SCREEN_W, 54);
        lv_obj_add_flag(row[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(row[i], LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_add_event_cb(row[i], row_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        UI.obj[TC_UI_OBJ_PH_SHEET_ROW0 + (int)i] = row[i];
        mk_line(row[i], 0);
        const tc_plang_t *L = tc_phrase_lang(i);
        script_font_t f = font_of(L->script);
        row_native[i] = mk_label(row[i], f.name, f.built_in ? TC_C_TEXT : TC_C_TEXT_DISABLED);
        row_name[i] = mk_label(row[i], &tc_font_inter_400_17, TC_C_TEXT_SECOND);
        row_mark[i] = mk_label(row[i], &tc_font_inter_400_13, TC_C_TEXT_DISABLED);
    }
}

void tc_ui_phrases_refresh(void)
{
    tc_app_t *a = UI.app;
    const tc_plang_t *L = tc_phrase_lang(a->phrase_lang);
    bool de = a->lang == TC_LANG_DE;
    script_font_t f = font_of(L->script);

    /* language chip */
    lv_label_set_text(lang_native, f.built_in ? L->name_native : L->name_en);
    lv_obj_set_style_text_font(lang_native, f.built_in ? f.name : &tc_font_inter_600_20, 0);
    lv_label_set_text(lang_name, strcmp(L->name_native, de ? L->name_de : L->name_en) ? (de ? L->name_de : L->name_en) : "");
    lv_obj_update_layout(lang_native);
    lv_obj_set_pos(lang_native, 22, (52 - lv_obj_get_height(lang_native)) / 2 - 1);
    at_right(lang_name, CONTENT_W - 56, 25);
    lv_obj_set_pos(lang_chev, CONTENT_W - 44, 14);
    if (!f.built_in) lv_label_set_text(lang_name, "");

    /* the card */
    const char *ph = L->phrase[a->phrase];
    const tc_plang_t *mine = tc_phrase_lang(tc_phrase_lang_find(de ? "de" : "en"));
    lv_obj_set_style_text_font(big, f.big, 0);
    lv_obj_set_style_text_font(roman, &tc_font_inter_400_17, 0);
    int y = 14;
    if (f.built_in) {
        lv_label_set_text(big, ph);
        show(big, true);
        show(nofont, false);
    } else {
        show(big, false);
        lv_label_set_text(nofont, tr(TC_T_PH_NO_FONT));
        lv_obj_set_pos(nofont, 16, 70);
        show(nofont, true);
    }
    lv_obj_set_pos(big, 16, y);
    lv_obj_update_layout(big);
    int bh = f.built_in ? lv_obj_get_height(big) : 0;
    /* the card keeps its size; the phrase is centred in the space above the small lines */
    int top_space = 250 - 64;
    int by = (top_space - bh) / 2;
    if (by < 8) by = 8;
    lv_obj_set_pos(big, 16, by);
    bool has_roman = L->roman[a->phrase] != NULL;
    lv_label_set_text(roman, has_roman ? L->roman[a->phrase] : "");
    show(roman, has_roman);
    lv_obj_set_pos(roman, 16, 250 - 64 + 4);
    lv_label_set_text(own, mine ? mine->phrase[a->phrase] : "");
    show(own, L != mine);
    lv_obj_set_pos(own, 16, has_roman ? 250 - 36 : 250 - 56 + 8);
    lv_label_set_long_mode(roman, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(roman, CONTENT_W - 32);
    lv_label_set_long_mode(own, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(own, CONTENT_W - 32);

    /* status of the check, and the hint under the phrase */
    lv_label_set_text(status, L->checked ? tr(TC_T_PH_CHECKED) : tr(TC_T_PH_UNCHECKED));
    lv_obj_set_style_text_color(status, TC_COL(L->checked ? TC_C_GOLD_TOP : TC_C_WARNING), 0);
    lv_obj_set_style_bg_color(status_dot, TC_COL(L->checked ? TC_C_GOLD_TOP : TC_C_WARNING), 0);
    at_left(status, TC_MARGIN + 16, 336);
    lv_obj_set_pos(status_dot, TC_MARGIN + 2, 332);
    lv_label_set_text(hint, tr(TC_T_PH_ALLERGIC_HINT));
    show(hint, a->phrase == 8);
    at_left(hint, TC_MARGIN, 350);
    if (a->phrase == 8) { at_left(status, TC_MARGIN + 16, 330); lv_obj_set_pos(status_dot, TC_MARGIN + 2, 326); }

    for (int i = 0; i < TC_PHRASE_COUNT; i++) {
        button_set_text(chip[i], tr(k_chip[i]));
        button_set_active(chip[i], a->phrase == i);
    }

    /* the sheet */
    lv_label_set_text(sheet_title, tr(TC_T_PH_CHOOSE));
    at_left(sheet_title, TC_MARGIN, 24);
    size_t n = tc_phrase_lang_count();
    for (size_t i = 0; i < n && i < 30; i++) {
        const tc_plang_t *X = tc_phrase_lang(i);
        script_font_t sf = font_of(X->script);
        bool sel = i == a->phrase_lang;
        lv_label_set_text(row_native[i], sf.built_in ? X->name_native : X->name_en);
        lv_obj_set_style_text_font(row_native[i], sf.built_in ? sf.name : &tc_font_inter_500_20, 0);
        lv_obj_set_style_text_color(row_native[i], TC_COL(sel ? TC_C_GOLD_TOP : (sf.built_in ? TC_C_TEXT : TC_C_TEXT_DISABLED)), 0);
        at_left(row_native[i], TC_MARGIN, 27);
        lv_label_set_text(row_name[i], sf.built_in && strcmp(X->name_native, de ? X->name_de : X->name_en) ? (de ? X->name_de : X->name_en) : "");
        at_right(row_name[i], TC_SCREEN_W - TC_MARGIN - (sel ? 34 : 0), 27);
        char m[64];
        snprintf(m, sizeof m, "%s", sf.built_in ? "" : tr(TC_T_PH_NO_FONT));
        lv_label_set_text(row_mark[i], m);
        lv_label_set_long_mode(row_mark[i], LV_LABEL_LONG_CLIP);
        lv_obj_set_width(row_mark[i], 250);
        at_right(row_mark[i], TC_SCREEN_W - TC_MARGIN, 27);
        lv_obj_set_style_text_align(row_mark[i], LV_TEXT_ALIGN_RIGHT, 0);
    }
}
