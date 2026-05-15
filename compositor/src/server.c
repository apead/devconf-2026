#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include <dlfcn.h>
#include <xf86drm.h>

#include <wlr/backend.h>
#include <wlr/render/allocator.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_subcompositor.h>
#include <wlr/types/wlr_viewporter.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/log.h>

#include "server.h"
#include "view.h"
#include "input.h"
#include "output.h"
#include "config.h"

/* XDG shell version to advertise to clients */
#define XDG_SHELL_VERSION 3

int server_init(struct pyramid_server *server)
{
    memset(server, 0, sizeof(*server));
    wl_list_init(&server->views);
    wl_list_init(&server->outputs);

    /* Load config (falls back to defaults on error) */
    config_load(&server->config, SYSCONFDIR "/pyramid-compositor/pyramid.ini");

    /* Wayland display */
    server->wl_display = wl_display_create();
    if (!server->wl_display) {
        wlr_log(WLR_ERROR, "Failed to create wl_display");
        return -1;
    }

    /* Let wlroots pick the best backend for the hardware */
    server->backend = wlr_backend_autocreate(server->wl_display);
    if (!server->backend) {
        wlr_log(WLR_ERROR, "Failed to create wlr_backend");
        return -1;
    }

    /* Renderer (GLES2 on RPi 5 / Mesa V3D) */
    server->renderer = wlr_renderer_autocreate(server->backend);
    if (!server->renderer) {
        wlr_log(WLR_ERROR, "Failed to create wlr_renderer");
        return -1;
    }
    wlr_renderer_init_wl_display(server->renderer, server->wl_display);

    /* Allocator (dmabuf / GBM)
     * On RPi 5, card1 (vc4) is a display-only KMS device with no render node
     * and no drmAuthMagic support, so wlr_allocator_autocreate fails.
     * Fix: if the renderer has a render node fd (e.g. renderD128/v3d when
     * WLR_RENDER_DRM_DEVICE is set), call wlr_gbm_allocator_create with
     * that fd via dlsym — render nodes don't need drmAuthMagic.
     * Fall back to wlr_allocator_autocreate for normal single-GPU setups. */
    server->allocator = NULL;
    {
        /* wlr_gbm_allocator_create is exported from libwlroots but has no
         * public header in wlroots 0.16; look it up at runtime. */
        typedef struct wlr_allocator *(*pfn_gbm_alloc)(int);
        pfn_gbm_alloc gbm_alloc_create =
            (pfn_gbm_alloc)dlsym(RTLD_DEFAULT, "wlr_gbm_allocator_create");

        int rfd = wlr_renderer_get_drm_fd(server->renderer);
        if (gbm_alloc_create && rfd >= 0 &&
                drmGetNodeTypeFromFd(rfd) == DRM_NODE_RENDER) {
            wlr_log(WLR_INFO,
                    "Using renderer render node fd for GBM allocator (RPi5)");
            server->allocator = gbm_alloc_create(rfd);
        }

        if (!server->allocator) {
            server->allocator = wlr_allocator_autocreate(server->backend,
                                                         server->renderer);
        }
    }
    if (!server->allocator) {
        wlr_log(WLR_ERROR, "Failed to create wlr_allocator");
        return -1;
    }

    /* Core compositor objects */
    server->compositor = wlr_compositor_create(server->wl_display,
                                               server->renderer);
    wlr_subcompositor_create(server->wl_display);
    wlr_viewporter_create(server->wl_display);
    server->data_device_mgr = wlr_data_device_manager_create(
        server->wl_display);

    /* XDG shell — lets apps create windows */
    server->xdg_shell = wlr_xdg_shell_create(server->wl_display,
                                              XDG_SHELL_VERSION);
    server->new_xdg_surface.notify = view_handle_new_xdg_surface;
    wl_signal_add(&server->xdg_shell->events.new_surface,
                  &server->new_xdg_surface);

    /* Output layout (tracks monitor arrangement) */
    server->output_layout = wlr_output_layout_create();

    /* Wire up the new_output signal */
    server->new_output.notify = output_handle_new_output;
    wl_signal_add(&server->backend->events.new_output, &server->new_output);

    /* Cursor */
    server->cursor = wlr_cursor_create();
    wlr_cursor_attach_output_layout(server->cursor, server->output_layout);

    /* XCursor theme (24 pt, scale 1) */
    server->cursor_mgr = wlr_xcursor_manager_create(NULL, 24);
    wlr_xcursor_manager_load(server->cursor_mgr, 1);

    /* Wire cursor events to our handlers */
    server->cursor_motion.notify = input_handle_cursor_motion;
    wl_signal_add(&server->cursor->events.motion, &server->cursor_motion);

    server->cursor_motion_absolute.notify =
        input_handle_cursor_motion_absolute;
    wl_signal_add(&server->cursor->events.motion_absolute,
                  &server->cursor_motion_absolute);

    server->cursor_button.notify = input_handle_cursor_button;
    wl_signal_add(&server->cursor->events.button, &server->cursor_button);

    server->cursor_axis.notify = input_handle_cursor_axis;
    wl_signal_add(&server->cursor->events.axis, &server->cursor_axis);

    server->cursor_frame.notify = input_handle_cursor_frame;
    wl_signal_add(&server->cursor->events.frame, &server->cursor_frame);

    /* Seat — delivers input to clients */
    server->seat = wlr_seat_create(server->wl_display, "seat0");

    server->request_set_cursor.notify = input_handle_request_set_cursor;
    wl_signal_add(&server->seat->events.request_set_cursor,
                  &server->request_set_cursor);

    server->request_set_selection.notify =
        input_handle_request_set_selection;
    wl_signal_add(&server->seat->events.request_set_selection,
                  &server->request_set_selection);

    /* New input devices (keyboards, pointers) */
    server->new_input.notify = input_handle_new_input;
    wl_signal_add(&server->backend->events.new_input, &server->new_input);

    return 0;
}

void server_fini(struct pyramid_server *server)
{
    wlr_xcursor_manager_destroy(server->cursor_mgr);
    wlr_cursor_destroy(server->cursor);
    wlr_output_layout_destroy(server->output_layout);
    wlr_backend_destroy(server->backend);
    wl_display_destroy(server->wl_display);
}

void server_focus_view(struct pyramid_server *server,
                       struct pyramid_view   *view)
{
    if (!view || !view->mapped) {
        return;
    }

    struct pyramid_view *prev = server->focused_view;
    if (prev == view) {
        return;
    }

    /* Deactivate previously focused view */
    if (prev) {
        wlr_xdg_toplevel_set_activated(prev->toplevel, false);
    }

    /* Move the newly focused view to the front of the render list */
    wl_list_remove(&view->link);
    wl_list_insert(&server->views, &view->link);

    wlr_xdg_toplevel_set_activated(view->toplevel, true);
    server->focused_view = view;

    /* Pass keyboard focus to the surface */
    struct wlr_keyboard *kb = wlr_seat_get_keyboard(server->seat);
    if (kb) {
        wlr_seat_keyboard_notify_enter(
            server->seat,
            view->xdg_surface->surface,
            kb->keycodes, kb->num_keycodes,
            &kb->modifiers);
    }
}
