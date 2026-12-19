/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * The hex board sender on an injected clock.
 */
#include "tests.h"
#include "test_util.h"
#include "tc_hex.h"

#include <string.h>

static tc_hexview_t at(tc_hexplay_t *p, fake_clock_t *c, uint32_t t)
{
    c->t = t;
    return tc_hexplay_poll(p);
}

void test_hex_player(void)
{
    test_group("hex board sender");
    fake_clock_t clk = { 5000 };
    tc_hexplay_t p;
    tc_hexplay_init(&p, fake_clock_now, &clk);
    ROW_INT("idle before start", TC_HEXV_IDLE, tc_hexplay_poll(&p).kind);

    ROW_INT("empty text does not start", TC_HEX_EMPTY, tc_hexplay_start(&p, "", 1000, false));
    ROW_INT("bad UTF-8 does not start", TC_HEX_BAD_UTF8, tc_hexplay_start(&p, "\xC3", 1000, false));
    ROW_INT("still idle after refused starts", TC_HEXV_IDLE, tc_hexplay_poll(&p).kind);

    /* "Hi" = 48 69 = 4 8 6 9, period 1000 ms:
     * START 0..2000 (lit 0..600), 4: 2000..3000, 8: 3000..4500, 6: 4500..5500,
     * 9: 5500..7000, END 7000..9000 (lit 7000..7600 and 8000..8600) */
    clk.t = 5000;
    ROW_INT("start Hi", TC_HEX_OK, tc_hexplay_start(&p, "Hi", 1000, false));
    ROW_INT("one pass is 9000 ms", 9000, tc_hexplay_pass_ms(&p));
    tc_hexview_t v = at(&p, &clk, 5000 + 0);
    ROW_INT("t=0: START", TC_HEXV_START, v.kind);
    ROW_BOOL("t=0: all lit", true, v.all && v.lit);
    ROW_INT("t=0: no single character lit", -1, v.nibble);
    v = at(&p, &clk, 5000 + 599);  ROW_BOOL("t=599: still lit", true, v.lit);
    v = at(&p, &clk, 5000 + 600);  ROW_BOOL("t=600: off", false, v.lit);
    v = at(&p, &clk, 5000 + 1999); ROW_INT("t=1999: still the START slot", TC_HEXV_START, v.kind);
    const struct { uint32_t t; int nib; bool lit; int idx; int byte; const char *what; } s[] = {
        {2000, 4, true, 0, 0, "first character 4 lights at 2000"},
        {2599, 4, true, 0, 0, "4 still lit at 2599"},
        {2600, 4, false, 0, 0, "4 off at 2600 (shown stays 4)"},
        {2999, 4, false, 0, 0, "4 slot ends at 3000"},
        {3000, 8, true, 1, 0, "second character 8 lights at 3000"},
        {3600, 8, false, 1, 0, "8 off"},
        {4499, 8, false, 1, 0, "extra byte pause: still the slot of 8 at 4499"},
        {4500, 6, true, 2, 1, "third character 6 at 4500 (second byte)"},
        {5500, 9, true, 3, 1, "fourth character 9 at 5500"},
        {6999, 9, false, 3, 1, "9 pause until 7000"},
    };
    for (size_t i = 0; i < sizeof s / sizeof s[0]; i++) {
        v = at(&p, &clk, 5000 + s[i].t);
        char name[96];
        snprintf(name, sizeof name, "t=%u: %s: kind", (unsigned)s[i].t, s[i].what);
        ROW_INT(name, TC_HEXV_NIBBLE, v.kind);
        snprintf(name, sizeof name, "t=%u: %s: shown value", (unsigned)s[i].t, s[i].what);
        ROW_INT(name, s[i].nib, v.shown);
        snprintf(name, sizeof name, "t=%u: %s: lit", (unsigned)s[i].t, s[i].what);
        ROW_BOOL(name, s[i].lit, v.lit);
        snprintf(name, sizeof name, "t=%u: %s: lit character", (unsigned)s[i].t, s[i].what);
        ROW_INT(name, s[i].lit ? s[i].nib : -1, v.nibble);
        ROW_INT("index", s[i].idx, v.index);
        ROW_INT("byte index", s[i].byte, v.byte_index);
    }
    v = at(&p, &clk, 5000 + 7000); ROW_INT("t=7000: END", TC_HEXV_END, v.kind);
    ROW_BOOL("t=7000: all lit (end flash 1)", true, v.all && v.lit);
    v = at(&p, &clk, 5000 + 7700); ROW_BOOL("t=7700: off between the end flashes", false, v.lit);
    v = at(&p, &clk, 5000 + 8000); ROW_BOOL("t=8000: end flash 2 lit", true, v.all && v.lit);
    v = at(&p, &clk, 5000 + 8700); ROW_BOOL("t=8700: off", false, v.lit);
    v = at(&p, &clk, 5000 + 9000); ROW_INT("t=9000: done", TC_HEXV_DONE, v.kind);
    v = at(&p, &clk, 5000 + 20000); ROW_INT("stays done", TC_HEXV_DONE, v.kind);

    /* loop: 3 periods of rest, then START again */
    clk.t = 100000;
    tc_hexplay_start(&p, "Hi", 1000, true);
    v = at(&p, &clk, 100000 + 9500);  ROW_INT("loop: pause after the end", TC_HEXV_LOOP_PAUSE, v.kind);
    v = at(&p, &clk, 100000 + 12000); ROW_INT("loop: START again at 12000", TC_HEXV_START, v.kind);
    ROW_INT("loop: first pass finished", 1, v.pass);
    ROW_BOOL("loop: all lit", true, v.all && v.lit);
    tc_hexplay_stop(&p);
    ROW_INT("stop: idle", TC_HEXV_IDLE, tc_hexplay_poll(&p).kind);

    /* the period is clamped */
    tc_hexplay_start(&p, "A", 100, false);
    ROW_INT("period 100 ms is raised to the minimum", TC_HEX_PERIOD_MIN_MS, p.period);
    tc_hexplay_start(&p, "A", 99999, false);
    ROW_INT("period 99999 ms is lowered to the maximum", TC_HEX_PERIOD_MAX_MS, p.period);

    /* clock wrap in the middle of a message */
    clk.t = 0xFFFFFFFFu - 2500u;
    tc_hexplay_start(&p, "Hi", 1000, false);
    clk.t += 3200u;                       /* wraps; t = 3200 -> character 8 lit (3000..3600) */
    v = tc_hexplay_poll(&p);
    ROW_INT("clock wrap: character 8 at t=3200", 8, v.nibble);

    /* identical neighbours are told apart by the dark gap: 0x11 = 1 1 */
    clk.t = 0;
    tc_hexplay_start(&p, "\x11", 1000, false);
    v = at(&p, &clk, 2000 + 100); ROW_BOOL("0x11: first 1 lit", true, v.lit && v.nibble == 1);
    v = at(&p, &clk, 2000 + 700); ROW_BOOL("0x11: dark between the two 1s", false, v.lit);
    v = at(&p, &clk, 3000 + 100); ROW_BOOL("0x11: second 1 lit", true, v.lit && v.nibble == 1 && v.index == 1);
}
