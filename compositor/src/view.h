#ifndef PYRAMID_VIEW_H
#define PYRAMID_VIEW_H

#include <wayland-server-core.h>
#include <wlr/types/wlr_xdg_shell.h>

struct pyramid_server;

/*
 * Represents one xdg_toplevel client window.
 * Position (x, y) is in virtual-desktop coordinates.
 */
struct pyramid_view {
    struct wl_list             link;        /* pyramid_server::views */
    struct pyramid_server     *server;

    struct wlr_xdg_surface    *xdg_surface;
    struct wlr_xdg_toplevel   *toplevel;

    /* Position in virtual-desktop space */
    int x, y;

    bool mapped;

    /* Surface lifecycle listeners */
    struct wl_listener map;
    struct wl_listener unmap;
    struct wl_listener destroy;
    struct wl_listener request_fullscreen;
    struct wl_listener request_move;
    struct wl_listener request_resize;
};

/* Called when a new xdg_surface is created by a client. */
void view_handle_new_xdg_surface(struct wl_listener *listener, void *data);

/*
 * Return the topmost mapped view whose surface geometry contains (lx, ly)
 * in virtual-desktop coordinates.  Sets *sx, *sy to the surface-local
 * coordinates.  Returns NULL if nothing is under the point.
 */
struct pyramid_view *view_at(struct pyramid_server *server,
                             double lx, double ly,
                             struct wlr_surface    **surface,
                             double *sx, double *sy);

#endif /* PYRAMID_VIEW_H */
