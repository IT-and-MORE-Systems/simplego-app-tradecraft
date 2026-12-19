/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Strict UTF-8 reading and writing (RFC 3629): overlong forms, surrogates,
 * values above U+10FFFF, stray continuation bytes and truncated sequences
 * are errors, never silently repaired.
 */
#ifndef TC_UTF8_H
#define TC_UTF8_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TC_U8_OK = 0,
    TC_U8_END,           /* nothing left to read                          */
    TC_U8_BAD_LEAD,      /* a continuation byte or 0xF8..0xFF as a start  */
    TC_U8_TRUNCATED,     /* the sequence ends before its last byte        */
    TC_U8_BAD_CONT,      /* a byte that is not 10xxxxxx inside a sequence */
    TC_U8_OVERLONG,      /* encodes a value in more bytes than needed     */
    TC_U8_SURROGATE,     /* U+D800..U+DFFF                                */
    TC_U8_RANGE          /* above U+10FFFF                                */
} tc_u8_err_t;

/* Read one character at s[*pos]. On TC_U8_OK, *pos advances past it and *cp
 * is set. On every other result *pos and *cp are unchanged. */
tc_u8_err_t tc_utf8_next(const char *s, size_t len, size_t *pos, uint32_t *cp);

/* Write cp as UTF-8 (at most 4 bytes, no terminator). Returns the length, or
 * 0 for a surrogate or a value above U+10FFFF. */
size_t tc_utf8_encode(uint32_t cp, char *out);

/* Number of characters, or (size_t)-1 if the text is not valid UTF-8. */
size_t tc_utf8_count(const char *s);

#ifdef __cplusplus
}
#endif
#endif /* TC_UTF8_H */
