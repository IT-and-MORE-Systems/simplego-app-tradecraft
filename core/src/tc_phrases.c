/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_phrases.h"

#include <string.h>

size_t tc_phrase_lang_count(void) { return tc_plang_total; }

const tc_plang_t *tc_phrase_lang(size_t index)
{
    return index < tc_plang_total ? &tc_plangs[index] : NULL;
}

size_t tc_phrase_lang_find(const char *code)
{
    for (size_t i = 0; i < tc_plang_total; i++)
        if (strcmp(tc_plangs[i].code, code) == 0) return i;
    return (size_t)-1;
}

const char *tc_script_name(tc_script_t s)
{
    static const char *const n[TC_SCRIPT_COUNT] = {
        "Latin", "Greek", "Cyrillic", "Arabic", "Hebrew", "Han", "Japanese",
        "Hangul", "Devanagari", "Thai" };
    return (unsigned)s < TC_SCRIPT_COUNT ? n[s] : "";
}
