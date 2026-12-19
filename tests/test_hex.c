/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * UTF-8 reader, hex board encode and decode, round trips, invalid input.
 */
#include "tests.h"
#include "test_util.h"
#include "tc_hex.h"
#include "tc_utf8.h"

#include <stdlib.h>
#include <string.h>

static void hexstr(const uint8_t *nib, size_t n, char *out)
{
    for (size_t i = 0; i < n; i++) out[i] = tc_hex_char(nib[i]);
    out[n] = 0;
}

static void from_hexstr(const char *h, uint8_t *nib, size_t *n)
{
    *n = strlen(h);
    for (size_t i = 0; i < *n; i++) nib[i] = (uint8_t)tc_hex_value(h[i]);
}

static void roundtrip(const char *label, const char *text, const char *want_hex)
{
    uint8_t nib[TC_HEX_MAX_NIBBLES];
    size_t n = 0;
    char name[96], hx[TC_HEX_MAX_NIBBLES + 1], back[TC_HEX_TEXT_CAP];
    tc_hex_status_t st = tc_hex_encode(text, nib, sizeof nib, &n);
    snprintf(name, sizeof name, "%s: encode status", label);
    ROW_INT(name, TC_HEX_OK, st);
    hexstr(nib, n, hx);
    snprintf(name, sizeof name, "%s: UTF-8 bytes as hex", label);
    ROW_STR(name, want_hex, hx);
    tc_hex_decode_t d = tc_hex_decode(nib, n, back, sizeof back);
    snprintf(name, sizeof name, "%s: decode returns the text", label);
    ROW_STR(name, text, back);
    snprintf(name, sizeof name, "%s: decode finds nothing invalid", label);
    ROW_INT(name, 0, d.bad_bytes + (d.odd ? 1 : 0) + (d.status != TC_HEX_OK ? 1 : 0));
}

void test_utf8(void)
{
    test_group("utf-8 reader");
    struct { const char *label; const char *s; size_t len; tc_u8_err_t want; } bad[] = {
        {"lone continuation byte 0x80", "\x80", 1, TC_U8_BAD_LEAD},
        {"0xFF is never valid", "\xFF", 1, TC_U8_BAD_LEAD},
        {"0xF8 start (5 byte form)", "\xF8\x88\x80\x80\x80", 5, TC_U8_BAD_LEAD},
        {"truncated 2 byte form", "\xC3", 1, TC_U8_TRUNCATED},
        {"truncated 4 byte form", "\xF0\x9F\x98", 3, TC_U8_TRUNCATED},
        {"continuation missing", "\xE2\x28\xA1", 3, TC_U8_BAD_CONT},
        {"overlong NUL C0 80", "\xC0\x80", 2, TC_U8_OVERLONG},
        {"overlong slash E0 80 AF", "\xE0\x80\xAF", 3, TC_U8_OVERLONG},
        {"overlong F0 80 80 80", "\xF0\x80\x80\x80", 4, TC_U8_OVERLONG},
        {"surrogate U+D800", "\xED\xA0\x80", 3, TC_U8_SURROGATE},
        {"surrogate U+DFFF", "\xED\xBF\xBF", 3, TC_U8_SURROGATE},
        {"above U+10FFFF (F4 90 80 80)", "\xF4\x90\x80\x80", 4, TC_U8_RANGE},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        size_t pos = 0;
        uint32_t cp = 0x1234;
        tc_u8_err_t e = tc_utf8_next(bad[i].s, bad[i].len, &pos, &cp);
        ROW_INT(bad[i].label, bad[i].want, e);
        CHECK(pos == 0 && cp == 0x1234);       /* unchanged on error */
    }
    struct { uint32_t cp; const char *enc; } good[] = {
        {0x41, "A"}, {0x7F, "\x7F"}, {0xE4, "\xC3\xA4"}, {0x7FF, "\xDF\xBF"},
        {0x20AC, "\xE2\x82\xAC"}, {0xFFFF, "\xEF\xBF\xBF"},
        {0x1F600, "\xF0\x9F\x98\x80"}, {0x10FFFF, "\xF4\x8F\xBF\xBF"},
    };
    for (size_t i = 0; i < sizeof good / sizeof good[0]; i++) {
        char buf[8] = {0};
        size_t l = tc_utf8_encode(good[i].cp, buf);
        char name[48];
        snprintf(name, sizeof name, "encode U+%04X", (unsigned)good[i].cp);
        ROW_INT(name, strlen(good[i].enc), l);
        CHECK(memcmp(buf, good[i].enc, l) == 0);
        size_t pos = 0; uint32_t cp = 0;
        snprintf(name, sizeof name, "decode U+%04X", (unsigned)good[i].cp);
        ROW_INT(name, TC_U8_OK, tc_utf8_next(good[i].enc, strlen(good[i].enc), &pos, &cp));
        CHECK(cp == good[i].cp && pos == strlen(good[i].enc));
    }
    char buf[8];
    ROW_INT("encode refuses a surrogate", 0, tc_utf8_encode(0xD800, buf));
    ROW_INT("encode refuses U+110000", 0, tc_utf8_encode(0x110000, buf));
    ROW_INT("count of a valid text of 4 characters", 4, tc_utf8_count("a\xC3\xA4\xE2\x82\xAC\xF0\x9F\x98\x80"));
    ROW_BOOL("count of an invalid text is the error value", true, tc_utf8_count("a\xFF") == (size_t)-1);
}

