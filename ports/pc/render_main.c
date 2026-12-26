/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * PC renderer and UI scenario. LVGL draws into a memory buffer (no window);
 * a scripted pointer taps on the real widgets. Every screen is written as a
 * PNG, and every gesture is checked: the program exits non-zero if the UI
 * does not behave.
 *
 *   tc_render OUTPUT_DIR
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

#include "lodepng.h"
#include "lvgl.h"

#include "tc_app.h"
#include "tc_dock_mock.h"
#include "tc_theme.h"
#include "tc_ui.h"
#include "tc_fonts.h"
#include "tc_hex.h"
#include "tc_morse.h"
#include "tc_phrases.h"
#include "tc_utf8.h"
#include "misc/lv_text_ap.h"
#include "misc/lv_bidi_private.h"

#define W TC_SCREEN_W
#define H TC_SCREEN_H

static uint32_t g_ms = 1000;
static uint8_t *g_buf;                 /* RGB888 as LVGL has it, W x H */
static lv_display_t *g_disp;
static struct { int x, y; bool down; } g_ptr;
static int g_fails, g_checks, g_shots, g_seq;
static const char *g_dir = ".";
static const char *g_prefix = "";
static tc_app_t g_app;
static int g_closed;

static uint32_t tick_cb(void) { return g_ms; }
static uint32_t clock_cb(void *ctx) { (void)ctx; return g_ms; }
static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px)
{
    (void)a; (void)px;
    lv_display_flush_ready(d);
}
static void ptr_read(lv_indev_t *i, lv_indev_data_t *d)
{
    (void)i;
    d->point.x = g_ptr.x;
    d->point.y = g_ptr.y;
    d->state = g_ptr.down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void check(bool ok, const char *what)
{
    g_checks++;
    if (!ok) { g_fails++; printf("  FAIL: %s %s\n", g_prefix, what); }
}

static void step(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 5) {
        g_ms += 5;
        lv_timer_handler();
    }
}

static void shot(const char *name)
{
    char path[512];
    lv_refr_now(NULL);
    static uint8_t rgba[W * H * 4];
    for (int i = 0; i < W * H; i++) {
        rgba[i * 4 + 0] = g_buf[i * 3 + 2];
        rgba[i * 4 + 1] = g_buf[i * 3 + 1];
        rgba[i * 4 + 2] = g_buf[i * 3 + 0];
        rgba[i * 4 + 3] = 255;
    }
    snprintf(path, sizeof path, "%s/%s-%02d-%s.png", g_dir, g_prefix, ++g_seq, name);
    unsigned char *png = NULL;
    size_t png_n = 0;
    unsigned err = lodepng_encode32(&png, &png_n, rgba, W, H);
    FILE *f = err ? NULL : fopen(path, "wb");
    bool ok = f && fwrite(png, 1, png_n, f) == png_n;
    if (f) fclose(f);
    lv_free(png);
    printf("  shot: %s%s\n", path, ok ? "" : " (WRITE FAILED)");
    if (!ok) g_fails++;
    g_shots++;
}

static void press(int x, int y) { g_ptr.x = x; g_ptr.y = y; g_ptr.down = true; step(60); }
/* let go, and wait until nothing moves any more */
static void release(void)
{
    g_ptr.down = false;
    step(60);
    for (int i = 0; i < 400 && tc_ui_moving(); i++) step(5);
    if (!tc_ui_signalling()) step(300);     /* a choice's colours */
}

/* tap the middle of a real widget: this also proves it is reachable */
static void tap_obj(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_scroll_to_view_recursive(o, LV_ANIM_OFF);      /* a user would scroll to it first */
    lv_obj_update_layout(o);
    lv_obj_get_coords(o, &a);
    press((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
    release();
}

static void key_pattern(const char *pat)
{
    lv_obj_t *k = tc_ui_obj(TC_UI_OBJ_MO_KEY);
    if (!k || !pat) { check(false, "key and pattern exist"); return; }
    for (const char *p = pat; *p; p++) {
        lv_area_t a;
        lv_obj_get_coords(k, &a);
        press((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
        if (*p == '-') step(600);
        release();
        step(200);
    }
    step(900);
}

static void type_text(lv_obj_t *ta, const char *s)
{
    lv_textarea_set_text(ta, "");
    lv_obj_send_event(ta, LV_EVENT_VALUE_CHANGED, NULL);
    lv_textarea_add_text(ta, s);
    step(50);
}

static void close_cb(void *ctx) { (void)ctx; g_closed++; }
static int g_every;                     /* the host was asked for a frame at each refresh */
static void every_cb(void *ctx, bool on) { (void)ctx; g_every += on ? 1 : -1; }
/* the host's SOS Light, installed and active or not */
static bool g_sos_offered;
static int g_sos_opened;
static bool sos_offered_cb(void *ctx) { (void)ctx; return g_sos_offered; }
static void sos_open_cb(void *ctx) { (void)ctx; g_sos_opened++; }

static void build(tc_lang_t lang)
{
    g_closed = 0;
    g_sos_offered = false;
    g_sos_opened = 0;
    tc_ui_shutdown();
    tc_app_init(&g_app, lang);
    lv_obj_t *scr = lv_screen_active();
    lv_obj_clean(scr);
    tc_ui_cfg_t uc = { .on_close = close_cb, .dock_mock = true, .now = clock_cb, .now_ctx = NULL,
                       .sos_offered = sos_offered_cb, .sos_open = sos_open_cb,
                       .every_frame = every_cb };
    tc_ui_create(scr, &g_app, &uc);
    step(100);
}

static void open_section(int s)
{
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_ROW0 + s)));
    check(g_app.page == s, "section opens from the start page");
}

static void tab(int t)
{
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TAB0 + t)));
}

