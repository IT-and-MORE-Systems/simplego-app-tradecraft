/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Hex board: the 16 hex characters 0..F stand on a ring. Text is sent as its
 * UTF-8 bytes, every byte as two characters, high half first (so "A" = 0x41
 * is 4 then 1). Sending lights one character at a time; receiving collects
 * the characters the user saw and decodes them. This convention is the App's
 * own (there is no standard for it); docs/SOURCES.md says so.
 *
 * Framing on the ring (so a watcher knows where a message starts and ends):
 *   START  all 16 characters light together, once, then a long pause
 *   BYTES  one character after the other, a short extra pause after every
 *          second character (the end of a byte)
 *   END    all 16 light together twice
 */
#ifndef TC_HEX_H
#define TC_HEX_H

#include "tc_common.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TC_HEX_MAX_BYTES    64
#define TC_HEX_MAX_NIBBLES  (TC_HEX_MAX_BYTES * 2)
/* worst case of the decoded text: every byte replaced by a 3 byte marker */
#define TC_HEX_TEXT_CAP     (TC_HEX_MAX_BYTES * 3 + 1)

typedef enum {
    TC_HEX_OK = 0,
    TC_HEX_EMPTY,
    TC_HEX_TOO_LONG,        /* more than TC_HEX_MAX_BYTES bytes          */
    TC_HEX_BAD_UTF8,        /* the text itself is not valid UTF-8        */
    TC_HEX_BAD_NIBBLE       /* a value above 15 in the received list     */
} tc_hex_status_t;

/* Hex character of a value 0..15 ('0'..'9','A'..'F'), 0 if out of range. */
char tc_hex_char(unsigned v);
/* Value of a hex character, upper or lower case, or -1. */
int tc_hex_value(char c);

/* Text to the list of characters (values 0..15). *n gets the count. */
tc_hex_status_t tc_hex_encode(const char *utf8, uint8_t *nib, size_t cap, size_t *n);

typedef struct {
    tc_hex_status_t status;  /* OK, EMPTY, TOO_LONG, BAD_NIBBLE             */
    bool   odd;              /* an odd count: the last character has no pair */
    size_t bytes;            /* complete bytes read                          */
    size_t chars;            /* characters of text produced (markers count)  */
    size_t bad_bytes;        /* bytes that are not valid UTF-8               */
    size_t first_bad;        /* offset of the first of them (if any)         */
} tc_hex_decode_t;

#define TC_HEX_MARKER "\xEF\xBF\xBD"   /* U+FFFD, shown in place of a bad byte */

/* Decode received characters. Every byte that is not part of valid UTF-8 is
 * written as U+FFFD and counted: nothing is hidden or repaired. out must hold
 * TC_HEX_TEXT_CAP bytes; the result is always terminated. */
tc_hex_decode_t tc_hex_decode(const uint8_t *nib, size_t n, char *out, size_t cap);

/* ---- sender --------------------------------------------------------------- */

#define TC_HEX_PERIOD_MIN_MS   450u     /* hard limit: 2.22 characters / s   */
#define TC_HEX_PERIOD_MAX_MS   3000u
#define TC_HEX_PERIOD_DEFAULT  1000u
#define TC_HEX_ON_PERCENT      60u      /* lit for 60 % of a slot            */

typedef enum {
    TC_HEXV_IDLE = 0,
    TC_HEXV_START,           /* all lit marker (or its pause)               */
    TC_HEXV_NIBBLE,
    TC_HEXV_END,
    TC_HEXV_LOOP_PAUSE,
    TC_HEXV_DONE
} tc_hexv_kind_t;

typedef struct {
    tc_hexv_kind_t kind;
    bool     lit;            /* something is lit now                        */
    bool     all;            /* all 16 lit (START and END)                  */
    int8_t   nibble;         /* the lit value 0..15, or -1                  */
    int8_t   shown;          /* the value of the current slot even while the
                                light is off (-1 outside NIBBLE)            */
    uint16_t index;          /* position in the list of characters          */
    uint16_t total;          /* characters in the message                   */
    uint16_t byte_index;     /* which byte (0 based)                        */
    uint16_t pass;           /* finished passes when looping                */
} tc_hexview_t;

typedef struct {
    uint8_t  nib[TC_HEX_MAX_NIBBLES];
    size_t   n;
    uint32_t period;
    bool     loop;
    bool     running;
    bool     done;
    uint32_t start;
    tc_now_fn now;
    void    *ctx;
} tc_hexplay_t;

void tc_hexplay_init(tc_hexplay_t *p, tc_now_fn now, void *ctx);
/* The period is clamped to TC_HEX_PERIOD_MIN_MS..MAX. Returns the status of
 * the text; nothing starts unless it is TC_HEX_OK. */
tc_hex_status_t tc_hexplay_start(tc_hexplay_t *p, const char *utf8,
                                 uint32_t period_ms, bool loop);
void tc_hexplay_stop(tc_hexplay_t *p);
tc_hexview_t tc_hexplay_poll(tc_hexplay_t *p);
/* Length of one pass in ms (START to the end of END), without loop pause. */
uint32_t tc_hexplay_pass_ms(const tc_hexplay_t *p);

#ifdef __cplusplus
}
#endif
#endif /* TC_HEX_H */
