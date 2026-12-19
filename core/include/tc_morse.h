/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Morse: the ITU-R M.1677-1 table (generated from data/morse.json), text to
 * a signal sequence, the reverse lookup, the practice modes. Timing in units
 * as in the ITU text: dot 1, dash 3, gap in a character 1, between letters 3,
 * between words 7. The same rules as SOS Light.
 */
#ifndef TC_MORSE_H
#define TC_MORSE_H

#include "tc_seq.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TC_MORSE_DOT_UNITS     1
#define TC_MORSE_DASH_UNITS    3
#define TC_MORSE_GAP_MARK      1
#define TC_MORSE_GAP_LETTER    3
#define TC_MORSE_GAP_WORD      7
#define TC_MORSE_REPEAT_UNITS  14
#define TC_MORSE_TEXT_MAX      64

typedef enum {
    TC_MORSE_OK = 0, TC_MORSE_EMPTY, TC_MORSE_TOO_LONG,
    TC_MORSE_BAD_CHAR, TC_MORSE_BAD_UTF8
} tc_morse_status_t;

typedef struct {
    tc_morse_status_t status;
    size_t offset;
    uint32_t cp;
    size_t chars;
} tc_morse_check_t;

/* ".-" text of a code point (letters in either case), NULL without a code. */
const char *tc_morse_lookup(uint32_t cp);
/* The character of a pattern ".-"; 0 if it is not in the table. X wins over
 * the multiplication sign (same signal); E acute is returned as U+00C9. */
uint32_t tc_morse_reverse(const char *pattern);
size_t tc_morse_table_size(void);

tc_morse_check_t tc_morse_check(const char *utf8);
tc_morse_status_t tc_morse_build(tc_seq_t *q, const char *utf8, bool repeat);

/* ---- practice ------------------------------------------------------------- */

/* The characters practised: A..Z and 0..9 (36). */
#define TC_MORSE_PRACTICE_COUNT 36
uint32_t tc_morse_practice_char(unsigned i);

typedef struct { uint32_t s; } tc_rng_t;
void tc_rng_seed(tc_rng_t *r, uint32_t seed);
uint32_t tc_rng_next(tc_rng_t *r);

/* A quiz question: the target and four choices (one is the target, at a
 * random place, all different). */
typedef struct { uint32_t target; uint32_t choice[4]; uint8_t correct; } tc_morse_q_t;
void tc_morse_quiz(tc_rng_t *r, tc_morse_q_t *q);

/* Keying. The user presses and releases a key; the classifier turns the
 * presses into dots and dashes with the ITU rule: a press shorter than two
 * units is a dot, otherwise a dash; the letter ends after three units
 * without a press. */
#define TC_KEY_MAX 8
#define TC_KEY_UNIT_MIN_MS 80u
#define TC_KEY_UNIT_MAX_MS 600u
#define TC_KEY_UNIT_DEFAULT_MS 240u

typedef struct {
    tc_now_fn now;
    void *ctx;
    uint32_t unit_ms;
    char pattern[TC_KEY_MAX + 1];
    uint8_t n;
    bool down;
    bool overflow;
    uint32_t t_down, t_up;
} tc_key_t;

typedef struct {
    bool complete;           /* the pause after the last press is over   */
    char pattern[TC_KEY_MAX + 1];
    uint32_t cp;             /* the character if complete and valid, else 0 */
    bool overflow;           /* more signals than any character has      */
} tc_keyview_t;

void tc_key_init(tc_key_t *k, tc_now_fn now, void *ctx, uint32_t unit_ms);
void tc_key_clear(tc_key_t *k);
void tc_key_press(tc_key_t *k);
void tc_key_release(tc_key_t *k);
tc_keyview_t tc_key_poll(tc_key_t *k);

#ifdef __cplusplus
}
#endif
#endif /* TC_MORSE_H */