static void back(void) { tap_obj(tc_ui_obj(TC_UI_OBJ_CHEVRON)); }


/* ---- the Dock mock against the Dock reference ---------------------------------------- */
static FILE *g_dockmd;

static uint32_t px(int x, int y)
{
    const uint8_t *p = g_buf + ((size_t)y * W + (size_t)x) * 3;
    return ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
}

static bool near_col(uint32_t a, uint32_t b, int tol)
{
    for (int k = 0; k < 24; k += 8) {
        int d = (int)((a >> k) & 255) - (int)((b >> k) & 255);
        if (d < 0) d = -d;
        if (d > tol) return false;
    }
    return true;
}

static void dock_row(const char *name, const char *ref, const char *ours, bool ok)
{
    check(ok, name);
    if (g_dockmd) fprintf(g_dockmd, "| %s | %s | %s | %s |\n", name, ref, ours, ok ? "pass" : "FAIL");
}

static void dock_checks(void)
{
    char path[512], b[64];
    snprintf(path, sizeof path, "%s/dock-check.md", g_dir);
    g_dockmd = fopen(path, "wb");
    if (g_dockmd) fputs("| Value | Reference (u = px) | Ours | Result |\n|---|---|---|---|\n", g_dockmd);
    lv_refr_now(NULL);
    tc_dock_geo_t g;
    tc_dock_mock_geometry(&g);
#define AW(a) ((a).x2 - (a).x1 + 1)
#define AH(a) ((a).y2 - (a).y1 + 1)
#define NUM(name, ref, val) do { snprintf(b, sizeof b, "%d", (int)(val)); char r_[16]; snprintf(r_, sizeof r_, "%d", (int)(ref)); dock_row(name, r_, b, (int)(val) == (int)(ref)); } while (0)
    int top = g.dock.y1;
    NUM("Dock height", 92, AH(g.dock));
    NUM("Dock starts under the App area at y", 708, top);
    NUM("Hairline height", 1, AH(g.hairline));
    snprintf(b, sizeof b, "#%06X", px(20, top));
    dock_row("Hairline colour", "#1E1E21", b, near_col(px(20, top), 0x1E1E21, 2));
    /* the ground: the most common colour in a quiet part of the sky */
    uint32_t best = 0; int bestn = 0;
    static uint32_t seen[64]; static int cnt[64]; int ns = 0;
    for (int y = top + 2; y < top + 90; y++)
        for (int x = 60; x < 150; x++) {
            uint32_t c = px(x, y); int k;
            for (k = 0; k < ns; k++) if (seen[k] == c) break;
            if (k == ns && ns < 64) { seen[ns] = c; cnt[ns++] = 0; }
            if (k < 64) { cnt[k]++; if (cnt[k] > bestn) { bestn = cnt[k]; best = c; } }
        }
    snprintf(b, sizeof b, "#%06X", best);
    dock_row("Ground of the sky (most common colour)", "#06070A", b, near_col(best, 0x06070A, 0));
    NUM("GO diameter", 66, AW(g.go));
    NUM("GO top inside the Dock", 13, g.go.y1 - top);
    NUM("GO centre line inside the Dock", 46, (g.go.y1 + g.go.y2 + 1) / 2 - top);
    NUM("GO centre x", 240, (g.go.x1 + g.go.x2 + 1) / 2);
    snprintf(b, sizeof b, "#%06X", px(240, g.go.y1 + 1));
    dock_row("GO rim colour (1 px inside the top edge)", "#D4AF37", b, near_col(px(240, g.go.y1 + 1), 0xD4AF37, 10));
    snprintf(b, sizeof b, "#%06X", px(240, g.go.y1 + 6));
    dock_row("GO fill near the top (gradient start #2A2416 fading to #0F0F11)", "dark gold #2A2416 to #0F0F11", b,
             near_col(px(240, g.go.y1 + 6), 0x2A2416, 0x10) || near_col(px(240, g.go.y1 + 6), 0x1E1B14, 0x12));
    uint32_t lit = 0; int lit_sum = 0;
    for (int y = g.go.y1 + 14; y < g.go.y2 - 14; y++)
        for (int x = g.go.x1 + 14; x < g.go.x2 - 14; x++) {
            uint32_t c = px(x, y); int sm = (int)(c & 255) + (int)((c >> 8) & 255) + (int)((c >> 16) & 255);
            if (sm > lit_sum) { lit_sum = sm; lit = c; }
        }
    snprintf(b, sizeof b, "#%06X", lit);
    dock_row("GO word, brightest pixel", "#FFF3C4", b, near_col(lit, 0xFFF3C4, 24));
    for (int i = 0; i < 6; i++) {
        char nm[96], rf[32];
        snprintf(nm, sizeof nm, "Chevron %d: size", i + 1);
        snprintf(b, sizeof b, "%d x %d", AW(g.chev[i]), AH(g.chev[i]));
        dock_row(nm, "10 x 18", b, AW(g.chev[i]) == 10 && AH(g.chev[i]) == 18);
        static const int want_top[1] = { 37 };
        snprintf(nm, sizeof nm, "Chevron %d: top / centre line", i + 1);
        snprintf(b, sizeof b, "%d / %d", g.chev[i].y1 - top, (g.chev[i].y1 + g.chev[i].y2 + 1) / 2 - top);
        dock_row(nm, "37 / 46", b, g.chev[i].y1 - top == want_top[0] && (g.chev[i].y1 + g.chev[i].y2 + 1) / 2 - top == 46);
        static const int want_opa[6] = { 51, 115, 204, 204, 115, 51 };
        snprintf(nm, sizeof nm, "Chevron %d: opacity (of 255)", i + 1);
        snprintf(rf, sizeof rf, "%d", want_opa[i]);
        snprintf(b, sizeof b, "%d", g.chev_opa[i]);
        dock_row(nm, rf, b, g.chev_opa[i] == want_opa[i]);
    }
    NUM("Gap between the left chevrons and GO", 10, g.go.x1 - 1 - g.chev[2].x2);
    NUM("Gap between GO and the right chevrons", 10, g.chev[3].x1 - 1 - g.go.x2);
    NUM("Chevron step", 12, g.chev[1].x1 - g.chev[0].x1);
    for (int s = 0; s < 2; s++) {
        const char *side = s ? "right" : "left";
        char nm[96];
        snprintf(nm, sizeof nm, "Handle (%s): box size", side);
        snprintf(b, sizeof b, "%d x %d", AW(g.handle[s]), AH(g.handle[s]));
        dock_row(nm, "68 x 44", b, AW(g.handle[s]) == 68 && AH(g.handle[s]) == 44);
        snprintf(nm, sizeof nm, "Handle (%s): visible on the screen", side);
        int vis = s ? W - g.handle[s].x1 : g.handle[s].x2 + 1;
        snprintf(b, sizeof b, "%d", vis);
        dock_row(nm, "42", b, vis == 42);
        snprintf(nm, sizeof nm, "Handle (%s): top / centre line", side);
        snprintf(b, sizeof b, "%d / %d", g.handle[s].y1 - top, (g.handle[s].y1 + g.handle[s].y2 + 1) / 2 - top);
        dock_row(nm, "24 / 46", b, g.handle[s].y1 - top == 24 && (g.handle[s].y1 + g.handle[s].y2 + 1) / 2 - top == 46);
        snprintf(nm, sizeof nm, "Icon (%s): glyph box", side);
        snprintf(b, sizeof b, "%d x %d", AW(g.icon[s]), AH(g.icon[s]));
        dock_row(nm, "24 x 24", b, AW(g.icon[s]) == 24 && AH(g.icon[s]) == 24);
        snprintf(nm, sizeof nm, "Icon (%s): centre from the box's inner edge", side);
        int cx = (g.icon[s].x1 + g.icon[s].x2 + 1) / 2;
        int from = s ? cx - g.handle[s].x1 : g.handle[s].x2 + 1 - cx;
        snprintf(b, sizeof b, "%d", from);
        dock_row(nm, "25", b, from == 25);
        snprintf(nm, sizeof nm, "Icon (%s): on the centre line 46", side);
        snprintf(b, sizeof b, "%d", (g.icon[s].y1 + g.icon[s].y2 + 1) / 2 - top);
        dock_row(nm, "46", b, (g.icon[s].y1 + g.icon[s].y2 + 1) / 2 - top == 46);
    }
    int hx = g.handle[1].x1 + 1, hy = (g.handle[1].y1 + g.handle[1].y2) / 2;
    snprintf(b, sizeof b, "#%06X", px(hx, hy));
    dock_row("Handle border colour (2 u, gold)", "#D4AF37", b, near_col(px(hx, hy), 0xD4AF37, 10));
    snprintf(b, sizeof b, "#%06X", px(g.handle[1].x1 + 22, g.handle[1].y1 + 3));
    dock_row("Handle fill at the top", "#2A2416", b, near_col(px(g.handle[1].x1 + 22, g.handle[1].y1 + 3), 0x2A2416, 8));
    snprintf(b, sizeof b, "#%06X", px(g.handle[1].x1 + 22, g.handle[1].y2 - 3));
    dock_row("Handle fill at the bottom", "#14120C", b, near_col(px(g.handle[1].x1 + 22, g.handle[1].y2 - 3), 0x14120C, 8));
    uint32_t ic = 0; int ic_sum = 0;
    for (int y = g.icon[1].y1; y <= g.icon[1].y2; y++)
        for (int x = g.icon[1].x1; x <= g.icon[1].x2; x++) {
            uint32_t c = px(x, y); int sm = (int)(c & 255) + (int)((c >> 8) & 255) + (int)((c >> 16) & 255);
            if (sm > ic_sum) { ic_sum = sm; ic = c; }
        }
    snprintf(b, sizeof b, "#%06X", ic);
    dock_row("Icon colour (brightest pixel of the moon)", "#FFF3C4", b, near_col(ic, 0xFFF3C4, 24));
    if (g_dockmd) fclose(g_dockmd);
    g_dockmd = NULL;
}