void test_hex(void)
{
    test_group("hex board");
    ROW_INT("hex char of 0", '0', tc_hex_char(0));
    ROW_INT("hex char of 9", '9', tc_hex_char(9));
    ROW_INT("hex char of 10", 'A', tc_hex_char(10));
    ROW_INT("hex char of 15", 'F', tc_hex_char(15));
    ROW_INT("hex char of 16 (none)", 0, tc_hex_char(16));
    for (int v = 0; v < 16; v++) {
        char name[48];
        snprintf(name, sizeof name, "value of '%c' and '%c'", tc_hex_char((unsigned)v),
                 "0123456789abcdef"[v]);
        ROW_INT(name, v, tc_hex_value(tc_hex_char((unsigned)v)) + (tc_hex_value("0123456789abcdef"[v]) - v));
    }
    ROW_INT("value of 'G' (none)", -1, tc_hex_value('G'));

    roundtrip("ASCII letter A", "A", "41");
    roundtrip("ASCII word Hello", "Hello", "48656C6C6F");
    roundtrip("ASCII with space and digits", "SOS 112", "534F5320313132");
    roundtrip("ASCII control bytes", "\x01\x7F", "017F");
    roundtrip("umlauts", "\xC3\xA4\xC3\xB6\xC3\xBC\xC3\x9F", "C3A4C3B6C3BCC39F");
    roundtrip("capital umlaut", "\xC3\x84", "C384");
    roundtrip("euro sign", "\xE2\x82\xAC", "E282AC");
    roundtrip("emoji U+1F600", "\xF0\x9F\x98\x80", "F09F9880");
    roundtrip("emoji U+1F198 (SOS)", "\xF0\x9F\x86\x98", "F09F8698");
    roundtrip("mixed text", "Hi \xC3\xA4 \xE2\x82\xAC \xF0\x9F\x98\x80!", "486920C3A420E282AC20F09F988021");

    /* every single byte 00..FF pair */
    int bad = 0;
    for (unsigned v = 0; v < 256; v++) {
        uint8_t nib[2] = { (uint8_t)(v >> 4), (uint8_t)(v & 15) };
        char out[TC_HEX_TEXT_CAP];
        tc_hex_decode_t d = tc_hex_decode(nib, 2, out, sizeof out);
        bool ascii = v < 0x80;
        if (ascii != (d.bad_bytes == 0)) bad++;
        if (ascii && (unsigned char)out[0] != v) bad++;
        if (!ascii && memcmp(out, TC_HEX_MARKER, 4) != 0) bad++;
    }
    ROW_INT("each of 256 single bytes: only 00..7F are text, 80..FF are marked", 0, bad);

    /* invalid input: text */
    uint8_t nib[TC_HEX_MAX_NIBBLES];
    size_t n;
    ROW_INT("encode: empty text", TC_HEX_EMPTY, tc_hex_encode("", nib, sizeof nib, &n));
    ROW_INT("encode: NULL text", TC_HEX_EMPTY, tc_hex_encode(NULL, nib, sizeof nib, &n));
    ROW_INT("encode: truncated UTF-8", TC_HEX_BAD_UTF8, tc_hex_encode("ab\xC3", nib, sizeof nib, &n));
    ROW_INT("encode: overlong UTF-8", TC_HEX_BAD_UTF8, tc_hex_encode("\xC0\x80", nib, sizeof nib, &n));
    ROW_INT("encode: surrogate", TC_HEX_BAD_UTF8, tc_hex_encode("\xED\xA0\x80", nib, sizeof nib, &n));
    ROW_INT("encode: lone continuation", TC_HEX_BAD_UTF8, tc_hex_encode("\x80", nib, sizeof nib, &n));
    char t64[65], t65[66];
    memset(t64, 'x', 64); t64[64] = 0;
    memset(t65, 'x', 65); t65[65] = 0;
    ROW_INT("encode: 64 bytes is the limit", TC_HEX_OK, tc_hex_encode(t64, nib, sizeof nib, &n));
    ROW_INT("encode: 64 bytes gives 128 characters", 128, n);
    ROW_INT("encode: 65 bytes is too long", TC_HEX_TOO_LONG, tc_hex_encode(t65, nib, sizeof nib, &n));
    ROW_INT("encode: 32 emoji (128 bytes) too long", TC_HEX_TOO_LONG,
            tc_hex_encode("\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80", nib, sizeof nib, &n));
    ROW_INT("encode: 16 emoji (64 bytes) fit", TC_HEX_OK,
            tc_hex_encode("\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80", nib, sizeof nib, &n));

    /* invalid input: received characters, shown honestly */
    char out[TC_HEX_TEXT_CAP];
    tc_hex_decode_t d;
    ROW_INT("decode: nothing received", TC_HEX_EMPTY, tc_hex_decode(nib, 0, out, sizeof out).status);
    nib[0] = 16;
    ROW_INT("decode: value 16 is no hex character", TC_HEX_BAD_NIBBLE, tc_hex_decode(nib, 1, out, sizeof out).status);

    struct { const char *label; const char *hex; size_t bad; bool odd; const char *want; } c[] = {
        {"truncated 2 byte form C3 at the end", "41C3", 1, false, "A" TC_HEX_MARKER},
        {"C3 28: bad lead then '('", "C328", 1, false, TC_HEX_MARKER "("},
        {"lone continuation 80", "80", 1, false, TC_HEX_MARKER},
        {"overlong C0 80 is two marks", "C080", 2, false, TC_HEX_MARKER TC_HEX_MARKER},
        {"surrogate ED A0 80 is three marks", "EDA080", 3, false, TC_HEX_MARKER TC_HEX_MARKER TC_HEX_MARKER},
        {"truncated emoji F0 9F 98", "F09F98", 3, false, TC_HEX_MARKER TC_HEX_MARKER TC_HEX_MARKER},
        {"valid text after bad bytes is kept", "FF4142", 1, false, TC_HEX_MARKER "AB"},
        {"odd count: last character has no pair", "414", 0, true, "A"},
        {"odd count with a bad byte", "41FF4", 1, true, "A" TC_HEX_MARKER},
        {"a single character alone", "4", 0, true, ""},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        size_t m;
        from_hexstr(c[i].hex, nib, &m);
        d = tc_hex_decode(nib, m, out, sizeof out);
        char name[96];
        snprintf(name, sizeof name, "decode %s: text", c[i].label);
        ROW_STR(name, c[i].want, out);
        snprintf(name, sizeof name, "decode %s: invalid bytes counted", c[i].label);
        ROW_INT(name, c[i].bad, d.bad_bytes);
        snprintf(name, sizeof name, "decode %s: odd flag", c[i].label);
        ROW_BOOL(name, c[i].odd, d.odd);
    }
    from_hexstr("41FF42", nib, &n);
    d = tc_hex_decode(nib, n, out, sizeof out);
    ROW_INT("first bad byte offset", 1, d.first_bad);
    /* the longest possible received list fits the output buffer */
    for (size_t i = 0; i < TC_HEX_MAX_NIBBLES; i++) nib[i] = 15;
    d = tc_hex_decode(nib, TC_HEX_MAX_NIBBLES, out, sizeof out);
    ROW_INT("64 bad bytes: 64 markers", 64, d.bad_bytes);
    ROW_INT("64 bad bytes: text length", 64 * 3, strlen(out));
}
