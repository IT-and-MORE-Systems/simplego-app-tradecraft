/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Shared by the UI files: layout numbers, small widget helpers, the section
 * interface. Not a public header.
 */
#ifndef TC_UI_PRIV_H
#define TC_UI_PRIV_H

#include <stdio.h>
#include <string.h>

#include "tc_fonts.h"
#include "tc_images.h"
#include "tc_flags.h"
#include "tc_tables.h"
#include "tc_theme.h"
#include "tc_ui.h"

/* vertical layout of the App area (480 x 708) */
#define Y_HDR_CY    38
#define Y_DIV1      72
#define Y_TAB_CY    98
#define Y_TAB_UL    121
#define Y_CONTENT   134                 /* top of every tab pane */
#define PANE_H      (TC_AREA_H - Y_CONTENT)
#define Y_CONTENT_1 84                  /* top of the pane of a page without tabs */
#define PANE1_H     (TC_AREA_H - Y_CONTENT_1)
#define CONTENT_W   (TC_SCREEN_W - 2 * TC_MARGIN)
#define TC_PI       3.14159265358979323846

typedef struct {
    tc_app_t *app;
    tc_ui_cfg_t cfg;
    lv_obj_t *screen, *area;
    lv_obj_t *chev, *title, *dot, *st1, *st2, *div1;
    lv_obj_t *intro;
    lv_obj_t *start;
    lv_obj_t *row[TC_SEC_COUNT];
    lv_obj_t *page[TC_SEC_COUNT];
    lv_obj_t *pane[TC_SEC_COUNT][TC_TABS_MAX];
    lv_obj_t *tab[TC_TABS_MAX], *tab_on[TC_TABS_MAX], *tab_ul;      /* a name at rest, and chosen */
    int tab_cx[TC_TABS_MAX], tab_w[TC_TABS_MAX], n_tabs;
    int strip_page;                       /* the page the strip was set up for, + 1 */
    lv_obj_t *tab_hit[TC_TABS_MAX];
    lv_obj_t *detail;                    /* overlay of the ground section */
    bool built[TC_SEC_COUNT];             /* sections built so far */
    lv_obj_t *flag_detail;               /* overlay of the flags section */
    lv_obj_t *obj[TC_UI_OBJ_COUNT];
} tc_ui_t;

extern tc_ui_t UI;

static inline const char *tr(tc_text_id_t id) { return tc_tr(UI.app->lang, id); }
uint32_t tc_ui_now(void);                    /* the injected clock */

/* ---- helpers (tc_ui.c) ---------------------------------------------------- */
lv_obj_t *mk_label(lv_obj_t *parent, const lv_font_t *font, uint32_t color);
lv_obj_t *mk_box(lv_obj_t *parent, int x, int y, int w, int h);
lv_obj_t *mk_line(lv_obj_t *parent, int y);
lv_obj_t *mk_icon(lv_obj_t *parent, const lv_image_dsc_t *src, uint32_t color);
lv_obj_t *mk_card(lv_obj_t *parent, int x, int y, int w, int h);
/* a button: label centred. primary = gold frame on dark gold, else grey frame */
lv_obj_t *mk_button(lv_obj_t *parent, int x, int y, int w, int h, bool primary);
void button_set_text(lv_obj_t *btn, const char *text);
void button_set_active(lv_obj_t *btn, bool active);    /* gold text and frame, blended */
void button_set_wrong(lv_obj_t *btn, bool wrong);
lv_obj_t *mk_textfield(lv_obj_t *parent, int x, int y, int w, int h, lv_obj_t **ta_out);
int lh(const lv_font_t *f);
void at_left(lv_obj_t *l, int x, int cy);
void at_right(lv_obj_t *l, int right_x, int cy);
void at_center(lv_obj_t *l, int cx, int cy);
void label_wrap(lv_obj_t *l, int w);                  /* wrap at width w */
/* a text paragraph block */
lv_obj_t *mk_para(lv_obj_t *parent, int x, int y, int w, const lv_font_t *f, uint32_t color);
void show(lv_obj_t *o, bool on);
/* tc_draw.c */
void pattern_set(lv_obj_t *box, const char *code, int unit, int gap, uint32_t color, bool centre);
lv_obj_t *mk_symbol(lv_obj_t *parent, int x, int y, int size, const int8_t *poly, uint32_t color, int width);
lv_obj_t *mk_flag(lv_obj_t *parent, int x, int y, int w, int h, const tc_flag_t *f, uint32_t notch_bg);
lv_obj_t *mk_figure(lv_obj_t *parent, int x, int y, int size, int arm_l, int arm_r, uint32_t color, int width, bool flags);

/* ---- sections: build once, refresh on every change, tick while visible ---- */
void tc_ui_hex_build(lv_obj_t *pane[]);
void tc_ui_hex_refresh(void);
void tc_ui_hex_tick(void);
void tc_ui_hex_leave(void);
bool tc_ui_hex_playing(void);
void tc_ui_hex_wipe(void);
void tc_ui_tap_build(lv_obj_t *pane[]);
void tc_ui_tap_refresh(void);
void tc_ui_tap_tick(void);
void tc_ui_tap_leave(void);
bool tc_ui_tap_playing(void);
void tc_ui_tap_wipe(void);
void tc_ui_ground_build(lv_obj_t *pane[]);
void tc_ui_ground_refresh(void);
bool tc_ui_ground_card_close(void);         /* the open card goes; false: none was open */
void tc_ui_alpine_build(lv_obj_t *pane[]);
void tc_ui_alpine_refresh(void);
void tc_ui_alpine_tick(void);
void tc_ui_alpine_leave(void);
bool tc_ui_alpine_playing(void);
void tc_ui_spell_build(lv_obj_t *pane[]);
void tc_ui_spell_refresh(void);
void tc_ui_spell_wipe(void);
void tc_ui_flags_build(lv_obj_t *pane[]);
void tc_ui_flags_refresh(void);
bool tc_ui_flags_card_close(void);
void tc_ui_phrases_build(lv_obj_t *pane[]);
void tc_ui_phrases_refresh(void);
bool tc_ui_phrases_list_close(void);
void tc_ui_morse_build(lv_obj_t *pane[]);
void tc_ui_morse_refresh(void);
void tc_ui_morse_tick(void);
void tc_ui_morse_leave(void);
bool tc_ui_morse_playing(void);
void tc_ui_morse_wipe(void);

#endif
