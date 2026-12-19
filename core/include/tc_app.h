/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * The App controller: which page is open, the language of the screens and
 * the settings of the sections. The UI draws; every decision is here.
 */
#ifndef TC_APP_H
#define TC_APP_H

#include "tc_i18n.h"
#include "tc_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TC_SEC_HEX = 0, TC_SEC_TAP, TC_SEC_GROUND, TC_SEC_ALPINE,
    TC_SEC_SPELL, TC_SEC_FLAGS, TC_SEC_PHRASES, TC_SEC_MORSE,
    TC_SEC_COUNT
} tc_section_t;

#define TC_PAGE_START   (-1)

/* Tabs of each section (the number of tabs, in the order of the plan). */
#define TC_TABS_MAX 3

/* Hex board pace: characters per second, shown as 0.7 / 1.0 / 1.3 / 1.7 / 2.0.
 * The period of each step is at least TC_HEX_PERIOD_MIN_MS (450 ms). */
#define TC_HEX_PACE_STEPS 5

typedef struct {
    tc_lang_t lang;
    int       page;                    /* TC_PAGE_START or a tc_section_t    */
    uint8_t   tab[TC_SEC_COUNT];
    uint8_t   hex_pace;                /* 0..TC_HEX_PACE_STEPS-1             */
    bool      hex_repeat;
    uint8_t   phrase_lang;             /* index into the phrase languages    */
    uint8_t   phrase;                  /* index of the phrase                */
    bool      closed;                  /* the App was closed (chevron)       */
} tc_app_t;

void tc_app_init(tc_app_t *a, tc_lang_t lang);

unsigned tc_section_tab_count(tc_section_t s);
tc_text_id_t tc_section_title(tc_section_t s);
tc_text_id_t tc_section_line(tc_section_t s);

void tc_app_set_lang(tc_app_t *a, tc_lang_t lang);
/* Open a section's page. False for an invalid section. */
bool tc_app_open(tc_app_t *a, int section);
void tc_app_set_tab(tc_app_t *a, unsigned tab);
/* The chevron: from a section to the start page; from the start page the App
 * closes. Returns true if the App closed. */
bool tc_app_back(tc_app_t *a);

void tc_app_set_hex_pace(tc_app_t *a, int step);          /* clamped          */
uint32_t tc_app_hex_period_ms(const tc_app_t *a);
unsigned tc_app_hex_pace_x10(const tc_app_t *a);          /* 7, 10, 13, 17, 20 */

void tc_app_set_phrase_lang(tc_app_t *a, int index);       /* clamped          */
void tc_app_set_phrase(tc_app_t *a, int index);            /* clamped          */

#ifdef __cplusplus
}
#endif
#endif /* TC_APP_H */
