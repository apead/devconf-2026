#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include <GLES2/gl2.h>
#include <wlr/backend.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_matrix.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_surface.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/log.h>

#include "output.h"
#include "server.h"
#include "view.h"
#include "config.h"

/* -----------------------------------------------------------------------
 * Surface render helper
 * --------------------------------------------------------------------- */

/*
 * Per-surface render data passed through wlr_surface_for_each_surface().
 */
struct render_data {
    struct wlr_renderer *renderer;
    struct wlr_output   *output;
    int                  view_x;    /* view origin in virtual-desktop space */
    int                  view_y;
};

static void render_surface(struct wlr_surface *surface,
                            int sx, int sy, void *userdata)
{
    struct render_data *rd = userdata;

    struct wlr_texture *texture = wlr_surface_get_texture(surface);
    if (!texture) {
        return;
    }

    /*
     * Build a transform matrix for this surface in virtual-desktop space.
     * wlr_matrix_project_box maps a box in output pixel coordinates to
     * OpenGL clip coordinates.
     */
    struct wlr_box box = {
        .x      = rd->view_x + sx,
        .y      = rd->view_y + sy,
        .width  = surface->current.width,
        .height = surface->current.height,
    };

    float matrix[9];
    enum wl_output_transform transform =
        wlr_output_transform_invert(surface->current.transform);
    wlr_matrix_project_box(matrix, &box, transform, 0.0f,
                           rd->output->transform_matrix);

    wlr_render_texture_with_matrix(rd->renderer, texture, matrix, 1.0f);

    /* Notify the surface that it has been presented */
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    wlr_surface_send_frame_done(surface, &now);
}

/* -----------------------------------------------------------------------
 * Frame handler
 * --------------------------------------------------------------------- */

static void handle_frame(struct wl_listener *listener, void *data)
{
    (void)data;
    struct pyramid_output *output =
        wl_container_of(listener, output, frame);
    struct pyramid_server *server = output->server;
    struct wlr_renderer   *renderer = server->renderer;

    /* ------------------------------------------------------------------
     * Step 1: make the EGL context current and attach to the output
     * ------------------------------------------------------------------ */
    if (!wlr_output_attach_render(output->wlr_output, NULL)) {
        return;
    }

    int out_w, out_h;
    wlr_output_effective_resolution(output->wlr_output, &out_w, &out_h);

    /* Save wlroots' output FBO.  With EGL_PLATFORM_DEVICE_EXT (surfaceless
     * EGL, used on RPi5 with split vc4+v3d), FBO 0 is incomplete — wlroots
     * binds its own GBM-backed FBO after wlr_output_attach_render.  We must
     * render back into that FBO for the output to actually appear. */
    GLint wlr_output_fbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &wlr_output_fbo);

    /* ------------------------------------------------------------------
     * Step 2: render all client surfaces into the virtual-desktop FBO
     * ------------------------------------------------------------------ */
    glBindFramebuffer(GL_FRAMEBUFFER, output->fbo.fbo);
    glViewport(0, 0, output->fbo.width, output->fbo.height);

    const struct pyramid_config *cfg = &server->config;
    glClearColor(cfg->background_r, cfg->background_g, cfg->background_b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    /*
     * wlr_renderer_begin() sets up the renderer's internal state (notably
     * the projection matrix) for a target of the given dimensions.  We call
     * it with the FBO dimensions so all surface matrices are relative to the
     * virtual desktop, not the physical output.
     */
    wlr_renderer_begin(renderer, output->fbo.width, output->fbo.height);

    struct render_data rd = {
        .renderer = renderer,
        .output   = output->wlr_output,
    };

    /*
     * Render only the focused (topmost) view.
     *
     * Every view is forced to fill the entire FBO (see view.c handle_map),
     * so lower views are always completely occluded by the focused one and
     * do not need to be drawn.  More importantly, some GPU video renderers
     * (e.g. mpv --vo=gpu with wp_viewporter) produce a surface with
     * zero-alpha pixels in the letterbox areas.  Rendering background views
     * first and then compositing the focused view on top allows those
     * transparent regions to bleed through, producing coloured rectangles
     * in the quadrants.  Skipping all non-focused views eliminates this.
     */
    if (server->focused_view && server->focused_view->mapped) {
        rd.view_x = server->focused_view->x;
        rd.view_y = server->focused_view->y;
        wlr_surface_for_each_surface(server->focused_view->xdg_surface->surface,
                                     render_surface, &rd);
    }

    wlr_renderer_end(renderer);

    /* ------------------------------------------------------------------
     * Step 3: blit the FBO texture into the 4 quadrant viewports on the
     *         output's wlroots-managed framebuffer (NOT FBO 0 — see above)
     * ------------------------------------------------------------------ */
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)wlr_output_fbo);
    glViewport(0, 0, out_w, out_h);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    pyramid_blit(&output->shader, &output->layout, output->fbo.texture,
                 server->config.brightness);

    /* ------------------------------------------------------------------
     * Step 4: software cursor (rendered on top in physical output space)
     * ------------------------------------------------------------------ */
    wlr_output_render_software_cursors(output->wlr_output, NULL);

    /* ------------------------------------------------------------------
     * Step 5: present
     * ------------------------------------------------------------------ */
    wlr_output_commit(output->wlr_output);
}

