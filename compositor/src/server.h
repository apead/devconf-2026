#ifndef PYRAMID_SERVER_H
#define PYRAMID_SERVER_H

#include <wayland-server-core.h>
#include <wlr/backend.h>
#include <wlr/render/allocator.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/types/wlr_xdg_shell.h>

#include "config.h"

/* Forward declarations */
struct pyramid_view;
struct pyramid_output;

/*
 * Central compositor state.  One instance lives for the lifetime of the
 * process and is accessible from every subsystem via pointer.
 */
struct pyramid_server {
    struct wl_display          *wl_display;
    struct wlr_backend         *backend;
    struct wlr_renderer        *renderer;
    struct wlr_allocator       *allocator;
    struct wlr_compositor      *compositor;
    struct wlr_data_device_manager *data_device_mgr;
    struct wlr_xdg_shell       *xdg_shell;
    struct wlr_output_layout   *output_layout;
    struct wlr_cursor          *cursor;
    struct wlr_xcursor_manager *cursor_mgr;
    struct wlr_seat            *seat;

    struct wl_list views;       /* pyramid_view::link */
    struct wl_list outputs;     /* pyramid_output::link */

    /* Signals */
    struct wl_listener new_output;
    struct wl_listener new_xdg_surface;
    struct wl_listener new_input;
    struct wl_listener cursor_motion;
    struct wl_listener cursor_motion_absolute;
    struct wl_listener cursor_button;
    struct wl_listener cursor_axis;
    struct wl_listener cursor_frame;
    struct wl_listener request_set_cursor;
    struct wl_listener request_set_selection;

    struct pyramid_config config;

    /* Currently focused view (may be NULL) */
    struct pyramid_view *focused_view;
};

/* Initialise the server.  Returns non-zero on failure. */
int  server_init(struct pyramid_server *server);

/* Tear down all compositor resources. */
void server_fini(struct pyramid_server *server);

/* Focus a view and raise it to the top of the stacking order. */
void server_focus_view(struct pyramid_server *server,
                       struct pyramid_view   *view);

#endif /* PYRAMID_SERVER_H */
