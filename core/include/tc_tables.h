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

/* ---- flag semaphore (angles as in the body signals: clockwise from up, as the
 * receiver sees the signaller; arm_l is the arm on the left of the picture) ---- */
typedef struct { char letter; int16_t arm_l, arm_r; char digit; /* 0: none */ } tc_sema_t;
extern const tc_sema_t tc_sema[];            /* A..Z in order */
extern const size_t tc_sema_count;
typedef struct { const char *id; int16_t arm_l, arm_r; } tc_sema_special_t;
extern const tc_sema_special_t tc_sema_specials[];     /* rest, letters shift, numerals shift, annul */
extern const size_t tc_sema_special_count;

/* ---- International Code of Signals, single-letter flags ------------------------
 * design: primitives in a box 300 x 200 (y down, hoist left); the first one is the background.
 * A swallow-tailed flag (A, B) has its notch cut out at the fly end. */
typedef enum { TC_PRIM_RECT = 0, TC_PRIM_TRI, TC_PRIM_CIRCLE, TC_PRIM_POLY } tc_prim_kind_t;
typedef enum { TC_COL_RED = 0, TC_COL_BLUE, TC_COL_YELLOW, TC_COL_WHITE, TC_COL_BLACK } tc_flag_col_t;
typedef struct { uint8_t kind, colour, n; int16_t v[12]; } tc_prim_t;   /* n values used in v */
typedef struct {
    char letter;
    const char *name;
    const char *en, *de, *alt_en, *alt_de;   /* meaning; NULL where there is none */
    uint8_t swallowtail;
    uint8_t n_prims;
    const tc_prim_t *prims;
    uint8_t sources;                         /* sources that confirm the design */
} tc_flag_t;
extern const tc_flag_t tc_flags[];           /* A..Z */
extern const size_t tc_flag_count;

#ifdef __cplusplus
}
#endif
#endif /* TC_TABLES_H */
