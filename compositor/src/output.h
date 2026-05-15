#ifndef PYRAMID_OUTPUT_H
#define PYRAMID_OUTPUT_H

#include <wayland-server-core.h>
#include <wlr/types/wlr_output.h>

#include "pyramid.h"

struct pyramid_server;

/*
 * Per-output state.  Created in server_init()'s new_output handler and
 * destroyed when the underlying wlr_output is removed.
 */
struct pyramid_output {
    struct wl_list          link;       /* pyramid_server::outputs */
    struct pyramid_server  *server;
    struct wlr_output      *wlr_output;

    pyramid_fbo    fbo;
    pyramid_shader shader;
    pyramid_layout layout;

    struct wl_listener frame;
    struct wl_listener destroy;
};

/* Called when the backend announces a new output device. */
void output_handle_new_output(struct wl_listener *listener, void *data);

#endif /* PYRAMID_OUTPUT_H */
