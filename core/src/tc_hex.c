/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 */
#include "tc_hex.h"

#include <string.h>

#include "tc_utf8.h"

char tc_hex_char(unsigned v)
{
    return v < 16u ? "0123456789ABCDEF"[v] : 0;
}

int tc_hex_value(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

tc_hex_status_t tc_hex_encode(const char *utf8, uint8_t *nib, size_t cap, size_t *n)
{
    size_t len = utf8 ? strlen(utf8) : 0;
    *n = 0;
    size_t pos = 0;
    while (pos < len) {                       /* the text must be valid UTF-8 */
        uint32_t cp;
        if (tc_utf8_next(utf8, len, &pos, &cp) != TC_U8_OK) return TC_HEX_BAD_UTF8;
    }
    if (len == 0) return TC_HEX_EMPTY;
    if (len > TC_HEX_MAX_BYTES || len * 2 > cap) return TC_HEX_TOO_LONG;
    for (size_t i = 0; i < len; i++) {
        unsigned char b = (unsigned char)utf8[i];
        nib[2 * i] = (uint8_t)(b >> 4);
        nib[2 * i + 1] = (uint8_t)(b & 0x0F);
    }
    *n = len * 2;
    return TC_HEX_OK;
}

tc_hex_decode_t tc_hex_decode(const uint8_t *nib, size_t n, char *out, size_t cap)
{
    tc_hex_decode_t r = { TC_HEX_OK, false, 0, 0, 0, 0 };
    uint8_t buf[TC_HEX_MAX_BYTES];
    size_t o = 0;
    if (cap > 0) out[0] = 0;
    if (n == 0) { r.status = TC_HEX_EMPTY; return r; }
    if (n > TC_HEX_MAX_NIBBLES + 1) { r.status = TC_HEX_TOO_LONG; return r; }
    for (size_t i = 0; i < n; i++)
        if (nib[i] > 15u) { r.status = TC_HEX_BAD_NIBBLE; return r; }
    r.odd = (n & 1u) != 0;
    r.bytes = n / 2;
    for (size_t i = 0; i < r.bytes; i++)
        buf[i] = (uint8_t)((nib[2 * i] << 4) | nib[2 * i + 1]);

    size_t pos = 0;
    while (pos < r.bytes) {
        uint32_t cp;
        size_t at = pos;
        char enc[4];
        size_t el;
        if (tc_utf8_next((const char *)buf, r.bytes, &pos, &cp) == TC_U8_OK) {
            el = tc_utf8_encode(cp, enc);
        } else {
            /* each byte of an invalid sequence is its own marker */
            pos = at + 1;
            if (r.bad_bytes == 0) r.first_bad = at;
            r.bad_bytes++;
            memcpy(enc, TC_HEX_MARKER, 3);
            el = 3;
        }
        if (o + el + 1 > cap) { r.status = TC_HEX_TOO_LONG; break; }
        memcpy(out + o, enc, el);
        o += el;
        r.chars++;
    }
    if (cap > 0) out[o] = 0;
    return r;
}

/* ---- sender --------------------------------------------------------------- */

void tc_hexplay_init(tc_hexplay_t *p, tc_now_fn now, void *ctx)
{
    memset(p, 0, sizeof(*p));
    p->now = now;
    p->ctx = ctx;
    p->period = TC_HEX_PERIOD_DEFAULT;
}

tc_hex_status_t tc_hexplay_start(tc_hexplay_t *p, const char *utf8,
                                 uint32_t period_ms, bool loop)
{
    size_t n = 0;
    uint8_t tmp[TC_HEX_MAX_NIBBLES];
    tc_hex_status_t st = tc_hex_encode(utf8, tmp, sizeof tmp, &n);
    if (st != TC_HEX_OK) return st;
    memcpy(p->nib, tmp, n);
    p->n = n;
    if (period_ms < TC_HEX_PERIOD_MIN_MS) period_ms = TC_HEX_PERIOD_MIN_MS;
    if (period_ms > TC_HEX_PERIOD_MAX_MS) period_ms = TC_HEX_PERIOD_MAX_MS;
    p->period = period_ms;
    p->loop = loop;
    p->done = false;
    p->running = true;
    p->start = p->now(p->ctx);
    return TC_HEX_OK;
}

void tc_hexplay_stop(tc_hexplay_t *p)
{
    p->running = false;
    p->done = false;
}

/* one pass: START 2P, each character P (+P/2 after the second of a byte),
 * END 2P. */
uint32_t tc_hexplay_pass_ms(const tc_hexplay_t *p)
{
    uint64_t P = p->period;
    uint64_t t = 2 * P + (uint64_t)p->n * P + (uint64_t)(p->n / 2) * (P / 2) + 2 * P;
    return (uint32_t)t;
}

tc_hexview_t tc_hexplay_poll(tc_hexplay_t *p)
{
    tc_hexview_t v;
    memset(&v, 0, sizeof v);
    v.nibble = -1;
    v.shown = -1;
    v.total = (uint16_t)p->n;
    if (!p->running) { v.kind = p->done ? TC_HEXV_DONE : TC_HEXV_IDLE; return v; }

    uint64_t P = p->period;
    uint64_t on = P * TC_HEX_ON_PERCENT / 100u;
    uint64_t pass = tc_hexplay_pass_ms(p);
    uint64_t t = tc_elapsed(p->now(p->ctx), p->start);
    uint64_t cyc = pass + (p->loop ? 3 * P : 0);
    if (p->loop) {
        v.pass = (uint16_t)(t / cyc);
        t %= cyc;
    } else if (t >= pass) {
        p->running = false;
        p->done = true;
        v.kind = TC_HEXV_DONE;
        v.pass = 1;
        return v;
    }
    if (t >= pass) { v.kind = TC_HEXV_LOOP_PAUSE; return v; }

    if (t < 2 * P) {                               /* START */
        v.kind = TC_HEXV_START;
        v.all = v.lit = (t < on);
        return v;
    }
    t -= 2 * P;
    for (size_t i = 0; i < p->n; i++) {
        uint64_t len = P + ((i & 1u) ? P / 2 : 0);
        if (t < len) {
            v.kind = TC_HEXV_NIBBLE;
            v.index = (uint16_t)i;
            v.byte_index = (uint16_t)(i / 2);
            v.shown = (int8_t)p->nib[i];
            if (t < on) { v.lit = true; v.nibble = (int8_t)p->nib[i]; }
            return v;
        }
        t -= len;
    }
    v.kind = TC_HEXV_END;                          /* two slots of P */
    v.index = (uint16_t)p->n;
    v.byte_index = (uint16_t)(p->n / 2);
    uint64_t in_slot = t % P;
    v.all = v.lit = (in_slot < on);
    return v;
}
