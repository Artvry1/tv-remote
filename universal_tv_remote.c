/* universal_tv_remote.c
 * Universal TV Remote for Flipper Zero
 *
 * Controls:
 *   OK          - send signal (current protocol variant)
 *   OK (long)   - brute-force: send ALL protocol variants in sequence
 *   LEFT/RIGHT  - cycle protocol variants for current button
 *   UP/DOWN     - move cursor in button grid
 *   LEFT (long) - previous page
 *   RIGHT (long)- next page
 *   BACK        - exit
 *
 * 8 pages, 57 buttons, up to 12 IR protocol variants per button.
 * POWER button: Samsung32, RC5, SIRC, NEC, RC6, NECext - cycles through
 * all major TV brand power-off codes.
 * Signals extracted from 741 real IR remote profiles.
 */

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <gui/elements.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>
#include <input/input.h>
#include <notification/notification_messages.h>
#include <infrared_worker/infrared_worker.h>

#include "signals_db.h"

/* ---- Layout ---- */
#define SCR_W       128
#define SCR_H       64
#define HDR_H       10
#define GRID_COLS   4
#define GRID_ROWS   2
#define GRID_MAX    (GRID_COLS * GRID_ROWS)

#define BTN_W       30
#define BTN_H       22
#define GAP         1
#define GX0         1
#define GY0         (HDR_H + 1)

/* ---- App state ---- */
typedef struct {
    View*             view;
    ViewDispatcher*   dispatcher;
    Gui*              gui;
    NotificationApp*  notif;
    InfraredWorker*   ir_worker;

    uint8_t page;
    uint8_t cursor;
    uint8_t btn_idx;
    uint8_t sig_idx;
    uint8_t flash_cnt;
} TVRemoteApp;

/* ---- Page helpers ---- */
static uint8_t page_btns(uint8_t page, uint8_t* out, uint8_t max) {
    uint8_t n = 0;
    for(uint8_t i = 0; i < REMOTE_BUTTON_COUNT && n < max; i++) {
        if(remote_buttons[i].page == page)
            out[n++] = i;
    }
    return n;
}

/* ---- IR send ---- */
static void ir_send(TVRemoteApp* app, const IRSignal* sig) {
    if(!app->ir_worker) return;
    infrared_worker_send(
        app->ir_worker,
        sig->protocol,
        sig->address,
        sig->command,
        38000U
    );
    app->flash_cnt = 5;
    notification_message(app->notif, &sequence_single_vibro);
}

static void send_btn(TVRemoteApp* app) {
    if(app->btn_idx >= REMOTE_BUTTON_COUNT) return;
    const RemoteButton* b = &remote_buttons[app->btn_idx];
    uint8_t si = (app->sig_idx < b->sig_count) ? app->sig_idx : 0;
    ir_send(app, &b->signals[si]);
}

/* Brute-force: fire every protocol variant with 50ms gap */
static void send_all_variants(TVRemoteApp* app) {
    if(app->btn_idx >= REMOTE_BUTTON_COUNT) return;
    const RemoteButton* b = &remote_buttons[app->btn_idx];
    for(uint8_t s = 0; s < b->sig_count; s++) {
        ir_send(app, &b->signals[s]);
        furi_delay_ms(50);
    }
    notification_message(app->notif, &sequence_blink_green_10);
}

/* ---- Navigation ---- */
static void cursor_move(TVRemoteApp* app, int8_t dx, int8_t dy) {
    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(app->page, indices, GRID_MAX);
    if(!n) return;

    uint8_t rows = (uint8_t)((n + GRID_COLS - 1) / GRID_COLS);
    int8_t cr = (int8_t)(app->cursor / GRID_COLS);
    int8_t cc = (int8_t)(app->cursor % GRID_COLS);
    int8_t nr = cr + dy;
    int8_t nc = cc + dx;

    if(nr < 0) nr = 0;
    if((uint8_t)nr >= rows) nr = (int8_t)rows - 1;
    if(nc < 0) nc = 0;
    if(nc >= GRID_COLS) nc = GRID_COLS - 1;

    uint8_t new_c = (uint8_t)((uint8_t)nr * GRID_COLS + (uint8_t)nc);
    if(new_c >= n) new_c = (uint8_t)n - 1;

    app->cursor  = new_c;
    app->btn_idx = indices[app->cursor];
    app->sig_idx = 0;
}

