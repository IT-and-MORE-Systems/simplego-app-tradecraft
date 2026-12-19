/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_utf8.h"

#include <string.h>

tc_u8_err_t tc_utf8_next(const char *s, size_t len, size_t *pos, uint32_t *cp)
{
    size_t i = *pos;
    if (i >= len) return TC_U8_END;
    unsigned char c = (unsigned char)s[i];
    uint32_t v;
    size_t n;
    if (c < 0x80) { *cp = c; *pos = i + 1; return TC_U8_OK; }
    if ((c & 0xE0) == 0xC0)      { v = c & 0x1Fu; n = 2; }
    else if ((c & 0xF0) == 0xE0) { v = c & 0x0Fu; n = 3; }
    else if ((c & 0xF8) == 0xF0) { v = c & 0x07u; n = 4; }
    else return TC_U8_BAD_LEAD;
    for (size_t k = 1; k < n; k++) {
        if (i + k >= len) return TC_U8_TRUNCATED;
        unsigned char d = (unsigned char)s[i + k];
        if ((d & 0xC0) != 0x80) return TC_U8_BAD_CONT;
        v = (v << 6) | (d & 0x3Fu);
    }
    if ((n == 2 && v < 0x80u) || (n == 3 && v < 0x800u) || (n == 4 && v < 0x10000u))
        return TC_U8_OVERLONG;
    if (v >= 0xD800u && v <= 0xDFFFu) return TC_U8_SURROGATE;
    if (v > 0x10FFFFu) return TC_U8_RANGE;
    *pos = i + n;
    *cp = v;
    return TC_U8_OK;
}

size_t tc_utf8_encode(uint32_t cp, char *out)
{
    if (cp < 0x80u) { out[0] = (char)cp; return 1; }
    if (cp < 0x800u) {
        out[0] = (char)(0xC0u | (cp >> 6));
        out[1] = (char)(0x80u | (cp & 0x3Fu));
        return 2;
    }
    if (cp >= 0xD800u && cp <= 0xDFFFu) return 0;
    if (cp < 0x10000u) {
        out[0] = (char)(0xE0u | (cp >> 12));
        out[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        out[2] = (char)(0x80u | (cp & 0x3Fu));
        return 3;
    }
    if (cp > 0x10FFFFu) return 0;
    out[0] = (char)(0xF0u | (cp >> 18));
    out[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
    out[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
    out[3] = (char)(0x80u | (cp & 0x3Fu));
    return 4;
}

size_t tc_utf8_count(const char *s)
{
    size_t len = strlen(s), pos = 0, n = 0;
    uint32_t cp;
    while (pos < len) {
        if (tc_utf8_next(s, len, &pos, &cp) != TC_U8_OK) return (size_t)-1;
        n++;
    }
    return n;
}
