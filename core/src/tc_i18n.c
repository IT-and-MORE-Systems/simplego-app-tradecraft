/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_i18n.h"

const char *tc_tr(tc_lang_t lang, tc_text_id_t id)
{
    if ((unsigned)id >= TC_T_COUNT) return "";
    return lang == TC_LANG_DE ? tc_text_rows[id].de : tc_text_rows[id].en;
}

const char *tc_text_key(tc_text_id_t id)
{
    if ((unsigned)id >= TC_T_COUNT) return "";
    return (unsigned)id < TC_T_COUNT ? tc_text_rows[id].key : "";
}