static void page_change(TVRemoteApp* app, int8_t delta) {
    int8_t np = (int8_t)app->page + delta;
    if(np < 0) np = (int8_t)NUM_PAGES - 1;
    if(np >= (int8_t)NUM_PAGES) np = 0;
    app->page    = (uint8_t)np;
    app->cursor  = 0;
    app->sig_idx = 0;

    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(app->page, indices, GRID_MAX);
    app->btn_idx = n ? indices[0] : 0;
}

static void sig_cycle(TVRemoteApp* app, int8_t delta) {
    if(app->btn_idx >= REMOTE_BUTTON_COUNT) return;
    const RemoteButton* b = &remote_buttons[app->btn_idx];
    if(b->sig_count <= 1) return;

    int8_t si = (int8_t)app->sig_idx + delta;
    if(si < 0) si = (int8_t)b->sig_count - 1;
    if(si >= (int8_t)b->sig_count) si = 0;
    app->sig_idx = (uint8_t)si;
    send_btn(app);
}

/* ---- Drawing ---- */

static void draw_header(Canvas* cv, uint8_t page, uint8_t sidx, uint8_t scnt) {
    canvas_set_color(cv, ColorBlack);
    canvas_draw_box(cv, 0, 0, SCR_W, HDR_H);
    canvas_set_color(cv, ColorWhite);

    char buf[20];
    uint8_t p = 0;
    const char* pn = page_names[page];
    while(*pn && p < 10) { buf[p] = *pn++; p++; }
    buf[p++] = ' ';
    if(scnt > 1) {
        buf[p++] = 'S';
        buf[p++] = (char)('1' + sidx);
        buf[p++] = '/';
        buf[p++] = (char)('0' + scnt);
    }
    buf[p] = '\0';

    uint8_t tw = canvas_string_width(cv, buf);
    canvas_draw_str(cv, (uint8_t)((SCR_W - tw) / 2), (uint8_t)(HDR_H - 2), buf);
}

static void draw_btn(Canvas* cv,
                     uint8_t x, uint8_t y,
                     uint8_t w, uint8_t h,
                     const char* label, bool sel) {
    if(sel) {
        canvas_set_color(cv, ColorBlack);
        canvas_draw_rbox(cv, x, y, w, h, 2);
        canvas_set_color(cv, ColorWhite);
    } else {
        canvas_set_color(cv, ColorBlack);
        canvas_draw_rframe(cv, x, y, w, h, 2);
    }
    uint8_t lw = canvas_string_width(cv, label);
    canvas_draw_str(cv, (uint8_t)(x + (w - lw) / 2), (uint8_t)(y + (h + 8) / 2), label);
}

static void draw_dots(Canvas* cv, uint8_t cur) {
    uint8_t dw = 3, gap = 2;
    uint8_t total_w = (uint8_t)(NUM_PAGES * (dw + gap) - gap);
    uint8_t x0 = (uint8_t)((SCR_W - total_w) / 2);
    uint8_t dy = (uint8_t)(SCR_H - dw - 1);
    for(uint8_t i = 0; i < NUM_PAGES; i++) {
        uint8_t dx = (uint8_t)(x0 + i * (dw + gap));
        canvas_set_color(cv, ColorBlack);
        if(i == cur)
            canvas_draw_box(cv, dx, dy, dw, dw);
        else
            canvas_draw_frame(cv, dx, dy, dw, dw);
    }
}

static void draw_flash(Canvas* cv) {
    canvas_set_color(cv, ColorWhite);
    canvas_draw_box(cv, (uint8_t)(SCR_W - 15), 1, 14, (uint8_t)(HDR_H - 2));
    canvas_set_color(cv, ColorBlack);
    canvas_draw_str(cv, (uint8_t)(SCR_W - 14), (uint8_t)(HDR_H - 2), ">>>");
}

/* ---- Render ---- */
static void render_cb(Canvas* cv, void* ctx) {
    TVRemoteApp* app = (TVRemoteApp*)ctx;
    canvas_clear(cv);

    uint8_t scnt = 1, sidx = 0;
    if(app->btn_idx < REMOTE_BUTTON_COUNT) {
        scnt = remote_buttons[app->btn_idx].sig_count;
        sidx = app->sig_idx;
    }

    draw_header(cv, app->page, sidx, scnt);
    if(app->flash_cnt > 0) draw_flash(cv);

    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(app->page, indices, GRID_MAX);

    for(uint8_t i = 0; i < n; i++) {
        uint8_t row = (uint8_t)(i / GRID_COLS);
        uint8_t col = (uint8_t)(i % GRID_COLS);
        uint8_t bx  = (uint8_t)(GX0 + col * (BTN_W + GAP));
        uint8_t by  = (uint8_t)(GY0 + row * (BTN_H + GAP));
        uint8_t bi  = indices[i];
        bool    sel = (bi == app->btn_idx);
        draw_btn(cv, bx, by, BTN_W, BTN_H, remote_buttons[bi].label, sel);
    }

    draw_dots(cv, app->page);
}