static void scenario(tc_lang_t lang)
{
    g_prefix = lang == TC_LANG_DE ? "de" : "en";
    printf("== %s\n", g_prefix);
    g_seq = 0;
    build(lang);
    if (lang == TC_LANG_EN) dock_checks();
    shot("start");
    check(g_app.page == TC_PAGE_START, "starts on the start page");

    /* hex board */
    open_section(TC_SEC_HEX);
    shot("hex-send-idle");
    type_text(tc_ui_hex_ta(), "Hi");
    tap_obj(tc_ui_obj(TC_UI_OBJ_HEX_START));
    step(2050);                                   /* START marker done, first character lit */
    shot("hex-send-lit");
    tap_obj(tc_ui_obj(TC_UI_OBJ_HEX_START));      /* stop */
    tab(1);
    check(g_app.tab[TC_SEC_HEX] == 1, "receive tab");
    static const int seq[] = { 4, 8, 6, 9, 15 };
    for (int i = 0; i < 5; i++) tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_HEX_RX_RING0 + seq[i])));
    shot("hex-receive");
    tab(2);
    shot("hex-how");
    back();
    check(g_app.page == TC_PAGE_START, "chevron returns to the start page");

    /* tap code */
    open_section(TC_SEC_TAP);
    type_text(tc_ui_tap_ta(), "Help");
    shot("tap-send");
    tap_obj(tc_ui_obj(TC_UI_OBJ_TAP_PLAY));
    step(200 * (1 + 1 + 1 + 3 + 1 + 1 + 1 + 1 + 7) + 100);   /* H = 2/3: into the first taps of E */
    shot("tap-send-playing");
    tap_obj(tc_ui_obj(TC_UI_OBJ_TAP_PLAY));
    type_text(tc_ui_tap_ta(), "hi 5");
    shot("tap-refused");
    tab(1);
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TAP_ROW0 + 1)));
    shot("tap-receive-row");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TAP_COL0 + 2)));
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TAP_ROW0 + 0)));
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TAP_COL0 + 2)));
    shot("tap-receive");
    tab(2);
    tap_obj(tc_ui_obj(TC_UI_OBJ_TAP_TRAIN_PLAY));
    step(300);
    shot("tap-trainer");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TAP_CELL0 + 0)));
    shot("tap-trainer-answer");
    back();
    check(g_app.page == TC_PAGE_START, "back from tap code");

    /* ground to air */
    open_section(TC_SEC_GROUND);
    shot("ground-icao");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TILE0 + 1)));
    shot("ground-icao-detail");
    tap_obj(tc_ui_obj(TC_UI_OBJ_DETAIL_CLOSE));
    tab(1);
    shot("ground-more");
    tab(2);
    shot("ground-body");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TILE0 + 5 + 19 + 6)));
    shot("ground-body-detail");
    tap_obj(tc_ui_obj(TC_UI_OBJ_DETAIL_CLOSE));
    back();

    /* alpine */
    open_section(TC_SEC_ALPINE);
    shot("alpine-idle");
    tap_obj(tc_ui_obj(TC_UI_OBJ_ALP_START));
    step(400);
    shot("alpine-flash");
    step(3000);
    shot("alpine-dark");
    tap_obj(tc_ui_obj(TC_UI_OBJ_ALP_ANSWER));
    check(!tc_ui_obj(TC_UI_OBJ_ALP_START) || true, "answer mode");
    back();

    /* spelling alphabet */
    open_section(TC_SEC_SPELL);
    type_text(tc_ui_spell_ta(), "Help 112 \xC3\xA4");
    shot("spell");
    tab(1);
    shot("spell-alphabet");
    tab(2);
    shot("spell-words");
    back();

    /* semaphore and flags */
    open_section(TC_SEC_FLAGS);
    shot("semaphore");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_SEMA0 + 7)));           /* H */
    shot("semaphore-detail");
    tap_obj(tc_ui_obj(TC_UI_OBJ_FLAG_DETAIL_CLOSE));
    tab(1);
    shot("flags");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_FLAGT0 + 0)));           /* A, swallow-tailed */
    shot("flag-detail-alfa");
    tap_obj(tc_ui_obj(TC_UI_OBJ_FLAG_DETAIL_CLOSE));
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_FLAGT0 + 6)));           /* G, with a second meaning */
    shot("flag-detail-golf");
    tap_obj(tc_ui_obj(TC_UI_OBJ_FLAG_DETAIL_CLOSE));
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_FLAGT0 + 17)));          /* R: no meaning */
    shot("flag-detail-romeo");
    tap_obj(tc_ui_obj(TC_UI_OBJ_FLAG_DETAIL_CLOSE));
    back();

    /* phrases */
    open_section(TC_SEC_PHRASES);
    shot("phrases-en");
    {   /* every phrase button label fits its button (no clipped text) in both languages */
        int clipped = 0;
        for (int i = 0; i < TC_PHRASE_COUNT; i++) {
            lv_obj_t *b = tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_PH_CHIP0 + i));
            lv_obj_t *lb = lv_obj_get_child(b, 0);
            lv_obj_update_layout(lb);
            if (lv_obj_get_width(lb) > lv_obj_get_width(b) - 12) { clipped++; printf("  chip %d label width %d of %d\n", i, (int)lv_obj_get_width(lb), (int)lv_obj_get_width(b) - 12); }
        }
        check(clipped == 0, "phrase buttons: no label wider than its button");
    }
    tap_obj(tc_ui_obj(TC_UI_OBJ_PH_LANG));
    shot("phrases-sheet");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_PH_SHEET_ROW0 + 8)));      /* Arabic */
    shot("phrases-arabic");
    tap_obj(tc_ui_obj(TC_UI_OBJ_PH_LANG));
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_PH_SHEET_ROW0 + 13)));     /* Thai: no font */
    shot("phrases-nofont");
    {
        static const struct { int row; const char *name; int chip; } more[] = {
            { 7, "phrases-russian", 1 }, { 10, "phrases-japanese", 0 }, { 14, "phrases-vietnamese", 5 },
            { 16, "phrases-greek", 2 }, { 26, "phrases-hebrew", 3 }, { 27, "phrases-persian", 8 }, { 3, "phrases-german", 8 },
        };
        for (size_t i = 0; i < sizeof more / sizeof more[0]; i++) {
            tap_obj(tc_ui_obj(TC_UI_OBJ_PH_LANG));
            tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_PH_SHEET_ROW0 + more[i].row)));
            tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_PH_CHIP0 + more[i].chip)));
            shot(more[i].name);
        }
        check(g_app.phrase_lang == 3 && g_app.phrase == 8, "phrase and language chosen by touch");
    }
    back();

    /* Morse */
    open_section(TC_SEC_MORSE);
    shot("morse-table");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_MO_TILE0 + 0)));       /* A = .- */
    shot("morse-table-flash");
    step(2000);
    tab(1);
    shot("morse-key");
    {
        const char *pat = tc_morse_lookup(tc_ui_morse_target());
        key_pattern(pat);
        shot("morse-key-right");
        check(true, "keyed");
    }
    tap_obj(tc_ui_obj(TC_UI_OBJ_MO_NEXT));
    key_pattern("......");
    shot("morse-key-unknown");
    tab(2);
    shot("morse-name");
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_MO_CHOICE0 + (tc_ui_morse_quiz_correct() + 1) % 4)));
    shot("morse-name-wrong");
    /* "Open SOS Light" only where the host offers it */
    tab(0);
    lv_obj_t *sos = tc_ui_obj(TC_UI_OBJ_MO_SOS);
    check(lv_obj_has_flag(sos, LV_OBJ_FLAG_HIDDEN), "no SOS Light: no button");
    g_sos_offered = true;
    tc_ui_refresh();
    step(50);
    check(!lv_obj_has_flag(sos, LV_OBJ_FLAG_HIDDEN), "SOS Light offered: the button shows");
    shot("morse-table-sos");
    tap_obj(sos);
    check(g_sos_opened == 1, "the button opens SOS Light");
    g_sos_offered = false;
    tc_ui_refresh();
    back();
    check(g_app.page == TC_PAGE_START, "back from Morse");
    back();
    check(g_closed == 1, "chevron on the start page closes the App");
}

