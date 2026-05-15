#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>

#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/log.h>

#include "view.h"
#include "server.h"
#include "output.h"

/* -----------------------------------------------------------------------
 * Helpers
 * --------------------------------------------------------------------- */

/* -----------------------------------------------------------------------
 * Surface lifecycle
 * --------------------------------------------------------------------- */

static void handle_map(struct wl_listener *listener, void *data)
{
    (void)data;
    struct pyramid_view *view = wl_container_of(listener, view, map);
    view->mapped = true;

    /* Force every new window to fill the virtual-desktop FBO (the quadrant
     * area).  This is intentional: the pyramid display has no concept of
     * windowed layout — one app fills all 4 quadrants at once. */
    struct pyramid_output *output;
    wl_list_for_each(output, &view->server->outputs, link) {
        view->x = 0;
        view->y = 0;
        wlr_xdg_toplevel_set_size(view->toplevel,
                                   output->fbo.width, output->fbo.height);
        break;
    }

    server_focus_view(view->server, view);
}

static void handle_unmap(struct wl_listener *listener, void *data)
{
    (void)data;
    struct pyramid_view *view = wl_container_of(listener, view, unmap);
    view->mapped = false;

    if (view->server->focused_view == view) {
        view->server->focused_view = NULL;
        /* Try to give focus to the next mapped view */
        struct pyramid_view *next;
        wl_list_for_each(next, &view->server->views, link) {
            if (next->mapped) {
                server_focus_view(view->server, next);
                break;
            }
        }
    }
}

static void handle_destroy(struct wl_listener *listener, void *data)
{
    (void)data;
    struct pyramid_view *view = wl_container_of(listener, view, destroy);

    wl_list_remove(&view->map.link);
    wl_list_remove(&view->unmap.link);
    wl_list_remove(&view->destroy.link);
    wl_list_remove(&view->request_fullscreen.link);
    wl_list_remove(&view->request_move.link);
    wl_list_remove(&view->request_resize.link);
    wl_list_remove(&view->link);

    free(view);
}

static void handle_request_fullscreen(struct wl_listener *listener,
                                      void *data)
{
    (void)data;
    struct pyramid_view *view =
        wl_container_of(listener, view, request_fullscreen);
    struct pyramid_server *server = view->server;

    /* Find the first connected output to get the virtual-desktop size */
    struct pyramid_output *output;
    wl_list_for_each(output, &server->outputs, link) {
        int vw = output->fbo.width;
        int vh = output->fbo.height;

        /* Centre the window at the virtual-desktop origin */
        view->x = 0;
        view->y = 0;

        /* Tell the client to resize to fill the virtual desktop */
        wlr_xdg_toplevel_set_size(view->toplevel, vw, vh);
        wlr_xdg_toplevel_set_fullscreen(view->toplevel, true);
        break;
    }
}

static void handle_request_move(struct wl_listener *listener, void *data)
{
    (void)data;
    /* Interactive move NYI — acknowledged but ignored for now */
    (void)listener;
}

static void handle_request_resize(struct wl_listener *listener, void *data)
{
    (void)data;
    /* Interactive resize NYI — acknowledged but ignored for now */
    (void)listener;
}

/* -----------------------------------------------------------------------
 * Public API
 * --------------------------------------------------------------------- */

void view_handle_new_xdg_surface(struct wl_listener *listener, void *data)
{
    struct pyramid_server  *server =
        wl_container_of(listener, server, new_xdg_surface);
    struct wlr_xdg_surface *xdg_surface = data;

    /* We only handle toplevels (not popups) */
    if (xdg_surface->role != WLR_XDG_SURFACE_ROLE_TOPLEVEL) {
        return;
    }

    struct pyramid_view *view = calloc(1, sizeof(*view));
    if (!view) {
        wlr_log(WLR_ERROR, "Out of memory allocating view");
        return;
    }

    view->server      = server;
    view->xdg_surface = xdg_surface;
    view->toplevel    = xdg_surface->toplevel;
    view->mapped      = false;

    /* Default position: centred in virtual desktop using first output */
    struct pyramid_output *first_out;
    wl_list_for_each(first_out, &server->outputs, link) {
        int vw = first_out->fbo.width;
        int vh = first_out->fbo.height;
        (void)vw;
        (void)vh;
        /* Will be adjusted on map once wlr reports surface geometry */
        view->x = 0;
        view->y = 0;
        break;
    }

    /* Surface lifecycle listeners */
    view->map.notify = handle_map;
    wl_signal_add(&xdg_surface->events.map, &view->map);

    view->unmap.notify = handle_unmap;
    wl_signal_add(&xdg_surface->events.unmap, &view->unmap);

    view->destroy.notify = handle_destroy;
    wl_signal_add(&xdg_surface->events.destroy, &view->destroy);

    view->request_fullscreen.notify = handle_request_fullscreen;
    wl_signal_add(&xdg_surface->toplevel->events.request_fullscreen,
                  &view->request_fullscreen);

    view->request_move.notify = handle_request_move;
    wl_signal_add(&xdg_surface->toplevel->events.request_move,
                  &view->request_move);

    view->request_resize.notify = handle_request_resize;
    wl_signal_add(&xdg_surface->toplevel->events.request_resize,
                  &view->request_resize);

    /* Add to the render list (front = rendered last = on top) */
    wl_list_insert(&server->views, &view->link);
}

struct pyramid_view *view_at(struct pyramid_server *server,
                             double lx, double ly,
                             struct wlr_surface    **surface,
                             double *sx, double *sy)
{
    struct pyramid_view *view;
    wl_list_for_each(view, &server->views, link) {
        if (!view->mapped) {
            continue;
        }

        double vx = lx - view->x;
        double vy = ly - view->y;

        struct wlr_surface *found =
            wlr_xdg_surface_surface_at(view->xdg_surface, vx, vy, sx, sy);
        if (found) {
            *surface = found;
            return view;
        }
    }
    return NULL;
}
