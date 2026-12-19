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

/* ---- ICAO spelling alphabet and digits (ICAO Annex 10 Vol II 5.2.1) --------- */
typedef struct { char letter; const char *word; const char *pron; } tc_spell_t;
extern const tc_spell_t tc_spell_letters[];
extern const size_t tc_spell_letter_count;
typedef struct { char digit; const char *word; const char *pron; } tc_digit_t;
extern const tc_digit_t tc_spell_digits[];
extern const size_t tc_spell_digit_count;

/* ---- radio procedure words -------------------------------------------------- */
typedef enum { TC_WORD_ICAO = 0, TC_WORD_ITU, TC_WORD_COMMON, TC_WORD_AVOID } tc_word_kind_t;
typedef struct { const char *word; tc_word_kind_t kind; const char *en, *de; } tc_radio_word_t;
extern const tc_radio_word_t tc_radio_words[];
extern const size_t tc_radio_word_count;

/* ---- ground-to-air symbols ----------------------------------------------------
 * poly: pairs x,y in 0..100 (y down); a polyline ends with x = -1, the list with x = -2 */
typedef enum { TC_GND_ICAO = 0, TC_GND_FIELD_MANUAL, TC_GND_RESCUERS } tc_gnd_set_t;
typedef struct {
    const char *id;
    tc_gnd_set_t set;
    const char *label_en, *label_de, *en, *de;
    const char *lay_en, *lay_de, *conf_en, *conf_de;      /* ICAO symbols only, else NULL */
    const int8_t *poly;
    uint8_t sources;                                      /* sources that confirm it */
} tc_ground_t;
extern const tc_ground_t tc_ground[];
extern const size_t tc_ground_count;

/* ---- body signals: angles in degrees clockwise from up, as the aircraft sees the
 * person; arm_l is the arm on the left of the picture, arm_r on the right -------- */
typedef struct {
    const char *id;
    const char *label_en, *label_de, *en, *de, *motion_en, *motion_de;
    int16_t arm_l, arm_r;
} tc_body_t;
extern const tc_body_t tc_body[];
extern const size_t tc_body_count;
typedef struct { const char *id; const char *en, *de; } tc_aircraft_reply_t;
extern const tc_aircraft_reply_t tc_aircraft_replies[];
extern const size_t tc_aircraft_reply_count;

#ifdef __cplusplus
}
#endif
#endif /* TC_TABLES_H */