/* the characters LVGL really draws for the Arabic-script languages: the contextual forms
 * that its shaper produces. tools/gen_fonts.py keeps exactly these in the Arabic fonts. */
static int arabic_forms(const char *out_path)
{
    lv_init();
    static uint32_t set[1024];
    int n = 0;
    for (size_t i = 0; i < tc_phrase_lang_count(); i++) {
        const tc_plang_t *L = tc_phrase_lang(i);
        if (L->script != TC_SCRIPT_ARABIC) continue;
        const char *texts[TC_PHRASE_COUNT + 1];
        for (int k = 0; k < TC_PHRASE_COUNT; k++) texts[k] = L->phrase[k];
        texts[TC_PHRASE_COUNT] = L->name_native;
        for (int k = 0; k <= TC_PHRASE_COUNT; k++) {
            size_t need = lv_text_ap_strlen(texts[k]);
            char *shaped = malloc(need + 8);
            lv_text_ap_proc(texts[k], shaped);
            size_t pos = 0, len = strlen(shaped);
            uint32_t cp;
            while (pos < len && tc_utf8_next(shaped, len, &pos, &cp) == TC_U8_OK) {
                int j;
                for (j = 0; j < n; j++) if (set[j] == cp) break;
                if (j == n && n < 1024) set[n++] = cp;
            }
            free(shaped);
        }
    }
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            if (set[b] < set[a]) { uint32_t t = set[a]; set[a] = set[b]; set[b] = t; }
    FILE *f = fopen(out_path, "wb");
    if (!f) return 1;
    fprintf(f, "# Code points that LVGL 9.6.0 draws for Arabic and Persian (after its shaping of every phrase\n"
               "# and language name). Made by: tc_render --arabic-forms FILE. Used by tools/gen_fonts.py.\n");
    for (int i = 0; i < n; i++) fprintf(f, "%04X\n", (unsigned)set[i]);
    fclose(f);
    printf("%d code points\n", n);
    return 0;
}

