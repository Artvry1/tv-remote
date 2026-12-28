/* universal_tv_remote.c
 * Universal TV Remote for Flipper Zero (Momentum / OFW / Unleashed)
 *
 * Controls:
 *   OK          - send signal + brand overlay
 *   OK (long)   - brute-force all protocol variants
 *   LEFT/RIGHT  - cycle protocol variant
 *   UP/DOWN     - move cursor
 *   LEFT/RIGHT/UP/DOWN long - change page
 *   BACK        - exit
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

#define SCR_W       128
#define SCR_H       64
#define HDR_H       9
#define TICK_MS     80

#define GRID_COLS   4
#define GRID_MAX    12
#define BTN_W       30
#define BTN_H       17
#define GAP         1
#define GX0         1
#define GY0         (HDR_H + 1)

/* ---- View model ---- */
typedef struct {
    uint8_t page;
    uint8_t cursor;
    uint8_t btn_idx;
    uint8_t sig_idx;
    bool    sending;
    bool    brute_force;
    uint8_t send_idx;
    uint8_t send_total;
    uint8_t anim_tick;
} TVRemoteModel;

/* ---- App ---- */
typedef struct {
    View*             view;
    ViewDispatcher*   dispatcher;
    Gui*              gui;
    NotificationApp*  notif;
} TVRemoteApp;

/* ---- Helpers ---- */
static uint8_t page_btns(uint8_t page, uint8_t* out, uint8_t max) {
    uint8_t n = 0;
    for(uint8_t i = 0; i < REMOTE_BUTTON_COUNT && n < max; i++) {
        if(remote_buttons[i].page == page) out[n++] = i;
    }
    return n;
}

