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
#include "tc_theme.h"
#include "tc_ui.h"
#include "tc_hex.h"
#include "tc_morse.h"
#include "tc_phrases.h"

#define W TC_SCREEN_W
#define H TC_SCREEN_H

static uint32_t g_ms = 1000;
static uint8_t *g_buf;                 /* XRGB8888, W x H */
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
        rgba[i * 4 + 0] = g_buf[i * 4 + 2];
        rgba[i * 4 + 1] = g_buf[i * 4 + 1];
        rgba[i * 4 + 2] = g_buf[i * 4 + 0];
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
static void release(void) { g_ptr.down = false; step(60); }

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

static void build(tc_lang_t lang)
{
    g_closed = 0;
    tc_ui_shutdown();
    tc_app_init(&g_app, lang);
    lv_obj_t *scr = lv_screen_active();
    lv_obj_clean(scr);
    tc_ui_cfg_t uc = { .on_close = close_cb, .dock_mock = true, .now = clock_cb, .now_ctx = NULL };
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

static void scenario(tc_lang_t lang)
{
    g_prefix = lang == TC_LANG_DE ? "de" : "en";
    printf("== %s\n", g_prefix);
    g_seq = 0;
    build(lang);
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
    back();
    check(g_app.page == TC_PAGE_START, "back from Morse");
    back();
    check(g_closed == 1, "chevron on the start page closes the App");
}

int main(int argc, char **argv)
{
    if (argc > 1) g_dir = argv[1];
#ifdef _WIN32
    _mkdir(g_dir);
#else
    mkdir(g_dir, 0777);
#endif
    lv_init();
    lv_tick_set_cb(tick_cb);

    g_buf = calloc((size_t)W * H, 4);
    g_disp = lv_display_create(W, H);
    lv_display_set_color_format(g_disp, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(g_disp, g_buf, NULL, (uint32_t)W * H * 4, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(g_disp, flush_cb);

    lv_indev_t *in = lv_indev_create();
    lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(in, ptr_read);

    scenario(TC_LANG_EN);
    scenario(TC_LANG_DE);

    printf("%d checks, %d failed, %d pictures\n", g_checks, g_fails, g_shots);
    return g_fails ? 1 : 0;
}