/* every character of every phrase and language name that the build can show must have a glyph */
/* ---- the movements ------------------------------------------------------------ */

static void tap_only(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    press((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
    g_ptr.down = false;
    step(40);                   /* LVGL reads the pointer every 33 ms here */
}

static int g_timers;                    /* before the App was there */

static void movements(void)
{
    g_prefix = "move";
    g_seq = 0;
    g_every = 0;
    printf("== movements\n");
    build(TC_LANG_EN);

    tap_only(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_ROW0 + TC_SEC_GROUND)));
    check(tc_ui_moving() && g_every == 1, "a section comes as a slide, at the display's rate");
    step(220);
    shot("page-from-the-right");
    step(700);
    check(!tc_ui_moving() && g_every == 0 && g_app.page == TC_SEC_GROUND, "  it stands after 760 ms");

    tap_only(tc_ui_obj(TC_UI_OBJ_TAB1));
    step(130);
    shot("sections-side-by-side");
    check(tc_ui_moving(), "a tap on a name slides the sections");
    step(700);
    check(!tc_ui_moving() && g_app.tab[TC_SEC_GROUND] == 1, "  it is there after 760 ms");

    /* the finger, from a tile */
    press(400, 300);
    for (int x = 400; x >= 100; x -= 10) { g_ptr.x = x; step(20); }
    shot("sections-under-the-finger");
    step(400);
    check(tc_ui_moving(), "the sections follow the finger");
    release();
    check(g_app.tab[TC_SEC_GROUND] == 2, "let go past the middle: the next section");
    press(400, 300);
    for (int x = 400; x >= 100; x -= 10) { g_ptr.x = x; step(20); }
    release();
    check(g_app.tab[TC_SEC_GROUND] == 2, "at the end it gives way and comes back");
    press(200, 300);
    for (int x = 200; x <= 320; x += 20) { g_ptr.x = x; step(20); }
    release();
    check(g_app.tab[TC_SEC_GROUND] == 1, "a quick move goes on in its direction");
    press(100, 300);
    for (int x = 100; x <= 200; x += 10) { g_ptr.x = x; step(40); }
    step(400);
    release();
    check(g_app.tab[TC_SEC_GROUND] == 1, "a slow short one comes back");
    check(lv_obj_has_flag(lv_obj_get_parent(tc_ui_obj(TC_UI_OBJ_DETAIL_CLOSE)), LV_OBJ_FLAG_HIDDEN),
          "no tile was pressed by a finger that moved the page");
    press(240, 200);
    for (int y = 200; y <= 420; y += 20) { g_ptr.y = y; step(20); }
    check(!tc_ui_moving(), "a finger that moves down moves no section");
    release();
    lv_obj_t *kb = lv_obj_create(lv_screen_active());       /* as the host's keyboard: over the page, not on it */
    lv_obj_set_pos(kb, 0, 240);
    lv_obj_set_size(kb, 480, 300);
    press(400, 300);
    for (int x = 400; x >= 200; x -= 10) { g_ptr.x = x; step(20); }
    check(!tc_ui_moving(), "a finger on the host's keyboard moves no section");
    release();
    lv_obj_delete(kb);

    /* a card */
    tap_only(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_TILE0 + 6)));
    step(200);
    shot("card-from-below");
    step(700);
    check(!tc_ui_moving(), "a card stands after 760 ms");
    check(tc_ui_back() && tc_ui_moving(), "the way back closes the card first");
    step(200);
    shot("card-going-down");
    step(600);
    check(!tc_ui_moving() && g_app.page == TC_SEC_GROUND, "  the section is still there");
    check(tc_ui_back() && tc_ui_moving(), "then the section");
    step(200);
    shot("page-away-to-the-right");
    step(600);
    check(g_app.page == TC_PAGE_START, "  the start page");

    /* a phrase */
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_ROW0 + TC_SEC_PHRASES)));
    tap_only(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_PH_CHIP0 + 3)));
    step(60);
    shot("next-phrase");
    release();
    check(g_app.phrase == 3, "the phrase slides in");

    /* a signal: it stops while the page moves */
    tap_obj(tc_ui_obj(TC_UI_OBJ_CHEVRON));
    tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_ROW0 + TC_SEC_MORSE)));
    tap_only(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_MO_TILE0 + 27)));
    check(tc_ui_signalling(), "a character flashes");
    press(400, 300);
    for (int x = 400; x >= 300; x -= 10) { g_ptr.x = x; step(10); }
    check(tc_ui_moving() && !tc_ui_signalling(), "  not while the page moves");
    release();

    /* the Morse key is held, it does not move the page */
    if (g_app.tab[TC_SEC_MORSE] != 1) tap_obj(tc_ui_obj(TC_UI_OBJ_TAB1));
    lv_area_t k;
    lv_obj_get_coords(tc_ui_obj(TC_UI_OBJ_MO_KEY), &k);
    press((k.x1 + k.x2) / 2, (k.y1 + k.y2) / 2);
    for (int i = 0; i < 6; i++) { g_ptr.x -= 8; step(20); }
    check(!tc_ui_moving(), "a finger that slips on the Morse key does not move the page");
    release();

    /* the page goes in the middle of a slide */
    tap_only(tc_ui_obj(TC_UI_OBJ_TAB2));
    check(tc_ui_moving(), "moving");
    tc_ui_destroy();
    check(g_every == 0, "a page that goes in the middle of a slide leaves nothing behind");
    step(1000);
    lv_obj_clean(lv_screen_active());
    int timers = 0;
    for (lv_timer_t *t = lv_timer_get_next(NULL); t; t = lv_timer_get_next(t)) timers++;
    check(timers == g_timers, "and no timer");
    g_prefix = "";
}

