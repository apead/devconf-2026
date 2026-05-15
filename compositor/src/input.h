#ifndef PYRAMID_INPUT_H
#define PYRAMID_INPUT_H

#include <wayland-server-core.h>
#include <wlr/types/wlr_input_device.h>

struct pyramid_server;

/*
 * Per-keyboard state.  One instance is created for every keyboard device
 * that the backend reports.
 */
struct pyramid_keyboard {
    struct wl_list          link;   /* stored on the server's seat keyboard list */
    struct pyramid_server  *server;
    struct wlr_keyboard    *wlr_keyboard;

    struct wl_listener modifiers;
    struct wl_listener key;
    struct wl_listener destroy;
};

/* Called by the server when a new input device is announced. */
void input_handle_new_input(struct wl_listener *listener, void *data);

/* Cursor motion / button / axis handlers — wired up in server_init(). */
void input_handle_cursor_motion(struct wl_listener *listener, void *data);
void input_handle_cursor_motion_absolute(struct wl_listener *listener,
                                         void *data);
void input_handle_cursor_button(struct wl_listener *listener, void *data);
void input_handle_cursor_axis(struct wl_listener *listener, void *data);
void input_handle_cursor_frame(struct wl_listener *listener, void *data);

/* Seat request handlers */
void input_handle_request_set_cursor(struct wl_listener *listener, void *data);
void input_handle_request_set_selection(struct wl_listener *listener,
                                        void *data);

#endif /* PYRAMID_INPUT_H */
