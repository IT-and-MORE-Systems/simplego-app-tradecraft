/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * English and German UI texts (UTF-8). The table is generated from
 * data/ui_texts.json. Table content (phrases, meanings) is separate.
 */
#ifndef TC_I18N_H
#define TC_I18N_H

#include "tc_texts.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { TC_LANG_EN = 0, TC_LANG_DE, TC_LANG_COUNT } tc_lang_t;

typedef struct { const char *key, *en, *de; } tc_text_row_t;
extern const tc_text_row_t tc_text_rows[TC_T_COUNT];

const char *tc_tr(tc_lang_t lang, tc_text_id_t id);
const char *tc_text_key(tc_text_id_t id);

#ifdef __cplusplus
}
#endif
#endif /* TC_I18N_H */