static void ir_send_one(const IRSignal* sig) {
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

/* ---- Drawing ---- */
static void draw_hdr(Canvas* cv, uint8_t page, uint8_t sidx, uint8_t scnt) {
    canvas_set_color(cv, ColorBlack);
    canvas_draw_box(cv, 0, 0, SCR_W, HDR_H);
    canvas_set_color(cv, ColorWhite);
    canvas_set_font(cv, FontSecondary);
    char buf[20];
    uint8_t p = 0;
    const char* pn = page_names[page];
    while(*pn && p < 12) { buf[p++] = *pn++; }
    if(scnt > 1) {
        buf[p++] = ' '; buf[p++] = 'S';
        buf[p++] = (char)('1' + sidx);
        buf[p++] = '/';
        buf[p++] = (char)('0' + scnt);
    }
    buf[p] = 0;
    uint8_t tw = canvas_string_width(cv, buf);
    canvas_draw_str(cv, (SCR_W - tw) / 2, HDR_H - 2, buf);
}

static void draw_btn(Canvas* cv, uint8_t x, uint8_t y,
                     uint8_t w, uint8_t h, const char* label, bool sel) {
    canvas_set_font(cv, FontSecondary);
    if(sel) {
        canvas_set_color(cv, ColorBlack);
        canvas_draw_rbox(cv, x, y, w, h, 3);
        canvas_set_color(cv, ColorWhite);
    } else {
        canvas_set_color(cv, ColorBlack);
        canvas_draw_rframe(cv, x, y, w, h, 3);
    }
    uint8_t lw = canvas_string_width(cv, label);
    canvas_draw_str(cv, x + (w - lw) / 2, y + (h + 7) / 2, label);
}

static void draw_grid(Canvas* cv, const TVRemoteModel* m) {
    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(m->page, indices, GRID_MAX);
    for(uint8_t i = 0; i < n && i < GRID_MAX; i++) {
        uint8_t row = i / GRID_COLS;
        uint8_t col = i % GRID_COLS;
        uint8_t bx = GX0 + col * (BTN_W + GAP);
        uint8_t by = GY0 + row * (BTN_H + GAP);
        bool sel = (indices[i] == m->btn_idx);
        draw_btn(cv, bx, by, BTN_W, BTN_H, remote_buttons[indices[i]].label, sel);
    }
}

static void draw_dots(Canvas* cv, uint8_t cur) {
    uint8_t dw = 3, gap = 2;
    uint8_t tw = NUM_PAGES * (dw + gap) - gap;
    uint8_t x0 = (SCR_W - tw) / 2;
    uint8_t dy = SCR_H - dw - 1;
    for(uint8_t i = 0; i < NUM_PAGES; i++) {
        uint8_t dx = x0 + i * (dw + gap);
        canvas_set_color(cv, ColorBlack);
        if(i == cur) canvas_draw_box(cv, dx, dy, dw, dw);
        else canvas_draw_frame(cv, dx, dy, dw, dw);
    }
}

static void draw_sending(Canvas* cv, const TVRemoteModel* m) {
    canvas_set_color(cv, ColorBlack);
    canvas_draw_box(cv, 0, 0, SCR_W, SCR_H);
    canvas_set_color(cv, ColorWhite);
    elements_bold_rounded_frame(cv, 2, 2, SCR_W - 4, SCR_H - 4);
    canvas_set_font(cv, FontPrimary);

    const char* lbl = "SENDING";
    const char* brand = "???";
    const char* proto = "IR";
    if(m->btn_idx < REMOTE_BUTTON_COUNT) {
        const RemoteButton* b = &remote_buttons[m->btn_idx];
        lbl = b->label;
        if(m->send_idx < b->sig_count) {
            brand = b->signals[m->send_idx].brand;
            proto = b->signals[m->send_idx].protocol;
        }
    }

    uint8_t lw = canvas_string_width(cv, lbl);
    canvas_draw_str(cv, (SCR_W - lw) / 2, 14, lbl);

    uint8_t bw = canvas_string_width(cv, brand);
    canvas_draw_str(cv, (SCR_W - bw) / 2, 32, brand);

    float prog = (m->send_total > 0) ? (float)(m->send_idx + 1) / (float)m->send_total : 0.0f;
    elements_progress_bar(cv, 8, 40, SCR_W - 16, prog);

    canvas_set_font(cv, FontSecondary);
    char cnt[12];
    snprintf(cnt, sizeof(cnt), "%d/%d", m->send_idx + 1, m->send_total);
    uint8_t cw = canvas_string_width(cv, cnt);
    canvas_draw_str(cv, (SCR_W - cw) / 2, 55, cnt);

    uint8_t pw = canvas_string_width(cv, proto);
    canvas_draw_str(cv, (SCR_W - pw) / 2, SCR_H - 4, proto);
}

/* ---- Render ---- */
static void tv_render(Canvas* cv, void* ctx) {
    TVRemoteModel* m = (TVRemoteModel*)ctx;
    canvas_clear(cv);

    if(m->sending) {
        draw_sending(cv, m);
        return;
    }

    uint8_t scnt = 1, sidx = 0;
    if(m->btn_idx < REMOTE_BUTTON_COUNT) {
        scnt = remote_buttons[m->btn_idx].sig_count;
        sidx = m->sig_idx;
    }
    draw_hdr(cv, m->page, sidx, scnt);
    draw_grid(cv, m);
    draw_dots(cv, m->page);
}

/* ---- Navigation ---- */
static void nav_cursor(TVRemoteModel* m, int8_t dx, int8_t dy) {
    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(m->page, indices, GRID_MAX);
    if(!n) return;
    uint8_t rows = (n + GRID_COLS - 1) / GRID_COLS;
    int8_t cr = m->cursor / GRID_COLS;
    int8_t cc = m->cursor % GRID_COLS;
    int8_t nr = cr + dy, nc = cc + dx;
    if(nr < 0) nr = 0;
    if(nr >= (int8_t)rows) nr = rows - 1;
    if(nc < 0) nc = 0;
    if(nc >= GRID_COLS) nc = GRID_COLS - 1;
    uint8_t new_c = (uint8_t)nr * GRID_COLS + (uint8_t)nc;
    if(new_c >= n) new_c = n - 1;
    m->cursor = new_c;
    m->btn_idx = indices[m->cursor];
    m->sig_idx = 0;
}

static void nav_page(TVRemoteModel* m, int8_t delta) {
    int8_t np = (int8_t)m->page + delta;
    if(np < 0) np = NUM_PAGES - 1;
    if(np >= NUM_PAGES) np = 0;
    m->page = (uint8_t)np;
    m->cursor = 0;
    m->sig_idx = 0;
    uint8_t indices[GRID_MAX];
    uint8_t n = page_btns(m->page, indices, GRID_MAX);
    m->btn_idx = n ? indices[0] : 0;
}

static void nav_sig(TVRemoteModel* m, int8_t delta) {
    if(m->btn_idx >= REMOTE_BUTTON_COUNT) return;
    const RemoteButton* b = &remote_buttons[m->btn_idx];
    if(b->sig_count <= 1) return;
    int8_t si = (int8_t)m->sig_idx + delta;
    if(si < 0) si = (int8_t)b->sig_count - 1;
    if(si >= (int8_t)b->sig_count) si = 0;
    m->sig_idx = (uint8_t)si;
    ir_send_one(&b->signals[m->sig_idx]);
}

/* ---- Tick (animation) ---- */
static void tv_tick(void* ctx) {
    TVRemoteApp* app = (TVRemoteApp*)ctx;
    if(!app || !app->view) return;

    TVRemoteModel* m = view_get_model(app->view);
    if(!m->sending) {
        view_commit_model(app->view, false);
        return;
    }

    m->anim_tick++;

    if(m->btn_idx >= REMOTE_BUTTON_COUNT) {
        m->sending = false;
        view_commit_model(app->view, false);
        return;
    }

    const RemoteButton* b = &remote_buttons[m->btn_idx];

    if(m->brute_force) {
        if(m->anim_tick >= 3) {
            m->anim_tick = 0;
            m->send_idx++;
            if(m->send_idx >= b->sig_count) {
                m->sending = false;
                m->sig_idx = 0;
                notification_message(app->notif, &sequence_blink_green_10);
            } else {
                ir_send_one(&b->signals[m->send_idx]);
            }
        }
    } else {
        if(m->anim_tick >= 18) {
            m->sending = false;
        }
    }

    view_commit_model(app->view, false);
}

/* ---- Input ---- */
static bool tv_input(InputEvent* event, void* ctx) {
    TVRemoteApp* app = (TVRemoteApp*)ctx;
    if(!app || !app->view) return false;

    TVRemoteModel* m = view_get_model(app->view);
    bool consumed = false;

    /* Dismiss overlay on any key */
    if(m->sending) {
        if(event->type == InputTypeShort || event->type == InputTypeLong) {
            m->sending = false;
            consumed = true;
            if(event->key == InputKeyBack) {
                view_dispatcher_stop(app->dispatcher);
            }
        }
        view_commit_model(app->view, false);
        return consumed;
    }

    if(event->type == InputTypeShort || event->type == InputTypeRepeat ||
       event->type == InputTypeLong) {

        switch(event->key) {
        case InputKeyOk:
            if(event->type == InputTypeShort) {
                if(m->btn_idx < REMOTE_BUTTON_COUNT) {
                    const RemoteButton* b = &remote_buttons[m->btn_idx];
                    ir_send_one(&b->signals[m->sig_idx]);
                    notification_message(app->notif, &sequence_single_vibro);
                    m->sending = true;
                    m->brute_force = false;
                    m->send_idx = m->sig_idx;
                    m->send_total = 1;
                    m->anim_tick = 0;
                }
                consumed = true;
            } else if(event->type == InputTypeLong) {
                if(m->btn_idx < REMOTE_BUTTON_COUNT) {
                    const RemoteButton* b = &remote_buttons[m->btn_idx];
                    ir_send_one(&b->signals[0]);
                    notification_message(app->notif, &sequence_single_vibro);
                    m->sending = true;
                    m->brute_force = true;
                    m->send_idx = 0;
                    m->send_total = b->sig_count;
                    m->anim_tick = 0;
                }
                consumed = true;
            }
            break;

        case InputKeyUp:
            if(event->type == InputTypeLong) nav_page(m, -1);
            else nav_cursor(m, 0, -1);
            consumed = true;
            break;

        case InputKeyDown:
            if(event->type == InputTypeLong) nav_page(m, +1);
            else nav_cursor(m, 0, +1);
            consumed = true;
            break;

        case InputKeyLeft:
            if(event->type == InputTypeLong) nav_page(m, -1);
            else nav_sig(m, -1);
            consumed = true;
            break;

        case InputKeyRight:
            if(event->type == InputTypeLong) nav_page(m, +1);
            else nav_sig(m, +1);
            consumed = true;
            break;

        case InputKeyBack:
            if(event->type == InputTypeShort) {
                view_dispatcher_stop(app->dispatcher);
                consumed = true;
            }
            break;

        default: break;
        }
    }

    view_commit_model(app->view, false);
    return consumed;
}

/* ---- Entry point ---- */
int32_t universal_tv_remote_app(void* p) {
    UNUSED(p);

    TVRemoteApp* app = malloc(sizeof(TVRemoteApp));
    memset(app, 0, sizeof(TVRemoteApp));

    app->gui = furi_record_open(RECORD_GUI);
    app->notif = furi_record_open(RECORD_NOTIFICATION);

    /* View */
    app->view = view_alloc();
    view_allocate_model(app->view, ViewModelTypeLocking, sizeof(TVRemoteModel));

    TVRemoteModel* m = view_get_model(app->view);
    m->page = 0;
    m->cursor = 0;
    m->btn_idx = 0;
    m->sig_idx = 0;
    m->sending = false;
    m->brute_force = false;
    m->send_idx = 0;
    m->send_total = 0;
    m->anim_tick = 0;
    view_commit_model(app->view, false);

    view_set_draw_callback(app->view, tv_render);
    view_set_input_callback(app->view, tv_input);
    view_set_context(app->view, app);

    /* Dispatcher */
    app->dispatcher = view_dispatcher_alloc();
    view_dispatcher_set_event_callback_context(app->dispatcher, app);
    view_dispatcher_set_tick_event_callback(app->dispatcher, tv_tick, TICK_MS);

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
