/* universal_tv_remote.c
 * Universal TV Remote for Flipper Zero
 * UI styled after Flipper's built-in Infrared Universal Remote
 *
 * Layout (128x64):
 *   [HDR: page name + signal counter]
 *   [POWER ] [  UP  ] [VOL+] [MUTE]
 *   [BACK  ] [< OK >] [VOL-] [CH+]
 *   [MENU  ] [ DOWN ] [CH-  ] [SRC]
 *
 * On OK press: overlay with brand cycling + progress bar
 * On long OK: brute-force all variants with animation
 * LEFT/RIGHT: cycle signal variants
 * UP/DOWN: navigate
 * BACK: exit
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

/* Tick interval for animation (ms) */
#define TICK_MS     80

/* ---- View model ---- */
typedef struct {
    uint8_t page;
    uint8_t cursor;
    uint8_t btn_idx;
    uint8_t sig_idx;

    /* Sending state */
    bool    sending;
    bool    brute_force;       /* true = cycling all variants */
    uint8_t send_idx;          /* current variant being sent */
    uint8_t send_total;        /* total variants to try */
    uint8_t anim_tick;         /* animation frame counter */
    uint32_t last_send_ms;     /* timestamp of last send */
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

/* ---- Drawing: Header ---- */
static void draw_hdr(Canvas* cv, uint8_t page, uint8_t sidx, uint8_t scnt) {
    canvas_set_color(cv, ColorBlack);
    canvas_draw_box(cv, 0, 0, SCR_W, HDR_H);
    canvas_set_color(cv, ColorWhite);
    canvas_set_font(cv, FontSecondary);

    char buf[20];
    uint8_t p = 0;
    const char* pn = page_names[page];
    while(*pn && p < 12) { buf[p] = *pn++; p++; }
    if(scnt > 1) {
        buf[p++] = ' ';
        buf[p++] = 'S';
        buf[p++] = (char)('1' + sidx);
        buf[p++] = '/';
        buf[p++] = (char)('0' + scnt);
    }
    buf[p] = 0;

    uint8_t tw = canvas_string_width(cv, buf);
    canvas_draw_str(cv, (SCR_W - tw) / 2, HDR_H - 2, buf);
}

/* ---- Drawing: Button grid (Flipper-style rounded rects) ---- */
#define GRID_COLS   4
#define GRID_ROWS   3
#define GRID_MAX    12

#define BTN_W       30
#define BTN_H       17
#define GAP_X       1
#define GAP_Y       1
#define GX0         1
#define GY0         (HDR_H + 1)

static void draw_btn(Canvas* cv, uint8_t x, uint8_t y,
                     uint8_t w, uint8_t h,
                     const char* label, bool sel) {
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
        uint8_t bx  = GX0 + col * (BTN_W + GAP_X);
        uint8_t by  = GY0 + row * (BTN_H + GAP_Y);
        uint8_t bi  = indices[i];
        bool    sel = (bi == m->btn_idx);
        draw_btn(cv, bx, by, BTN_W, BTN_H, remote_buttons[bi].label, sel);
    }
}

/* ---- Drawing: Page dots ---- */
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

/* ---- Drawing: Sending overlay (Flipper universal remote style) ---- */
static void draw_sending(Canvas* cv, const TVRemoteModel* m) {
    /* Full screen black bg */
    canvas_set_color(cv, ColorBlack);
    canvas_draw_box(cv, 0, 0, SCR_W, SCR_H);

    /* Rounded frame */
    canvas_set_color(cv, ColorWhite);
    elements_bold_rounded_frame(cv, 2, 2, SCR_W - 4, SCR_H - 4);

    canvas_set_font(cv, FontPrimary);

    /* Title: button label */
    const char* btn_label = "SENDING";
    if(m->btn_idx < REMOTE_BUTTON_COUNT) {
        btn_label = remote_buttons[m->btn_idx].label;
    }
    uint8_t lw = canvas_string_width(cv, btn_label);
    canvas_draw_str(cv, (SCR_W - lw) / 2, 14, btn_label);

    /* Brand name - big, centered */
    canvas_set_font(cv, FontPrimary);
    const char* brand = "???";
    if(m->btn_idx < REMOTE_BUTTON_COUNT) {
        const RemoteButton* b = &remote_buttons[m->btn_idx];
        if(m->send_idx < b->sig_count) {
            brand = b->signals[m->send_idx].brand;
        }
    }

    uint8_t bw = canvas_string_width(cv, brand);
    canvas_draw_str(cv, (SCR_W - bw) / 2, 32, brand);

    /* Progress bar */
    uint8_t bar_x = 8;
    uint8_t bar_y = 40;
    uint8_t bar_w = SCR_W - 16;
    uint8_t bar_h = 6;

    float progress = 0.0f;
    if(m->send_total > 0) {
        progress = (float)(m->send_idx + 1) / (float)m->send_total;
    }
    elements_progress_bar(cv, bar_x, bar_y, bar_w, progress);

    /* Counter: "3/12" */
    canvas_set_font(cv, FontSecondary);
    char cnt[12];
    snprintf(cnt, sizeof(cnt), "%d/%d", m->send_idx + 1, m->send_total);
    uint8_t cw = canvas_string_width(cv, cnt);
    canvas_draw_str(cv, (SCR_W - cw) / 2, bar_y + bar_h + 9, cnt);

    /* Protocol name small */
    const char* proto = "IR";
    if(m->btn_idx < REMOTE_BUTTON_COUNT) {
        const RemoteButton* b = &remote_buttons[m->btn_idx];
        if(m->send_idx < b->sig_count) {
            proto = b->signals[m->send_idx].protocol;
        }
    }
    uint8_t pw = canvas_string_width(cv, proto);
    canvas_draw_str(cv, (SCR_W - pw) / 2, SCR_H - 5, proto);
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
    ir_send_one(&b->signals[m->sig_idx]);
}