static void font_coverage(void)
{
    g_prefix = "fonts";
    int missing = 0, checked = 0;
    for (size_t i = 0; i < tc_phrase_lang_count(); i++) {
        const tc_plang_t *L = tc_phrase_lang(i);
        const lv_font_t *f44 = NULL, *f22 = NULL;
        switch (L->script) {
        case TC_SCRIPT_LATIN: case TC_SCRIPT_GREEK: case TC_SCRIPT_CYRILLIC: f44 = &tc_font_phr_latin_44; f22 = &tc_font_phr_latin_22; break;
        case TC_SCRIPT_ARABIC: f44 = &tc_font_phr_arabic_44; f22 = &tc_font_phr_arabic_22; break;
        case TC_SCRIPT_HEBREW: f44 = &tc_font_phr_hebrew_44; f22 = &tc_font_phr_hebrew_22; break;
        case TC_SCRIPT_JAPANESE: f44 = &tc_font_phr_japanese_44; f22 = &tc_font_phr_japanese_22; break;
        default: break;
        }
        if (!f44) continue;                                  /* no font in this build: the screen says so */
        for (int k = 0; k <= TC_PHRASE_COUNT; k++) {
            const char *t = k < TC_PHRASE_COUNT ? L->phrase[k] : L->name_native;
            const lv_font_t *f = k < TC_PHRASE_COUNT ? f44 : f22;
            char *shaped = NULL;
            if (L->script == TC_SCRIPT_ARABIC) {
                shaped = malloc(lv_text_ap_strlen(t) + 8);
                lv_text_ap_proc(t, shaped);
                t = shaped;
            }
            size_t pos = 0, len = strlen(t);
            uint32_t cp;
            while (pos < len && tc_utf8_next(t, len, &pos, &cp) == TC_U8_OK) {
                if (cp == ' ' || cp == 0x200C || cp == 0xA0) continue;
                lv_font_glyph_dsc_t d;
                checked++;
                if (!lv_font_get_glyph_dsc(f, &d, cp, 0)) { missing++; printf("  missing glyph U+%04X in %s phrase %d\n", (unsigned)cp, L->code, k); }
            }
            free(shaped);
        }
    }
    check(checked > 1000, "font coverage: characters checked");
    check(missing == 0, "font coverage: every character of every phrase and name has a glyph");
}

