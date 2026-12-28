/* universal_tv_remote.c
 * Universal TV Remote for Flipper Zero (Momentum / OFW / Unleashed)
 *
 * Controls:
 *   OK          - send signal (current protocol variant)
 *   OK (long)   - brute-force: fire ALL protocol variants in sequence
 *   LEFT/RIGHT  - cycle protocol variants for current button
 *   UP/DOWN     - move cursor in button grid
 *   LEFT (long) - previous page
 *   RIGHT (long)- next page
 *   BACK        - exit
 *
 * 8 pages, 57 buttons, up to 12 IR protocol variants per button.
 * POWER: Samsung32, RC5, SIRC, NEC, RC6, NECext - cycles all major brands.
 * Signals from 741 real IR remote profiles.
 */

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <gui/canvas.h>
#include <gui/elements.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>
#include <input/input.h>
#include <notification/notification_messages.h>
#include <infrared.h>
#include <infrared_transmit.h>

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

/* ---- View model ---- */
typedef struct {
    uint8_t page;
    uint8_t cursor;
    uint8_t btn_idx;
    uint8_t sig_idx;
    uint8_t flash_cnt;
} TVRemoteModel;

/* ---- App context ---- */
typedef struct {
    View*             view;
    ViewDispatcher*   dispatcher;
    Gui*              gui;
    NotificationApp*  notif;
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
static void ir_send_signal(const IRSignal* sig) {
    InfraredProtocol proto = infrared_get_protocol_by_name(sig->protocol);
    if(proto == InfraredProtocolUnknown) return;

    InfraredMessage msg = {
        .protocol = proto,
        .address  = sig->address,
        .command  = sig->command,
        .repeat   = false,
    };
    infrared_send(&msg, 1);
}

static void send_btn(const TVRemoteModel* m) {
    if(m->btn_idx >= REMOTE_BUTTON_COUNT) return;
    const RemoteButton* b = &remote_buttons[m->btn_idx];
    uint8_t si = (m->sig_idx < b->sig_count) ? m->sig_idx : 0;
    ir_send_signal(&b->signals[si]);
}

static void send_all_variants(uint8_t btn_idx) {
    if(btn_idx >= REMOTE_BUTTON_COUNT) return;
    const RemoteButton* b = &remote_buttons[btn_idx];
    for(uint8_t s = 0; s < b->sig_count; s++) {
        ir_send_signal(&b->signals[s]);
        furi_delay_ms(50);
    }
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
    canvas_draw_str(cv, (SCR_W - tw) / 2, HDR_H - 2, buf);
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
    canvas_draw_str(cv, x + (w - lw) / 2, y + (h + 8) / 2, label);
}

static void draw_dots(Canvas* cv, uint8_t cur) {
    uint8_t dw = 3, gap = 2;
    uint8_t total_w = NUM_PAGES * (dw + gap) - gap;
    uint8_t x0 = (SCR_W - total_w) / 2;
    uint8_t dy = SCR_H - dw - 1;
    for(uint8_t i = 0; i < NUM_PAGES; i++) {
        uint8_t dx = x0 + i * (dw + gap);
        canvas_set_color(cv, ColorBlack);
        if(i == cur)
            canvas_draw_box(cv, dx, dy, dw, dw);
        else
            canvas_draw_frame(cv, dx, dy, dw, dw);
    }
}

static void draw_flash(Canvas* cv) {
    canvas_set_color(cv, ColorWhite);
    canvas_draw_box(cv, SCR_W - 15, 1, 14, HDR_H - 2);
    canvas_set_color(cv, ColorBlack);
    canvas_draw_str(cv, SCR_W - 14, HDR_H - 2, ">>>");
}

/* ---- Render ---- */
static void tv_render(Canvas* cv, void* ctx) {
    TVRemoteModel* m = (TVRemoteModel*)ctx;
    canvas_clear(cv);

    uint8_t scnt = 1, sidx = 0;
    if(m->btn_idx < REMOTE_BUTTON_COUNT) {
        scnt = remote_buttons[m->btn_idx].sig_count;
        sidx = m->sig_idx;
    }

    draw_header(cv, m->page, sidx, scnt);
    if(m->flash_cnt > 0) draw_flash(cv);

    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(m->page, indices, GRID_MAX);

    for(uint8_t i = 0; i < n; i++) {
        uint8_t row = i / GRID_COLS;
        uint8_t col = i % GRID_COLS;
        uint8_t bx  = GX0 + col * (BTN_W + GAP);
        uint8_t by  = GY0 + row * (BTN_H + GAP);
        uint8_t bi  = indices[i];
        bool    sel = (bi == m->btn_idx);
        draw_btn(cv, bx, by, BTN_W, BTN_H, remote_buttons[bi].label, sel);
    }

    draw_dots(cv, m->page);
}

/* ---- Navigation ---- */
static void cursor_move(TVRemoteModel* m, int8_t dx, int8_t dy) {
    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(m->page, indices, GRID_MAX);
    if(!n) return;

    uint8_t rows = (n + GRID_COLS - 1) / GRID_COLS;
    int8_t cr = m->cursor / GRID_COLS;
    int8_t cc = m->cursor % GRID_COLS;
    int8_t nr = cr + dy;
    int8_t nc = cc + dx;

    if(nr < 0) nr = 0;
    if(nr >= (int8_t)rows) nr = rows - 1;
    if(nc < 0) nc = 0;
    if(nc >= GRID_COLS) nc = GRID_COLS - 1;

    uint8_t new_c = nr * GRID_COLS + nc;
    if(new_c >= n) new_c = n - 1;

    m->cursor  = new_c;
    m->btn_idx = indices[m->cursor];
    m->sig_idx = 0;
}

static void page_change(TVRemoteModel* m, int8_t delta) {
    int8_t np = (int8_t)m->page + delta;
    if(np < 0) np = NUM_PAGES - 1;
    if(np >= NUM_PAGES) np = 0;
    m->page    = (uint8_t)np;
    m->cursor  = 0;
    m->sig_idx = 0;

    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(m->page, indices, GRID_MAX);
    m->btn_idx = n ? indices[0] : 0;
}

static void sig_cycle(TVRemoteModel* m, int8_t delta) {
    if(m->btn_idx >= REMOTE_BUTTON_COUNT) return;
    const RemoteButton* b = &remote_buttons[m->btn_idx];
    if(b->sig_count <= 1) return;

    int8_t si = (int8_t)m->sig_idx + delta;
    if(si < 0) si = b->sig_count - 1;
    if(si >= (int8_t)b->sig_count) si = 0;
    m->sig_idx = (uint8_t)si;
    send_btn(m);
}

/* ---- Input callback ----
 * Momentum signature: bool (*)(InputEvent*, void*)
 * Return true if event consumed, false to pass through.
 */
static bool tv_input(InputEvent* event, void* ctx) {
    TVRemoteApp* app = (TVRemoteApp*)ctx;
    bool consumed = false;

    with_view_model(
        app->view, TVRemoteModel * m, {

        if(m->flash_cnt > 0) m->flash_cnt--;

        if(event->type == InputTypeShort || event->type == InputTypeRepeat ||
           event->type == InputTypeLong) {

            switch(event->key) {

            case InputKeyOk:
                if(event->type == InputTypeShort) {
                    send_btn(m);
                    m->flash_cnt = 5;
                    notification_message(app->notif, &sequence_single_vibro);
                    consumed = true;
                } else if(event->type == InputTypeLong) {
                    send_all_variants(m->btn_idx);
                    notification_message(app->notif, &sequence_blink_green_10);
                    consumed = true;
                } else { /* Repeat */
                    send_btn(m);
                    m->flash_cnt = 5;
                    consumed = true;
                }
                break;

            case InputKeyUp:
                if(event->type == InputTypeShort || event->type == InputTypeRepeat) {
                    cursor_move(m, 0, -1);
                    consumed = true;
                } else if(event->type == InputTypeLong) {
                    page_change(m, -1);
                    consumed = true;
                }
                break;

            case InputKeyDown:
                if(event->type == InputTypeShort || event->type == InputTypeRepeat) {
                    cursor_move(m, 0, +1);
                    consumed = true;
                } else if(event->type == InputTypeLong) {
                    page_change(m, +1);
                    consumed = true;
                }
                break;

            case InputKeyLeft:
                if(event->type == InputTypeShort || event->type == InputTypeRepeat) {
                    sig_cycle(m, -1);
                    consumed = true;
                } else if(event->type == InputTypeLong) {
                    page_change(m, -1);
                    consumed = true;
                }
                break;

            case InputKeyRight:
                if(event->type == InputTypeShort || event->type == InputTypeRepeat) {
                    sig_cycle(m, +1);
                    consumed = true;
                } else if(event->type == InputTypeLong) {
                    page_change(m, +1);
                    consumed = true;
                }
                break;

            case InputKeyBack:
                if(event->type == InputTypeShort) {
                    view_dispatcher_stop(app->dispatcher);
                    consumed = true;
                }
                break;

            default:
                break;
            }
        }

    }, true);

    return consumed;
}

/* ---- Entry point ---- */
int32_t universal_tv_remote_app(void* p) {
    UNUSED(p);

    TVRemoteApp* app = malloc(sizeof(TVRemoteApp));
    app->gui   = furi_record_open(RECORD_GUI);
    app->notif = furi_record_open(RECORD_NOTIFICATION);

    /* View + model */
    app->view = view_alloc();
    view_allocate_model(app->view, ViewModelTypeLocking, sizeof(TVRemoteModel));

    TVRemoteModel* m = view_get_model(app->view);
    m->page      = 0;
    m->cursor    = 0;
    m->btn_idx   = 0;  /* POWER */
    m->sig_idx   = 0;
    m->flash_cnt = 0;
    view_commit_model(app->view, false);

    view_set_draw_callback(app->view, tv_render);
    view_set_input_callback(app->view, tv_input);
    view_set_context(app->view, app);

    /* Dispatcher */
    app->dispatcher = view_dispatcher_alloc();
    view_dispatcher_attach_to_gui(app->dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_add_view(app->dispatcher, 0, app->view);
    view_dispatcher_switch_to_view(app->dispatcher, 0);

    view_dispatcher_run(app->dispatcher);

    /* Cleanup */
    view_dispatcher_remove_view(app->dispatcher, 0);
    view_free(app->view);
    view_dispatcher_free(app->dispatcher);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);
    free(app);

    return 0;
}
