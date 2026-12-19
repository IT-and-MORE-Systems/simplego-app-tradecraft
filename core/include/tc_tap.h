/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Tap code: the classic 5x5 square, 25 letters, C and K share one cell
 * (a K is sent as C; a received C may be a K and the App says so).
 *
 *        1 2 3 4 5
 *      1 A B C D E        A letter is two groups of taps: first the row,
 *      2 F G H I J        then the column. "H" is row 2, column 3:
 *      3 L M N O P        tap tap, pause, tap tap tap.
 *      4 Q R S T U
 *      5 V W X Y Z
 *
 * Pause rules of this App (the code itself fixes only "two groups of taps");
 * all in units of TC_UNIT_MS = 200 ms:
 *   tap 1 unit, gap between taps of a group 1, between the row group and the
 *   column group 3, between letters 7, between words 14.
 */
#ifndef TC_TAP_H
#define TC_TAP_H

#include "tc_seq.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TC_TAP_MAX_CHARS   64
#define TC_TAP_GAP_TAP     1
#define TC_TAP_GAP_GROUP   3
#define TC_TAP_GAP_LETTER  7
#define TC_TAP_GAP_WORD    14

typedef enum {
    TC_TAP_OK = 0,
    TC_TAP_EMPTY,
    TC_TAP_TOO_LONG,
    TC_TAP_BAD_CHAR,        /* not a letter A..Z / a..z (digits, umlauts, ...) */
    TC_TAP_BAD_UTF8
} tc_tap_status_t;

typedef struct {
    tc_tap_status_t status;
    size_t   offset;        /* byte offset of the offending character */
    uint32_t cp;
    size_t   chars;
} tc_tap_check_t;

typedef struct {
    uint8_t  row[TC_TAP_MAX_CHARS];     /* 1..5, 0 for a word break          */
    uint8_t  col[TC_TAP_MAX_CHARS];     /* 1..5, 0 for a word break          */
    uint8_t  is_k[TC_TAP_MAX_CHARS];    /* the letter typed was a K          */
    uint8_t  n;                         /* entries, word breaks included     */
} tc_tapcode_t;

/* Letter of a cell (row, col in 1..5): 'A'..'Z' without 'K', or 0. */
char tc_tap_letter(unsigned row, unsigned col);
/* Cell of a letter (either case): false for non-letters. K gives C's cell. */
bool tc_tap_cell(uint32_t cp, uint8_t *row, uint8_t *col);

tc_tap_check_t tc_tap_check(const char *utf8);
/* Text to pairs. Runs of spaces become one word break; spaces at the ends
 * are ignored. code is valid only on TC_TAP_OK. */
tc_tap_status_t tc_tap_encode(tc_tapcode_t *code, const char *utf8);

typedef struct {
    size_t letters;         /* decoded letters                            */
    size_t ambiguous;       /* how many of them are a C that could be K   */
    bool   bad;             /* a pair outside 1..5                        */
} tc_tap_decode_t;
/* Pairs to text (upper case). A pair with row 0 and col 0 is a word break.
 * out gets a terminated string; a decoded C is written as 'C'. */
tc_tap_decode_t tc_tap_decode(const uint8_t *row, const uint8_t *col, size_t n,
                              char *out, size_t cap);

/* The tap sequence of a code (taps on, gaps off), for the player. */
bool tc_tap_seq_build(tc_seq_t *q, const tc_tapcode_t *code);
/* The tap sequence of one letter/cell alone (the trainer). */
bool tc_tap_seq_cell(tc_seq_t *q, unsigned row, unsigned col);

#ifdef __cplusplus
}
#endif
#endif /* TC_TAP_H */
