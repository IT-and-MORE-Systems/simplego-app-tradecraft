/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * The data tables of the App. They are GENERATED from the JSON files in data/ by
 * tools/gen_tables.py into core/src/tc_tables.c (the output is committed).
 * The sources of every table are in docs/SOURCES.md.
 */
#ifndef TC_TABLES_H
#define TC_TABLES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Morse (ITU-R M.1677-1) ------------------------------------------------ */
typedef struct { uint32_t cp; const char *code; } tc_morse_entry_t;
extern const tc_morse_entry_t tc_morse_table[];
extern const size_t tc_morse_count;

#ifdef __cplusplus
}
#endif
#endif /* TC_TABLES_H */
