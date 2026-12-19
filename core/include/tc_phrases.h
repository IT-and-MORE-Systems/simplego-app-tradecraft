/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Emergency phrases: 15 phrases in 30 languages (generated from
 * data/phrases.json). Every language carries its check status; no language
 * is marked as checked by a native speaker until someone has done so.
 */
#ifndef TC_PHRASES_H
#define TC_PHRASES_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TC_PHRASE_COUNT 15

typedef enum {
    TC_SCRIPT_LATIN = 0, TC_SCRIPT_GREEK, TC_SCRIPT_CYRILLIC, TC_SCRIPT_ARABIC,
    TC_SCRIPT_HEBREW, TC_SCRIPT_HAN, TC_SCRIPT_JAPANESE, TC_SCRIPT_HANGUL,
    TC_SCRIPT_DEVANAGARI, TC_SCRIPT_THAI, TC_SCRIPT_COUNT
} tc_script_t;

typedef struct {
    const char *code;                 /* ISO 639-1 */
    const char *name_en, *name_de, *name_native;
    tc_script_t script;
    bool rtl;
    bool checked;                     /* checked by a native speaker */
    const char *confidence;           /* our own estimate: high, medium, low */
    const char *phrase[TC_PHRASE_COUNT];
    const char *roman[TC_PHRASE_COUNT];   /* romanisation, NULL where none */
} tc_plang_t;

extern const char *const tc_phrase_ids[TC_PHRASE_COUNT];
extern const tc_plang_t tc_plangs[];
extern const size_t tc_plang_total;

size_t tc_phrase_lang_count(void);
const tc_plang_t *tc_phrase_lang(size_t index);
/* index of a language code, or (size_t)-1 */
size_t tc_phrase_lang_find(const char *code);
const char *tc_script_name(tc_script_t s);

#ifdef __cplusplus
}
#endif
#endif /* TC_PHRASES_H */
