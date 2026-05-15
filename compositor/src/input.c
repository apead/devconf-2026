#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>

#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_keyboard.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/util/log.h>
#include <xkbcommon/xkbcommon.h>

#include "input.h"
#include "server.h"
#include "view.h"

/* -----------------------------------------------------------------------
 * Keyboard
 * --------------------------------------------------------------------- */

static void keyboard_handle_modifiers(struct wl_listener *listener,
                                      void *data)
{
    (void)data;
    struct pyramid_keyboard *kb =
        wl_container_of(listener, kb, modifiers);

    wlr_seat_set_keyboard(kb->server->seat, kb->wlr_keyboard);
    wlr_seat_keyboard_notify_modifiers(kb->server->seat,
                                       &kb->wlr_keyboard->modifiers);
}

static bool handle_compositor_keybind(struct pyramid_server *server,
                                      xkb_keysym_t sym)
{
    /* Alt+F4 — close the focused window */
    if (sym == XKB_KEY_F4) {
        struct pyramid_view *view = server->focused_view;
        if (view) {
            wlr_xdg_toplevel_send_close(view->toplevel);
        }
        return true;
    }

    /* Alt+Escape — terminate the compositor */
    if (sym == XKB_KEY_Escape) {
        wl_display_terminate(server->wl_display);
        return true;
    }

    return false;
}

static void keyboard_handle_key(struct wl_listener *listener, void *data)
{
    struct pyramid_keyboard  *kb     =
        wl_container_of(listener, kb, key);
    struct pyramid_server    *server = kb->server;
    struct wlr_keyboard_key_event *event = data;

    /* Translate the raw keycode to an XKB keysym */
    uint32_t keycode = event->keycode + 8; /* evdev → X11 offset */
    const xkb_keysym_t *syms;
    int nsyms = xkb_state_key_get_syms(kb->wlr_keyboard->xkb_state,
                                        keycode, &syms);

    bool handled = false;
    uint32_t modifiers = wlr_keyboard_get_modifiers(kb->wlr_keyboard);

    /* Check for compositor keybinds (Alt+key) */
    if ((modifiers & WLR_MODIFIER_ALT) &&
        event->state == WL_KEYBOARD_KEY_STATE_PRESSED) {
        for (int i = 0; i < nsyms; i++) {
            handled = handle_compositor_keybind(server, syms[i]);
            if (handled) break;
        }
    }

    if (!handled) {
        /* Forward to the focused client */
        wlr_seat_set_keyboard(server->seat, kb->wlr_keyboard);
        wlr_seat_keyboard_notify_key(server->seat, event->time_msec,
                                     event->keycode, event->state);
    }
}

static void keyboard_handle_destroy(struct wl_listener *listener, void *data)
{
    (void)data;
    struct pyramid_keyboard *kb =
        wl_container_of(listener, kb, destroy);
    wl_list_remove(&kb->modifiers.link);
    wl_list_remove(&kb->key.link);
    wl_list_remove(&kb->destroy.link);
    free(kb);
}

static void add_keyboard(struct pyramid_server *server,
                         struct wlr_input_device *device)
{
    struct pyramid_keyboard *kb = calloc(1, sizeof(*kb));
    if (!kb) return;

    kb->server  = server;
    kb->wlr_keyboard = wlr_keyboard_from_input_device(device);

    /* Use the default XKB keymap */
    struct xkb_context *ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    struct xkb_keymap  *map =
        xkb_keymap_new_from_names(ctx, NULL, XKB_KEYMAP_COMPILE_NO_FLAGS);
    wlr_keyboard_set_keymap(kb->wlr_keyboard, map);
    xkb_keymap_unref(map);
    xkb_context_unref(ctx);

    wlr_keyboard_set_repeat_info(kb->wlr_keyboard, 25, 600);

    kb->modifiers.notify = keyboard_handle_modifiers;
    wl_signal_add(&kb->wlr_keyboard->events.modifiers, &kb->modifiers);

    kb->key.notify = keyboard_handle_key;
    wl_signal_add(&kb->wlr_keyboard->events.key, &kb->key);

    kb->destroy.notify = keyboard_handle_destroy;
    wl_signal_add(&device->events.destroy, &kb->destroy);

    wlr_seat_set_keyboard(server->seat, kb->wlr_keyboard);
}

/* -----------------------------------------------------------------------
 * Pointer (via wlr_cursor)
 * --------------------------------------------------------------------- */