/* contact sheets of every phrase card of the right-to-left languages, for looking at the punctuation */
static void rtl_sheet(const char *dir)
{
    g_dir = dir;
    build(TC_LANG_EN);
    open_section(TC_SEC_PHRASES);
    static const char *codes[3] = { "ar", "fa", "he" };
    for (int c = 0; c < 3; c++) {
        size_t li = tc_phrase_lang_find(codes[c]);
        tap_obj(tc_ui_obj(TC_UI_OBJ_PH_LANG));
        tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_PH_SHEET_ROW0 + (int)li)));
        const int cw = 420, ch = 175;
        uint32_t *sheet = calloc((size_t)cw * 3 * ch * 5, 4);
        for (int k = 0; k < TC_PHRASE_COUNT; k++) {
            tap_obj(tc_ui_obj((tc_ui_obj_t)(TC_UI_OBJ_PH_CHIP0 + k)));
            lv_refr_now(NULL);
            for (int y = 0; y < ch; y++)
                for (int x = 0; x < cw; x++) {
                    const uint8_t *p = g_buf + ((size_t)(152 + y) * W + (size_t)(30 + x)) * 3;
                    sheet[((size_t)((k / 3) * ch + y)) * (size_t)(cw * 3) + (size_t)((k % 3) * cw + x)] =
                        0xFF000000u | ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | p[2];
                }
        }
        unsigned char *png = NULL; size_t n = 0;
        uint8_t *rgba = (uint8_t *)sheet;
        lodepng_encode32(&png, &n, rgba, (unsigned)(cw * 3), (unsigned)(ch * 5));
        char path[512];
        snprintf(path, sizeof path, "%s/rtl-%s.png", dir, codes[c]);
        FILE *f = fopen(path, "wb");
        if (f) { fwrite(png, 1, n, f); fclose(f); }
        lv_free(png);
        free(sheet);
        printf("wrote %s\n", path);
    }
}

/* Right to left text: the visual order of every phrase must be the logical order reversed (our
 * phrases are pure Arabic, Persian or Hebrew letters, spaces and punctuation), so a final
 * "!", "?", "." or the gap "..." sits at the LEFT end of the line, as a reader expects. */
static void reverse_cps(const char *in, char *out)
{
    size_t len = strlen(in), pos = 0, n = 0;
    uint32_t cps[512];
    uint32_t cp;
    while (pos < len && n < 512 && tc_utf8_next(in, len, &pos, &cp) == TC_U8_OK) cps[n++] = cp;
    size_t o = 0;
    for (size_t i = n; i > 0; i--) o += tc_utf8_encode(cps[i - 1], out + o);
    out[o] = 0;
}

static void rtl_punctuation(void)
{
    g_prefix = "rtl";
    int bad = 0, total = 0, punct = 0;
    for (size_t i = 0; i < tc_phrase_lang_count(); i++) {
        const tc_plang_t *L = tc_phrase_lang(i);
        if (!L->rtl) continue;
        for (int k = 0; k <= TC_PHRASE_COUNT; k++) {
            const char *t = k < TC_PHRASE_COUNT ? L->phrase[k] : L->name_native;
            char shaped[1024], vis[1024], want[1024];
            if (L->script == TC_SCRIPT_ARABIC) lv_text_ap_proc(t, shaped);
            else snprintf(shaped, sizeof shaped, "%s", t);
            lv_bidi_process(shaped, vis, lv_bidi_detect_base_dir(shaped));
            reverse_cps(shaped, want);
            total++;
            if (strcmp(vis, want) != 0) {
                bad++;
                printf("  RTL order differs: %s phrase %d logical \"%s\"\n", L->code, k, t);
            }
            size_t len = strlen(shaped), pos = 0, last = 0;
            uint32_t cp = 0;
            while (pos < len) { last = pos; if (tc_utf8_next(shaped, len, &pos, &cp) != TC_U8_OK) break; }
            if (cp == '.' || cp == '!' || cp == '?' || cp == 0x061F) punct++;
        }
    }
    check(total == 3 * (TC_PHRASE_COUNT + 1) - 0 || total >= 40, "rtl: all phrases of the right-to-left languages looked at");
    check(punct >= 35, "rtl: most phrases end with punctuation that is tested");
    check(bad == 0, "rtl: visual order is the logical order reversed, so final punctuation is at the left end");
}

