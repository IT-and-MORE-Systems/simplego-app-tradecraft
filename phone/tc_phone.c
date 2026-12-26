/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Tradecraft on the SimpleGo Phone (sg_app.h, SDK 2 or later): the page and what the
 * App keeps. It uses no network; while one of its signals flashes, the
 * automatic lock waits.
 */
#include "tc_phone.h"

#include <string.h>

#include "esp_heap_caps.h"
#include "lvgl.h"
#include "tc_app.h"
/* by path: ui/ holds the PC's lv_conf.h, which the Phone's build must not see */
#include "../ui/tc_ui.h"

#define SAVED_VERSION   1
#define SOS_APP_ID      "simplego.sos_light"
#define SIGNAL_TICK_MS  100

typedef struct {
    uint8_t version, hex_pace, hex_repeat, phrase_lang, phrase;
} saved_t;

typedef struct {
    tc_app_t app;
    const sg_app_page_host_t *h;
    lv_obj_t *scr;
    lv_timer_t *tick;
    bool awake;
    saved_t saved;              /* what the host has stored */
} page_t;

static uint32_t now_ms(void *ctx)
{
    page_t *p = ctx;
    return p->h->now_ms(p->h->ctx);
}

static void chevron(void *ctx)
{
    page_t *p = ctx;
    p->h->close(p->h->ctx);
}

static bool sos_offered(void *ctx)
{
    page_t *p = ctx;
    return p->h->app_offered(p->h->ctx, SOS_APP_ID);
}

static void sos_open(void *ctx)
{
    page_t *p = ctx;
    p->h->app_open(p->h->ctx, SOS_APP_ID);
}

/* a signal flashing: the screen must not lock under it */
static void signal_tick(lv_timer_t *t)
{
    page_t *p = lv_timer_get_user_data(t);
    /* a signal the user sees: not one under a page the host put over the App */
    bool on = tc_ui_signalling() && lv_obj_is_visible(p->scr);
    if (on == p->awake) return;
    p->awake = on;
    if (on) p->h->keep_awake(p->h->ctx);
    else p->h->release(p->h->ctx);
}

static void save(page_t *p)
{
    saved_t s = {
        .version = SAVED_VERSION,
        .hex_pace = p->app.hex_pace,
        .hex_repeat = p->app.hex_repeat,
        .phrase_lang = p->app.phrase_lang,
        .phrase = p->app.phrase,
    };
    /* written only when something changed: a lock closes the page, and a
     * write to flash would hold the lock screen back */
    if (memcmp(&s, &p->saved, sizeof(s)) != 0 && p->h->save(p->h->ctx, &s, sizeof(s))) p->saved = s;
}

static void load(page_t *p)
{
    saved_t s;
    size_t n = 0;
    if (!p->h->load(p->h->ctx, &s, sizeof(s), &n) || n != sizeof(s) || s.version != SAVED_VERSION) return;
    p->saved = s;
    tc_app_set_hex_pace(&p->app, s.hex_pace);
    p->app.hex_repeat = s.hex_repeat != 0;
    tc_app_set_phrase_lang(&p->app, s.phrase_lang);
    tc_app_set_phrase(&p->app, s.phrase);
}

static void ta_keyboard(lv_event_t *e)
{
    page_t *p = lv_event_get_user_data(e);
    p->h->keyboard(p->h->ctx, lv_event_get_target_obj(e));
}

static void text_field(void *ctx, lv_obj_t *ta)
{
    lv_obj_add_event_cb(ta, ta_keyboard, LV_EVENT_CLICKED, ctx);
}

#if SG_APP_SDK_VERSION >= 3
static void every_frame(void *ctx, bool on)
{
    page_t *p = ctx;
    p->h->every_frame(p->h->ctx, on);
}
#endif

static void *page_open(struct _lv_obj_t *parent, const sg_app_page_host_t *host, void *ctx)
{
    (void)ctx;
    page_t *p = heap_caps_calloc(1, sizeof(page_t), MALLOC_CAP_SPIRAM);
    if (!p) return NULL;
    p->h = host;
    p->scr = lv_obj_create(parent);
    tc_app_init(&p->app, host->lang == SG_APP_LANG_DE ? TC_LANG_DE : TC_LANG_EN);
    load(p);
    const tc_ui_cfg_t uc = {
        .on_close = chevron, .ctx = p, .now = now_ms, .now_ctx = p,
        .sos_offered = sos_offered, .sos_open = sos_open, .text_field = text_field,
#if SG_APP_SDK_VERSION >= 3
        .every_frame = every_frame,
#endif
    };
    tc_ui_create(p->scr, &p->app, &uc);
    /* the UI cleared the screen's style, its place and size with it */
    lv_obj_set_pos(p->scr, 0, 0);
    lv_obj_set_size(p->scr, SG_APP_PAGE_W, SG_APP_PAGE_H);
    p->tick = lv_timer_create(signal_tick, SIGNAL_TICK_MS, p);
    return p;
}

static void page_close(void *state, sg_app_page_why_t why, void *ctx)
{
    (void)why;                  /* a lock and a close forget the same */
    (void)ctx;
    page_t *p = state;
    save(p);
    if (p->tick) lv_timer_delete(p->tick);
    p->h->keyboard(p->h->ctx, NULL);
    if (p->awake) p->h->release(p->h->ctx);
    tc_ui_destroy();            /* the players stop, what was typed is overwritten */
    lv_obj_delete(p->scr);
    memset(p, 0, sizeof(*p));
    heap_caps_free(p);
}

static bool page_back(void *state, void *ctx)
{
    (void)state;
    (void)ctx;
    return tc_ui_back();
}

static const sg_hook_page_ops_t PAGE = {
    .flags = 0,                 /* GO's hold stays the host's */
    .open = page_open,
    .close = page_close,
    .back = page_back,
};

static const sg_hook_t HOOKS[] = {
    { SG_HOOK_PAGE, "S_TC_NAME", &PAGE, NULL },
};

/* what the Store says about it (each sentence true for this firmware) */
static const sg_app_info_t INFO = {
    .line_key = "S_TC_LINE",
    .about_key = "S_TC_ABOUT",
    .does = { "S_TC_D1", "S_TC_D2", "S_TC_D3", "S_TC_D4", "S_TC_D5", "S_TC_D6" },
    .news = { "S_TC_N1" },
    .date = 20261225,
    .category_key = "S_AP_C_REFERENCE",
    .scope_key = "S_AP_PROFILE",
    .scope_sub_key = "S_AP_THIS_PROF",
    .stored_key = "S_TC_STORED",
    .leaves_key = "S_TC_LEAVES",
    .sees_key = "S_AP_NOTHING",
    .use = { { SG_APP_USE_DOCK, "S_TC_U1" } },
    .know = { "S_TC_K1", "S_TC_K2", "S_TC_K3", "S_TC_K4" },
    .needs_key = "S_SOS_NEEDS",
    .offline_key = "S_AP_WORKS",
};

const sg_app_desc_t simplego_tradecraft_app = {
    .sdk_version = SG_APP_SDK_VERSION,
    .id = TC_PHONE_APP_ID,
    .name_key = "S_TC_NAME",
    .version = 1,
    .default_state = SG_APP_ABSENT,
    .deactivate_policy = SG_APP_STOP_KEEP_DATA,
    .hooks = HOOKS,
    .n_hooks = SG_APP_COUNT_OF(HOOKS),
    .remove_warning_key = "S_TC_LOST",
    .info = &INFO,
};
