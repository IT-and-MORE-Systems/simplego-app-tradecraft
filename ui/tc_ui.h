/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * The App's LVGL screens: start page and one page per section. The UI only
 * draws and forwards touches; every decision is in the core (core/include).
 */
#ifndef TC_UI_H
#define TC_UI_H

#include "lvgl.h"
#include "tc_app.h"
#include "tc_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void (*on_close)(void *ctx);   /* the chevron on the start page: the host closes the App */
    void *ctx;
    bool dock_mock;                /* draw the static copy of the host Dock (PC only) */
    tc_now_fn now;                 /* clock for the players; NULL: lv_tick_get */
    void *now_ctx;
    /* SOS Light, if the host offers it now (installed and active): the Morse
     * section shows "Open SOS Light". NULL: no host, no button. */
    bool (*sos_offered)(void *ctx);
    void (*sos_open)(void *ctx);
    /* a text field was built (a section is built when it first shows) */
    void (*text_field)(void *ctx, lv_obj_t *ta);
    /* something moves: frames at the display's rate (NULL: as it is) */
    void (*every_frame)(void *ctx, bool on);
} tc_ui_cfg_t;

void tc_ui_create(lv_obj_t *screen, tc_app_t *app, const tc_ui_cfg_t *cfg);
void tc_ui_refresh(void);          /* re-read the controller, redraw every text */
void tc_ui_tick(void);
void tc_ui_shutdown(void);         /* call before the screen is deleted: events are ignored from then on */             /* poll the players (also called by an LVGL timer) */
/* The UI goes: the players stop, what was typed and received is overwritten
 * and the timer is deleted. The host deletes the screen afterwards. */
void tc_ui_destroy(void);
/* The open section flashes a signal now (hex board, tap code, Morse, alpine) */
bool tc_ui_signalling(void);
/* The host's way back, the same as the chevron: from a section to the start
 * page. False on the start page (the host then closes the App). */
bool tc_ui_back(void);

/* the page moves now: it takes no touch until it stands */
bool tc_ui_moving(void);

/* ---- hooks for the PC scenario (they only look, or send a click) --------- */
typedef enum {
    TC_UI_OBJ_CHEVRON, TC_UI_OBJ_TAB0, TC_UI_OBJ_TAB1, TC_UI_OBJ_TAB2,
    TC_UI_OBJ_ROW0,                          /* start page rows, ROW0 + section */
    TC_UI_OBJ_HEX_TEXT = TC_UI_OBJ_ROW0 + 8, TC_UI_OBJ_HEX_START, TC_UI_OBJ_HEX_PACE_PLUS,
    TC_UI_OBJ_HEX_PACE_MINUS, TC_UI_OBJ_HEX_REPEAT, TC_UI_OBJ_HEX_RX_RING0,   /* + 16 */
    TC_UI_OBJ_HEX_RX_DELETE = TC_UI_OBJ_HEX_RX_RING0 + 16, TC_UI_OBJ_HEX_RX_CLEAR,
    TC_UI_OBJ_TAP_TEXT, TC_UI_OBJ_TAP_PLAY, TC_UI_OBJ_TAP_ROW0, /* 5 */
    TC_UI_OBJ_TAP_COL0 = TC_UI_OBJ_TAP_ROW0 + 5, TC_UI_OBJ_TAP_SPACE = TC_UI_OBJ_TAP_COL0 + 5,
    TC_UI_OBJ_TAP_DELETE, TC_UI_OBJ_TAP_TRAIN_PLAY, TC_UI_OBJ_TAP_TRAIN_NEXT,
    TC_UI_OBJ_TAP_CELL0,                      /* + 25 */
    TC_UI_OBJ_ALP_DISTRESS = TC_UI_OBJ_TAP_CELL0 + 25, TC_UI_OBJ_ALP_ANSWER, TC_UI_OBJ_ALP_START,
    TC_UI_OBJ_SP_TEXT, TC_UI_OBJ_MO_KEY, TC_UI_OBJ_MO_SHOW, TC_UI_OBJ_MO_NEXT,
    TC_UI_OBJ_MO_CHOICE0,                     /* + 4 */
    TC_UI_OBJ_MO_TILE0 = TC_UI_OBJ_MO_CHOICE0 + 4,   /* + 36 */
    TC_UI_OBJ_PH_LANG = TC_UI_OBJ_MO_TILE0 + 36, TC_UI_OBJ_PH_CHIP0,        /* + 15 */
    TC_UI_OBJ_PH_SHEET_ROW0 = TC_UI_OBJ_PH_CHIP0 + 15,                      /* + 30 */
    TC_UI_OBJ_TILE0 = TC_UI_OBJ_PH_SHEET_ROW0 + 30,                          /* generic grid tiles + 40 */
    TC_UI_OBJ_DETAIL_CLOSE = TC_UI_OBJ_TILE0 + 40, TC_UI_OBJ_FLAG_DETAIL_CLOSE,
    TC_UI_OBJ_SEMA0, TC_UI_OBJ_FLAGT0 = TC_UI_OBJ_SEMA0 + 30,      /* semaphore tiles (26 + 3 special), flag tiles (26) */
    TC_UI_OBJ_MO_SOS = TC_UI_OBJ_FLAGT0 + 30,                    /* "Open SOS Light" */
    TC_UI_OBJ_COUNT
} tc_ui_obj_t;
lv_obj_t *tc_ui_obj(tc_ui_obj_t which);
lv_obj_t *tc_ui_hex_ta(void);
lv_obj_t *tc_ui_tap_ta(void);
lv_obj_t *tc_ui_spell_ta(void);
uint32_t tc_ui_morse_target(void);          /* the character to key */
int tc_ui_morse_quiz_correct(void);         /* index of the right choice */

#ifdef __cplusplus
}
#endif
#endif