/* -----------------------------------------------------------------------
 * Output destroy
 * --------------------------------------------------------------------- */

static void handle_destroy(struct wl_listener *listener, void *data)
{
    (void)data;
    struct pyramid_output *output =
        wl_container_of(listener, output, destroy);

    pyramid_shader_destroy(&output->shader);
    pyramid_fbo_destroy(&output->fbo);

    wl_list_remove(&output->frame.link);
    wl_list_remove(&output->destroy.link);
    wl_list_remove(&output->link);

    free(output);
}

/* -----------------------------------------------------------------------
 * New output
 * --------------------------------------------------------------------- */

void output_handle_new_output(struct wl_listener *listener, void *data)
{
    struct pyramid_server *server =
        wl_container_of(listener, server, new_output);
    struct wlr_output     *wlr_output = data;

    /* Bind the allocator and renderer to this output — must be done before
     * any wlr_output_commit or wlr_output_attach_render call. */
    wlr_output_init_render(wlr_output, server->allocator, server->renderer);

    /* Select the preferred output mode (resolution + refresh rate) */
    struct wlr_output_mode *mode = wlr_output_preferred_mode(wlr_output);
    if (mode) {
        wlr_output_set_mode(wlr_output, mode);
        wlr_output_enable(wlr_output, true);
        if (!wlr_output_commit(wlr_output)) {
            wlr_log(WLR_ERROR, "Failed to commit preferred mode on output");
            return;
        }
    }

    struct pyramid_output *output = calloc(1, sizeof(*output));
    if (!output) {
        wlr_log(WLR_ERROR, "Out of memory for pyramid_output");
        return;
    }

    output->wlr_output = wlr_output;
    output->server     = server;

    /* Get effective physical resolution */
    int phys_w, phys_h;
    wlr_output_effective_resolution(wlr_output, &phys_w, &phys_h);

    /* Build quadrant layout (aspect + mode from config) */
    pyramid_aspect_mode aspect;
    switch (server->config.aspect) {
    case CONFIG_ASPECT_DISPLAY: aspect = ASPECT_DISPLAY; break;
    case CONFIG_ASPECT_CUSTOM:  aspect = ASPECT_CUSTOM;  break;
    default:                    aspect = ASPECT_SQUARE;  break;
    }
    bool grid_mode = (server->config.layout == LAYOUT_GRID);

    /*
     * Physical-mm-aware sizing.  The whole point: a pixel-square 200x200
     * quad on a non-square pixel pitch is NOT physically square, so equal
     * pixel gaps make top/bottom planets appear further from the apex
     * than left/right planets.  When display_mm_w/h is set we work in mm
     * throughout and each quad is rendered as a true square in mm
     * (different pixel counts on each axis).
     */
    pyramid_aspect_mode eff_aspect = aspect;
    int   eff_custom_w   = server->config.custom_quad_w;
    int   eff_custom_h   = server->config.custom_quad_h;
    float eff_gap_mm     = server->config.diamond_gap_mm;

    bool have_mm = (server->config.display_mm_w > 0.0f &&
                    server->config.display_mm_h > 0.0f);

    if (have_mm && !grid_mode) {
        float mm_per_px_x = server->config.display_mm_w / (float)phys_w;
        float mm_per_px_y = server->config.display_mm_h / (float)phys_h;

        /* 1. Decide quad size in mm.
         *    Priority: explicit quad_size_mm > pyramid_base_mm derivation
         *    > auto (largest square that fits vertically). */
        float quad_mm = server->config.quad_size_mm;

        if (quad_mm <= 0.0f && server->config.pyramid_base_mm > 0.0f) {
            /* Fill the space between pyramid edge and screen edge. */
            float head_y_mm = server->config.display_mm_h * 0.5f
                            - server->config.pyramid_base_mm * 0.5f;
            float head_x_mm = server->config.display_mm_w * 0.5f
                            - server->config.pyramid_base_mm * 0.5f;
            quad_mm = (head_x_mm < head_y_mm) ? head_x_mm : head_y_mm;
        }

        if (quad_mm <= 0.0f) {
            /* Auto: largest square that fits vertically — caller asked
             * "auto-size top to bottom".  Half the panel height per quad
             * leaves the inner half for the pyramid base. */
            quad_mm = server->config.display_mm_h * 0.25f;
        }

        if (quad_mm < 1.0f) quad_mm = 1.0f;

        /* 2. Decide inner gap in mm (centre of screen to inner edge). */
        if (eff_gap_mm < 0.0f) {
            if (server->config.pyramid_base_mm > 0.0f) {
                eff_gap_mm = server->config.pyramid_base_mm * 0.5f;
            } else {
                /* Place quad so its outer edge sits on the screen edge. */
                eff_gap_mm = server->config.display_mm_h * 0.5f - quad_mm;
                if (eff_gap_mm < 0.0f) eff_gap_mm = 0.0f;
            }
        }

        /* 3. Convert physically-square quad mm to pixels per axis. */
        if (eff_custom_w <= 0 && eff_custom_h <= 0) {
            eff_custom_w = (int)(quad_mm / mm_per_px_x + 0.5f);
            eff_custom_h = (int)(quad_mm / mm_per_px_y + 0.5f);
            eff_aspect   = ASPECT_CUSTOM;
        }
    }

    pyramid_layout_compute(&output->layout,
                           phys_w, phys_h,
                           eff_aspect,
                           eff_custom_w,
                           eff_custom_h,
                           grid_mode,
                           server->config.layout_x_offset,
                           server->config.layout_y_offset,
                           server->config.diamond_gap_x,
                           server->config.diamond_gap_y,
                           server->config.display_mm_w,
                           server->config.display_mm_h,
                           eff_gap_mm);

    int virt_w = output->layout.quad_w;
    int virt_h = output->layout.quad_h;

    /* Create offscreen FBO at virtual-desktop resolution.
     * The EGL context must already be current (wlr_output_attach_render
     * is called in the frame handler, but we need GL here at init time).
     * Attach render briefly to get a valid context. */
    if (!wlr_output_attach_render(wlr_output, NULL)) {
        wlr_log(WLR_ERROR, "Cannot attach render for FBO creation");
        free(output);
        return;
    }

    if (!pyramid_fbo_create(&output->fbo, virt_w, virt_h)) {
        wlr_log(WLR_ERROR, "Failed to create virtual-desktop FBO");
        wlr_output_rollback(wlr_output);
        free(output);
        return;
    }

    /* Resolve shader paths */
    const char *vert = server->config.vert_shader;
    const char *frag = server->config.frag_shader;

    if (!pyramid_shader_create(&output->shader, vert, frag)) {
        wlr_log(WLR_ERROR, "Failed to compile blit shaders (%s, %s)",
                vert, frag);
        pyramid_fbo_destroy(&output->fbo);
        wlr_output_rollback(wlr_output);
        free(output);
        return;
    }

    /* End the temporary render pass */
    wlr_output_rollback(wlr_output);

    /* Wire up signals */
    output->frame.notify = handle_frame;
    wl_signal_add(&wlr_output->events.frame, &output->frame);

    output->destroy.notify = handle_destroy;
    wl_signal_add(&wlr_output->events.destroy, &output->destroy);

    /* Add output to the layout (auto-arrange) */
    wlr_output_layout_add_auto(server->output_layout, wlr_output);

    wl_list_insert(&server->outputs, &output->link);

    wlr_log(WLR_INFO,
            "Output %s: phys %dx%d, quadrant %dx%d (%s, %s)",
            wlr_output->name, phys_w, phys_h, virt_w, virt_h,
            grid_mode ? "grid" : "diamond",
            aspect == ASPECT_SQUARE ? "square"
                : aspect == ASPECT_DISPLAY ? "display" : "custom");

    /* Verbose layout dump — lets the user verify the auto-formula at
     * runtime and confirm the new code path is active. */
    wlr_log(WLR_INFO,
            "  panel mm = %.1f x %.1f  =>  px pitch = %.4f x %.4f mm/px",
            server->config.display_mm_w, server->config.display_mm_h,
            server->config.display_mm_w > 0 ? server->config.display_mm_w / (float)phys_w : 0.0f,
            server->config.display_mm_h > 0 ? server->config.display_mm_h / (float)phys_h : 0.0f);
    for (int i = 0; i < 4; i++) {
        const char *name[] = {"FRONT", "LEFT", "BACK", "RIGHT"};
        const pyramid_quad_rect *q = &output->layout.quads[i];
        float mm_per_px_x = server->config.display_mm_w > 0
            ? server->config.display_mm_w / (float)phys_w : 1.0f;
        float mm_per_px_y = server->config.display_mm_h > 0
            ? server->config.display_mm_h / (float)phys_h : 1.0f;
        float cx_px = q->x + q->w / 2.0f;
        float cy_px = q->y + q->h / 2.0f;
        float dx_mm = (cx_px - phys_w / 2.0f) * mm_per_px_x;
        float dy_mm = (cy_px - phys_h / 2.0f) * mm_per_px_y;
        wlr_log(WLR_INFO,
                "  %-5s pos=(%4d,%4d) size=(%3dx%3d)px  centre offset = "
                "(%+6.2f, %+6.2f) mm  | %s = %.2f mm",
                name[i], q->x, q->y, q->w, q->h,
                dx_mm, dy_mm,
                (i == 0 || i == 2) ? "|dy|" : "|dx|",
                (i == 0 || i == 2) ? (dy_mm < 0 ? -dy_mm : dy_mm)
                                   : (dx_mm < 0 ? -dx_mm : dx_mm));
    }
}
