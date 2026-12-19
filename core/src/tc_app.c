/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_app.h"

#include <string.h>

#include "tc_hex.h"
#include "tc_phrases.h"

static const struct {
    tc_text_id_t title, line;
    uint8_t tabs;
} k_sec[TC_SEC_COUNT] = {
    [TC_SEC_HEX]     = { TC_T_SEC_HEX,     TC_T_SEC_HEX_LINE,     3 },
    [TC_SEC_TAP]     = { TC_T_SEC_TAP,     TC_T_SEC_TAP_LINE,     3 },
    [TC_SEC_GROUND]  = { TC_T_SEC_GROUND,  TC_T_SEC_GROUND_LINE,  3 },
    [TC_SEC_ALPINE]  = { TC_T_SEC_ALPINE,  TC_T_SEC_ALPINE_LINE,  1 },
    [TC_SEC_SPELL]   = { TC_T_SEC_SPELL,   TC_T_SEC_SPELL_LINE,   3 },
    [TC_SEC_FLAGS]   = { TC_T_SEC_FLAGS,   TC_T_SEC_FLAGS_LINE,   2 },
    [TC_SEC_PHRASES] = { TC_T_SEC_PHRASES, TC_T_SEC_PHRASES_LINE, 1 },
    [TC_SEC_MORSE]   = { TC_T_SEC_MORSE,   TC_T_SEC_MORSE_LINE,   3 },
};

/* pace step -> period in ms (1.5 s, 1 s, 0.75 s, 0.6 s, 0.5 s per character) */
static const uint16_t k_period[TC_HEX_PACE_STEPS] = { 1500, 1000, 750, 600, 500 };
static const uint8_t  k_pace_x10[TC_HEX_PACE_STEPS] = { 7, 10, 13, 17, 20 };

void tc_app_init(tc_app_t *a, tc_lang_t lang)
{
    memset(a, 0, sizeof(*a));
    a->lang = lang;
    a->page = TC_PAGE_START;
    a->hex_pace = 1;
}

unsigned tc_section_tab_count(tc_section_t s)
{
    return (unsigned)s < TC_SEC_COUNT ? k_sec[s].tabs : 0u;
}

tc_text_id_t tc_section_title(tc_section_t s) { return k_sec[(unsigned)s < TC_SEC_COUNT ? s : 0].title; }
tc_text_id_t tc_section_line(tc_section_t s)  { return k_sec[(unsigned)s < TC_SEC_COUNT ? s : 0].line; }

void tc_app_set_lang(tc_app_t *a, tc_lang_t lang)
{
    if ((unsigned)lang < TC_LANG_COUNT) a->lang = lang;
}

bool tc_app_open(tc_app_t *a, int section)
{
    if (section < 0 || section >= TC_SEC_COUNT) return false;
    a->page = section;
    return true;
}

void tc_app_set_tab(tc_app_t *a, unsigned tab)
{
    if (a->page < 0 || a->page >= TC_SEC_COUNT) return;
    if (tab < k_sec[a->page].tabs) a->tab[a->page] = (uint8_t)tab;
}

bool tc_app_back(tc_app_t *a)
{
    if (a->page != TC_PAGE_START) { a->page = TC_PAGE_START; return false; }
    a->closed = true;
    return true;
}

void tc_app_set_hex_pace(tc_app_t *a, int step)
{
    if (step < 0) step = 0;
    if (step >= TC_HEX_PACE_STEPS) step = TC_HEX_PACE_STEPS - 1;
    a->hex_pace = (uint8_t)step;
}

uint32_t tc_app_hex_period_ms(const tc_app_t *a)
{
    uint32_t p = k_period[a->hex_pace < TC_HEX_PACE_STEPS ? a->hex_pace : 1];
    return p < TC_HEX_PERIOD_MIN_MS ? TC_HEX_PERIOD_MIN_MS : p;
}

unsigned tc_app_hex_pace_x10(const tc_app_t *a)
{
    return k_pace_x10[a->hex_pace < TC_HEX_PACE_STEPS ? a->hex_pace : 1];
}

void tc_app_set_phrase_lang(tc_app_t *a, int index)
{
    if (index < 0) index = 0;
    if (index >= (int)tc_phrase_lang_count()) index = (int)tc_phrase_lang_count() - 1;
    a->phrase_lang = (uint8_t)index;
}

void tc_app_set_phrase(tc_app_t *a, int index)
{
    if (index < 0) index = 0;
    if (index >= TC_PHRASE_COUNT) index = TC_PHRASE_COUNT - 1;
    a->phrase = (uint8_t)index;
}
