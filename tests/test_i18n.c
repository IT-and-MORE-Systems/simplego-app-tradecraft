/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tests.h"
#include "test_util.h"
#include "tc_i18n.h"
#include "tc_utf8.h"

#include <string.h>

/* the conversion specifications of a format string, in order, e.g. "%d%d" */
static void specs(const char *s, char *out, size_t cap)
{
    size_t o = 0;
    for (; *s && o + 3 < cap; s++) {
        if (*s != '%') continue;
        out[o++] = '%';
        s++;
        if (*s == '%') { o--; continue; }
        while (*s && !strchr("dsuc", *s)) s++;
        out[o++] = *s;
        if (!*s) break;
    }
    out[o] = 0;
}

void test_i18n(void)
{
    test_group("ui texts");
    ROW_INT("text count", TC_T_COUNT, TC_T_COUNT);
    int empty = 0, dash = 0, bad = 0, same = 0, spec_diff = 0, dup = 0;
    /* texts that are the same in both languages on purpose */
    static const char *same_ok[] = { "title", "sec_morse", "gnd_icao", "hex_text", "alp_start", "hex_start", "sp_alphabet", "tap_send" };
    (void)same_ok;
    for (int i = 0; i < TC_T_COUNT; i++) {
        const tc_text_row_t *r = &tc_text_rows[i];
        if (!r->key || !r->key[0] || !r->en[0] || !r->de[0]) empty++;
        if (strstr(r->en, "\xE2\x80\x94") || strstr(r->de, "\xE2\x80\x94")) dash++;
        if (tc_utf8_count(r->en) == (size_t)-1 || tc_utf8_count(r->de) == (size_t)-1) bad++;
        char a[16], b[16];
        specs(r->en, a, sizeof a);
        specs(r->de, b, sizeof b);
        if (strcmp(a, b) != 0) spec_diff++;
        if (strcmp(r->en, r->de) == 0) same++;
        for (int j = i + 1; j < TC_T_COUNT; j++) if (strcmp(r->key, tc_text_rows[j].key) == 0) dup++;
        if (strcmp(tc_tr(TC_LANG_EN, (tc_text_id_t)i), r->en) != 0) bad++;
        if (strcmp(tc_tr(TC_LANG_DE, (tc_text_id_t)i), r->de) != 0) bad++;
    }
    ROW_INT("no text is empty, every key is set", 0, empty);
    ROW_INT("no em dash in any text", 0, dash);
    ROW_INT("every text is valid UTF-8, lookups return the table rows", 0, bad);
    ROW_INT("English and German have the same % conversions in every text", 0, spec_diff);
    ROW_INT("no duplicate keys", 0, dup);
    ROW_LE("texts identical in both languages (names and loan words)", 16, same);
    ROW_STR("title", "Tradecraft", tc_tr(TC_LANG_EN, TC_T_TITLE));
    ROW_STR("status 1 (English)", "Offline ready", tc_tr(TC_LANG_EN, TC_T_STATUS_1));
    ROW_STR("status 2 (English)", "Works without network", tc_tr(TC_LANG_EN, TC_T_STATUS_2));
    ROW_STR("status 1 (German)", "Offline bereit", tc_tr(TC_LANG_DE, TC_T_STATUS_1));
    ROW_STR("out of range id", "", tc_tr(TC_LANG_EN, (tc_text_id_t)TC_T_COUNT));

    /* the labels of the 15 phrase buttons, typed by hand: each says what the phrase says */
    static const struct { tc_text_id_t id; const char *en, *de; } chip[] = {
        { TC_T_PH_HELP, "Help", "Hilfe" }, { TC_T_PH_DOCTOR, "Doctor", "Arzt" },
        { TC_T_PH_AMBULANCE, "Ambulance", "Krankenwagen" }, { TC_T_PH_POLICE, "Police", "Polizei" },
        { TC_T_PH_FIRE, "Fire", "Feuer" }, { TC_T_PH_HOSPITAL, "Hospital", "Krankenhaus" },
        { TC_T_PH_LOST, "I'm lost", "Ich bin verirrt" }, { TC_T_PH_HURT, "I'm hurt", "Ich bin verletzt" },
        { TC_T_PH_ALLERGIC, "Allergy", "Allergie" }, { TC_T_PH_MEDICINE, "Medicine", "Medikamente" },
        { TC_T_PH_WATER, "Water", "Wasser" }, { TC_T_PH_DANGER, "Danger", "Gefahr" },
        { TC_T_PH_SOMEONE, "Call someone", "Bitte anrufen" },
        { TC_T_PH_UNDERSTAND, "I don't understand", "Ich verstehe nicht" }, { TC_T_PH_THANKS, "Thanks", "Danke" },
    };
    for (size_t i = 0; i < sizeof chip / sizeof chip[0]; i++) {
        char name[64];
        snprintf(name, sizeof name, "phrase button %zu (English)", i + 1);
        ROW_STR(name, chip[i].en, tc_tr(TC_LANG_EN, chip[i].id));
        snprintf(name, sizeof name, "phrase button %zu (German)", i + 1);
        ROW_STR(name, chip[i].de, tc_tr(TC_LANG_DE, chip[i].id));
    }
}