static void process_cursor_motion(struct pyramid_server *server,
                                  uint32_t time_msec)
{
    /* Try to find the surface under the cursor */
    double sx, sy;
    struct wlr_surface *surface = NULL;
    struct pyramid_view *view =
        view_at(server,
                server->cursor->x,
                server->cursor->y,
                &surface, &sx, &sy);

    if (!view) {
        /* No surface under cursor — use the default arrow cursor */
        wlr_xcursor_manager_set_cursor_image(server->cursor_mgr,
                                             "left_ptr",
                                             server->cursor);
    }

    if (surface) {
        /* Deliver pointer motion to the client surface */
        wlr_seat_pointer_notify_enter(server->seat, surface, sx, sy);
        wlr_seat_pointer_notify_motion(server->seat, time_msec, sx, sy);
    } else {
        wlr_seat_pointer_clear_focus(server->seat);
    }
}

void input_handle_cursor_motion(struct wl_listener *listener, void *data)
{
    struct pyramid_server *server =
        wl_container_of(listener, server, cursor_motion);
    struct wlr_pointer_motion_event *event = data;

    wlr_cursor_move(server->cursor, &event->pointer->base,
                    event->delta_x, event->delta_y);
    process_cursor_motion(server, event->time_msec);
}

void input_handle_cursor_motion_absolute(struct wl_listener *listener,
                                          void *data)
{
    struct pyramid_server *server =
        wl_container_of(listener, server, cursor_motion_absolute);
    struct wlr_pointer_motion_absolute_event *event = data;

    wlr_cursor_warp_absolute(server->cursor, &event->pointer->base,
                              event->x, event->y);
    process_cursor_motion(server, event->time_msec);
}

void input_handle_cursor_button(struct wl_listener *listener, void *data)
{
    struct pyramid_server *server =
        wl_container_of(listener, server, cursor_button);
    struct wlr_pointer_button_event *event = data;

    /* Forward button to the seat */
    wlr_seat_pointer_notify_button(server->seat, event->time_msec,
                                    event->button, event->state);

    /* On press: focus the view under the cursor */
    if (event->state == WLR_BUTTON_PRESSED) {
        double sx, sy;
        struct wlr_surface *surface = NULL;
        struct pyramid_view *view =
            view_at(server,
                    server->cursor->x, server->cursor->y,
                    &surface, &sx, &sy);
        server_focus_view(server, view);
    }
}

void input_handle_cursor_axis(struct wl_listener *listener, void *data)
{
    struct pyramid_server *server =
        wl_container_of(listener, server, cursor_axis);
    struct wlr_pointer_axis_event *event = data;

    wlr_seat_pointer_notify_axis(server->seat,
                                  event->time_msec,
                                  event->orientation,
                                  event->delta,
                                  event->delta_discrete,
                                  event->source);
}

void input_handle_cursor_frame(struct wl_listener *listener, void *data)
{
    (void)data;
    struct pyramid_server *server =
        wl_container_of(listener, server, cursor_frame);
    wlr_seat_pointer_notify_frame(server->seat);
}

/* -----------------------------------------------------------------------
 * Seat requests
 * --------------------------------------------------------------------- */

void input_handle_request_set_cursor(struct wl_listener *listener,
                                      void *data)
{
    struct pyramid_server *server =
        wl_container_of(listener, server, request_set_cursor);
    struct wlr_seat_pointer_request_set_cursor_event *event = data;

    struct wlr_seat_client *focused =
        server->seat->pointer_state.focused_client;

    /* Only honour cursor set requests from the focused client */
    if (focused == event->seat_client) {
        wlr_cursor_set_surface(server->cursor, event->surface,
                                event->hotspot_x, event->hotspot_y);
    }
}

void input_handle_request_set_selection(struct wl_listener *listener,
                                         void *data)
{
    struct pyramid_server *server =
        wl_container_of(listener, server, request_set_selection);
    struct wlr_seat_request_set_selection_event *event = data;
    wlr_seat_set_selection(server->seat, event->source, event->serial);
}

/* -----------------------------------------------------------------------
 * New input device
 * --------------------------------------------------------------------- */

void input_handle_new_input(struct wl_listener *listener, void *data)
{
    struct pyramid_server   *server =
        wl_container_of(listener, server, new_input);
    struct wlr_input_device *device = data;

    switch (device->type) {
    case WLR_INPUT_DEVICE_KEYBOARD:
        add_keyboard(server, device);
        break;

    case WLR_INPUT_DEVICE_POINTER:
        wlr_cursor_attach_input_device(server->cursor, device);
        break;

    default:
        break;
    }

    /* Advertise capabilities to clients */
    uint32_t caps = WL_SEAT_CAPABILITY_POINTER;
    if (server->seat->keyboard_state.keyboard != NULL) {
        caps |= WL_SEAT_CAPABILITY_KEYBOARD;
    }
    wlr_seat_set_capabilities(server->seat, caps);
}