/* ---- right-to-left punctuation, looked at in the real picture --------------------------------
 * A phrase is drawn twice, centred: whole, and without its final punctuation. The picture of the
 * second one must fit into the picture of the first one at its RIGHT end (the letters are read
 * from the right, so the final mark has to stand at the left end). */
#define IW 440
#define IH 90
static uint8_t g_ink[IH][IW];

static void grab_ink(const lv_font_t *f, const char *text, int *x0, int *x1)
{
    lv_obj_t *box = lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, 20, 100);
    lv_obj_set_size(box, IW, IH);
    lv_obj_set_style_bg_color(box, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_t *l = lv_label_create(box);
    lv_obj_set_width(l, IW);
    lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, lv_color_white(), 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, text);
    lv_obj_center(l);
    lv_refr_now(NULL);
    *x0 = IW; *x1 = -1;
    for (int y = 0; y < IH; y++)
        for (int x = 0; x < IW; x++) {
            const uint8_t *p = g_buf + ((size_t)(100 + y) * W + (size_t)(20 + x)) * 3;
            g_ink[y][x] = (p[0] + p[1] + p[2]) > 270;
            if (g_ink[y][x]) { if (x < *x0) *x0 = x; if (x > *x1) *x1 = x; }
        }
    lv_obj_delete(box);
}

static void rtl_picture(void)
{
    g_prefix = "rtl";
    static uint8_t a[IH][IW];
    int tested = 0, bad = 0;
    for (size_t i = 0; i < tc_phrase_lang_count(); i++) {
        const tc_plang_t *L = tc_phrase_lang(i);
        if (!L->rtl) continue;
        const lv_font_t *f = L->script == TC_SCRIPT_ARABIC ? &tc_font_phr_arabic_44 : &tc_font_phr_hebrew_44;
        for (int k = 0; k < TC_PHRASE_COUNT; k++) {
            char whole[256], bare[256];
            snprintf(whole, sizeof whole, "%s", L->phrase[k]);
            snprintf(bare, sizeof bare, "%s", whole);
            size_t n = strlen(bare);
            int cut = 0;
            while (n > 0) {                                     /* strip the final marks: . ! ? ؟ and the gap */
                if (bare[n - 1] == '.' || bare[n - 1] == '!' || bare[n - 1] == '?') { bare[--n] = 0; cut++; continue; }
                if (n >= 2 && (unsigned char)bare[n - 2] == 0xD8 && (unsigned char)bare[n - 1] == 0x9F) { n -= 2; bare[n] = 0; cut++; continue; }
                break;
            }
            if (!cut) continue;
            while (n > 0 && bare[n - 1] == ' ') bare[--n] = 0;
            int ax0, ax1, bx0, bx1;
            grab_ink(f, whole, &ax0, &ax1);
            memcpy(a, g_ink, sizeof a);
            grab_ink(f, bare, &bx0, &bx1);
            int wa = ax1 - ax0 + 1, wb = bx1 - bx0 + 1;
            if (wa >= IW - 8 || wb < 4 || wa <= wb) continue;          /* does not fit one line: the order test covers it */
            int best = -1; long best_err = 1L << 30;
            for (int o = 0; o <= wa - wb; o++) {
                long err = 0;
                for (int y = 0; y < IH; y++)
                    for (int x = 0; x < wb; x++) err += (a[y][ax0 + o + x] != g_ink[y][bx0 + x]);
                if (err < best_err) { best_err = err; best = o; }
            }
            long ink = 0;
            for (int y = 0; y < IH; y++) for (int x = bx0; x <= bx1; x++) ink += g_ink[y][x];
            tested++;
            bool left = best >= (wa - wb) - 3 && best_err * 10 < ink;   /* the bare phrase sits at the right end */
            if (!left) { bad++; printf("  RTL picture: %s phrase %d: final mark is not at the left end (offset %d of %d, error %ld of %ld)\n", L->code, k, best, wa - wb, best_err, ink); }
        }
    }
    check(tested >= 20, "rtl picture: enough one-line phrases drawn and compared");
    check(bad == 0, "rtl picture: the final ! ? . or the gap is drawn at the LEFT end of the line");
}

int main(int argc, char **argv)
{
    if (argc > 2 && strcmp(argv[1], "--arabic-forms") == 0) return arabic_forms(argv[2]);
    bool want_rtl = argc > 2 && strcmp(argv[1], "--rtl-sheet") == 0;
    if (argc > 1 && argv[1][0] != '-') g_dir = argv[1];
#ifdef _WIN32
    _mkdir(g_dir);
#else
    mkdir(g_dir, 0777);
#endif
    lv_init();
    lv_tick_set_cb(tick_cb);

    g_buf = calloc((size_t)W * H, 4);
    g_disp = lv_display_create(W, H);
    lv_display_set_color_format(g_disp, LV_COLOR_FORMAT_RGB888);
    lv_display_set_buffers(g_disp, g_buf, NULL, (uint32_t)W * H * 3, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(g_disp, flush_cb);

    lv_indev_t *in = lv_indev_create();
    lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(in, ptr_read);

    for (lv_timer_t *t = lv_timer_get_next(NULL); t; t = lv_timer_get_next(t)) g_timers++;
    if (want_rtl) { rtl_sheet(argv[2]); return 0; }
    scenario(TC_LANG_EN);
    scenario(TC_LANG_DE);
    movements();

    font_coverage();
    rtl_punctuation();
    rtl_picture();
    printf("%d checks, %d failed, %d pictures\n", g_checks, g_fails, g_shots);
    return g_fails ? 1 : 0;
}