/* ---- Input ---- */
static void input_cb(View* view, InputEvent* event, void* ctx) {
    UNUSED(view);
    TVRemoteApp* app = (TVRemoteApp*)ctx;

    if(app->flash_cnt > 0) app->flash_cnt--;

    switch(event->type) {
    case InputTypeShort:
        switch(event->key) {
        case InputKeyOk:    send_btn(app);                              break;
        case InputKeyUp:    cursor_move(app, 0, -1);                    break;
        case InputKeyDown:  cursor_move(app, 0, +1);                    break;
        case InputKeyLeft:  sig_cycle(app, -1);                         break;
        case InputKeyRight: sig_cycle(app, +1);                         break;
        case InputKeyBack:  view_dispatcher_stop(app->dispatcher);      break;
        default: break;
        }
        break;

    case InputTypeLong:
        switch(event->key) {
        case InputKeyOk:    send_all_variants(app);                     break;
        case InputKeyLeft:  page_change(app, -1);                       break;
        case InputKeyRight: page_change(app, +1);                       break;
        case InputKeyUp:    page_change(app, -1);                       break;
        case InputKeyDown:  page_change(app, +1);                       break;
        default: break;
        }
        break;

    case InputTypeRepeat:
        switch(event->key) {
        case InputKeyOk:    send_btn(app);                              break;
        case InputKeyUp:    cursor_move(app, 0, -1);                    break;
        case InputKeyDown:  cursor_move(app, 0, +1);                    break;
        case InputKeyLeft:  cursor_move(app, -1, 0);                    break;
        case InputKeyRight: cursor_move(app, +1, 0);                    break;
        default: break;
        }
        break;

    default: break;
    }
}

/* ---- Flash timer callback ---- */
static void flash_timer_cb(void* ctx) {
    TVRemoteApp* app = (TVRemoteApp*)ctx;
    if(app->flash_cnt > 0) {
        app->flash_cnt--;
        gui_render(app->gui);
    }
}

/* ---- IR worker ---- */
static bool ir_init(TVRemoteApp* app) {
    app->ir_worker = infrared_worker_alloc();
    if(!app->ir_worker) return false;
    infrared_worker_set_frequency(app->ir_worker, 38000);
    infrared_worker_set_active(app->ir_worker, true);
    return true;
}

static void ir_deinit(TVRemoteApp* app) {
    if(app->ir_worker) {
        infrared_worker_set_active(app->ir_worker, false);
        infrared_worker_free(app->ir_worker);
        app->ir_worker = NULL;
    }
}

/* ---- Entry point ---- */
uint32_t universal_tv_remote_app(void* p) {
    UNUSED(p);

    TVRemoteApp* app = calloc(1, sizeof(TVRemoteApp));
    app->page      = 0;
    app->cursor    = 0;
    app->btn_idx   = 0;  /* POWER */
    app->sig_idx   = 0;
    app->flash_cnt = 0;

    app->gui   = furi_record_open(RECORD_GUI);
    app->notif = furi_record_open(RECORD_NOTIFICATION);

    ir_init(app);

    /* Custom canvas view */
    app->view = view_alloc();
    view_set_context(app->view, app);
    view_set_render(app->view, render_cb);
    view_set_input(app->view, input_cb);

    /* View dispatcher */
    app->dispatcher = view_dispatcher_alloc();
    view_dispatcher_attach_to_gui(
        app->dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_add_view(app->dispatcher, 0, app->view);
    view_dispatcher_switch_to_view(app->dispatcher, 0);

    /* Flash indicator timer */
    FuriTimer* flash_timer = furi_timer_alloc(
        flash_timer_cb, FuriTimerTypePeriodic, app);
    furi_timer_start(flash_timer, furi_ms_to_ticks(100));

    /* Run event loop */
    view_dispatcher_run(app->dispatcher);

    /* Cleanup */
    furi_timer_stop(flash_timer);
    furi_timer_free(flash_timer);
    ir_deinit(app);
    view_dispatcher_remove_view(app->dispatcher, 0);
    view_free(app->view);
    view_dispatcher_free(app->dispatcher);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);
    free(app);

    return 0;
}
