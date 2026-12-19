/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * The App controller: start page, sections in the order of the plan,
 * back, tabs, language, hex pace.
 */
#include "tests.h"
#include "test_util.h"
#include "tc_app.h"
#include "tc_hex.h"
#include "tc_phrases.h"

void test_app(void)
{
    test_group("app controller");
    tc_app_t a;
    tc_app_init(&a, TC_LANG_EN);
    ROW_INT("starts on the start page", TC_PAGE_START, a.page);
    ROW_INT("eight sections", 8, TC_SEC_COUNT);
    ROW_STR("section 1 title", "Hex board", tc_tr(TC_LANG_EN, tc_section_title(TC_SEC_HEX)));
    ROW_STR("section 2 title", "Tap code", tc_tr(TC_LANG_EN, tc_section_title(TC_SEC_TAP)));
    ROW_STR("section 3 title", "Ground to air", tc_tr(TC_LANG_EN, tc_section_title(TC_SEC_GROUND)));
    ROW_STR("section 4 title", "Alpine distress", tc_tr(TC_LANG_EN, tc_section_title(TC_SEC_ALPINE)));
    ROW_STR("section 5 title", "Spelling alphabet", tc_tr(TC_LANG_EN, tc_section_title(TC_SEC_SPELL)));
    ROW_STR("section 6 title", "Semaphore and flags", tc_tr(TC_LANG_EN, tc_section_title(TC_SEC_FLAGS)));
    ROW_STR("section 7 title", "Emergency phrases", tc_tr(TC_LANG_EN, tc_section_title(TC_SEC_PHRASES)));
    ROW_STR("section 8 title", "Morse", tc_tr(TC_LANG_EN, tc_section_title(TC_SEC_MORSE)));
    for (int s = 0; s < TC_SEC_COUNT; s++) {
        tc_app_init(&a, TC_LANG_EN);
        char name[48];
        snprintf(name, sizeof name, "open section %d", s + 1);
        ROW_BOOL(name, true, tc_app_open(&a, s));
        ROW_INT("page is the section", s, a.page);
        ROW_BOOL("back from a section does not close the App", false, tc_app_back(&a));
        ROW_INT("back lands on the start page", TC_PAGE_START, a.page);
        ROW_BOOL("back on the start page closes the App", true, tc_app_back(&a));
        ROW_BOOL("closed flag set", true, a.closed);
    }
    tc_app_init(&a, TC_LANG_EN);
    ROW_BOOL("section 8 does not exist", false, tc_app_open(&a, 8));
    ROW_BOOL("section -1 does not exist", false, tc_app_open(&a, -1));
    ROW_INT("page unchanged", TC_PAGE_START, a.page);
    /* tabs */
    tc_app_open(&a, TC_SEC_HEX);
    ROW_INT("hex board has 3 tabs", 3, tc_section_tab_count(TC_SEC_HEX));
    tc_app_set_tab(&a, 2);
    ROW_INT("tab 2", 2, a.tab[TC_SEC_HEX]);
    tc_app_set_tab(&a, 3);
    ROW_INT("tab 3 does not exist", 2, a.tab[TC_SEC_HEX]);
    tc_app_open(&a, TC_SEC_ALPINE);
    tc_app_set_tab(&a, 1);
    ROW_INT("alpine has one tab", 0, a.tab[TC_SEC_ALPINE]);
    ROW_INT("tabs: flags 2", 2, tc_section_tab_count(TC_SEC_FLAGS));
    ROW_INT("tabs: morse 3", 3, tc_section_tab_count(TC_SEC_MORSE));
    /* language */
    tc_app_set_lang(&a, TC_LANG_DE);
    ROW_INT("German", TC_LANG_DE, a.lang);
    tc_app_set_lang(&a, (tc_lang_t)7);
    ROW_INT("unknown language ignored", TC_LANG_DE, a.lang);
    /* hex pace */
    tc_app_init(&a, TC_LANG_EN);
    ROW_INT("default pace 1.0 per second", 10, tc_app_hex_pace_x10(&a));
    ROW_INT("default period 1000 ms", 1000, tc_app_hex_period_ms(&a));
    const unsigned want_x10[] = { 7, 10, 13, 17, 20 };
    const unsigned want_ms[] = { 1500, 1000, 750, 600, 500 };
    for (int i = 0; i < TC_HEX_PACE_STEPS; i++) {
        tc_app_set_hex_pace(&a, i);
        ROW_INT("pace step per second x10", want_x10[i], tc_app_hex_pace_x10(&a));
        ROW_INT("pace step period ms", want_ms[i], tc_app_hex_period_ms(&a));
        ROW_GE("period at least the flash limit", TC_HEX_PERIOD_MIN_MS, tc_app_hex_period_ms(&a));
    }
    tc_app_set_hex_pace(&a, -5);
    ROW_INT("pace clamped at the slow end", 0, a.hex_pace);
    tc_app_set_hex_pace(&a, 99);
    ROW_INT("pace clamped at the fast end", TC_HEX_PACE_STEPS - 1, a.hex_pace);
    /* phrases */
    tc_app_set_phrase_lang(&a, 99);
    ROW_INT("phrase language clamped", 29, a.phrase_lang);
    tc_app_set_phrase_lang(&a, -3);
    ROW_INT("phrase language clamped low", 0, a.phrase_lang);
    tc_app_set_phrase(&a, 99);
    ROW_INT("phrase clamped", 14, a.phrase);
}