/* ---- Start sending (enter overlay mode) ---- */
static void start_sending(TVRemoteModel* m, bool brute) {
    if(m->btn_idx >= REMOTE_BUTTON_COUNT) return;
    const RemoteButton* b = &remote_buttons[m->btn_idx];

    m->sending     = true;
    m->brute_force = brute;
    m->send_idx    = 0;
    m->send_total  = brute ? b->sig_count : 1;
    m->anim_tick   = 0;

    /* Send first signal immediately */
    ir_send_one(&b->signals[0]);
    notification_message(
        (NotificationApp*)m, &sequence_single_vibro);
}

/* ---- Tick: animate sending overlay ---- */
static void tv_tick(void* ctx) {
    TVRemoteApp* app = (TVRemoteApp*)ctx;

    with_view_model(app->view, TVRemoteModel * m, {

        if(!m->sending) return;

        m->anim_tick++;

        const RemoteButton* b = NULL;
        if(m->btn_idx < REMOTE_BUTTON_COUNT) {
            b = &remote_buttons[m->btn_idx];
        }
        if(!b) { m->sending = false; return; }

        if(m->brute_force) {
            /* Cycle through all variants */
            if(m->anim_tick >= 3) { /* every ~240ms move to next */
                m->anim_tick = 0;
                m->send_idx++;
                if(m->send_idx >= b->sig_count) {
                    /* Done - back to grid */
                    m->sending = false;
                    m->sig_idx = 0;
                    notification_message(
                        (NotificationApp*)app, &sequence_blink_green_10);
                    return;
                }
                ir_send_one(&b->signals[m->send_idx]);
            }
        } else {
            /* Single send: show overlay for ~1.5s then return */
            if(m->anim_tick >= 18) {
                m->sending = false;
                return;
            }
        }

    }, true);
}

/* ---- Input ---- */
static bool tv_input(InputEvent* event, void* ctx) {
    TVRemoteApp* app = (TVRemoteApp*)ctx;
    bool consumed = false;

    with_view_model(app->view, TVRemoteModel * m, {

        /* If sending, any key cancels and returns to grid */
        if(m->sending) {
            if(event->type == InputTypeShort || event->type == InputTypeLong) {
                m->sending = false;
                consumed = true;

                /* If BACK, also exit app */
                if(event->key == InputKeyBack) {
                    view_dispatcher_stop(app->dispatcher);
                }
                return;
            }
        }

        if(event->type == InputTypeShort || event->type == InputTypeRepeat ||
           event->type == InputTypeLong) {

            switch(event->key) {

            case InputKeyOk:
                if(event->type == InputTypeShort) {
                    /* Send single signal + show overlay */
                    start_sending(m, false);
                    consumed = true;
                } else if(event->type == InputTypeLong) {
                    /* Brute force all variants */
                    start_sending(m, true);
                    consumed = true;
                }
                break;

            case InputKeyUp:
                if(event->type == InputTypeLong) {
                    page_change(m, -1);
                } else {
                    cursor_move(m, 0, -1);
                }
                consumed = true;
                break;

            case InputKeyDown:
                if(event->type == InputTypeLong) {
                    page_change(m, +1);
                } else {
                    cursor_move(m, 0, +1);
                }
                consumed = true;
                break;

            case InputKeyLeft:
                if(event->type == InputTypeLong) {
                    page_change(m, -1);
                } else {
                    sig_cycle(m, -1);
                }
                consumed = true;
                break;

            case InputKeyRight:
                if(event->type == InputTypeLong) {
                    page_change(m, +1);
                } else {
                    sig_cycle(m, +1);
                }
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
    m->page       = 0;
    m->cursor     = 0;
    m->btn_idx    = 0;  /* POWER */
    m->sig_idx    = 0;
    m->sending    = false;
    m->brute_force = false;
    m->send_idx   = 0;
    m->send_total = 0;
    m->anim_tick  = 0;
    view_commit_model(app->view, false);

    view_set_draw_callback(app->view, tv_render);
    view_set_input_callback(app->view, tv_input);
    view_set_context(app->view, app);

    /* Dispatcher */
    app->dispatcher = view_dispatcher_alloc();
    view_dispatcher_set_tick_event_callback(
        app->dispatcher, tv_tick, TICK_MS);
    view_dispatcher_set_custom_event_callback(
        app->dispatcher, NULL);

    view_dispatcher_attach_to_gui(
        app->dispatcher, app->gui, ViewDispatcherTypeFullscreen);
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
