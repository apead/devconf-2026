#ifndef PYRAMID_H
#define PYRAMID_H

#include <GLES2/gl2.h>
#include <stdbool.h>

/* Maximum number of quadrants — always 4 for a pyramid display */
#define PYRAMID_QUAD_COUNT 4

/* Indices for the four pyramid faces */
typedef enum {
    QUAD_FRONT  = 0,
    QUAD_RIGHT  = 1,
    QUAD_BACK   = 2,
    QUAD_LEFT   = 3,
} pyramid_quadrant;

/*
 * Aspect ratio policy for quadrant sizing.
 */
typedef enum {
    ASPECT_SQUARE,   /* default: largest fitting squares, letterbox physical display */
    ASPECT_DISPLAY,  /* match physical display aspect (stretches in pyramid) */
    ASPECT_CUSTOM,   /* user-specified ratio via config */
} pyramid_aspect_mode;

/*
 * Geometry of a single quadrant on the physical output.
 * (x, y) is the bottom-left corner in GL framebuffer coordinates
 * (origin = bottom-left of screen).
 *
 * uv_transform is a 3x3 column-major matrix applied per-fragment in the
 * blit shader to flip / rotate the sampled UV coordinates:
 *
 *   uv_out = (uv_transform * vec3(uv_in, 1.0)).xy
 */
typedef struct {
    int   x, y, w, h;
    float uv_transform[9]; /* column-major mat3 */
} pyramid_quad_rect;

/*
 * Describes the placement of all 4 quadrants on the physical output.
 */
typedef struct {
    pyramid_quad_rect quads[PYRAMID_QUAD_COUNT];
    int quad_w, quad_h;        /* size of each square quadrant in pixels */
} pyramid_layout;

/*
 * Offscreen framebuffer for the virtual desktop.
 * The compositor renders all client surfaces here, then the blit shader
 * samples this texture 4 times into the quadrant viewports.
 */
typedef struct {
    GLuint fbo;
    GLuint texture;          /* RGBA8 colour attachment */
    GLuint rbo;              /* depth/stencil not needed but kept for completeness */
    int    width, height;    /* == quad_w, quad_h from pyramid_layout */
} pyramid_fbo;

/*
 * Compiled blit shader state — one fullscreen-quad program shared across
 * all 4 quadrant blits.
 */
typedef struct {
    GLuint program;
    GLuint vbo;          /* fullscreen quad: 4× (vec2 pos, vec2 uv) interleaved */
    GLint  u_texture;
    GLint  u_transform;
    GLint  u_brightness;
} pyramid_shader;

/* -----------------------------------------------------------------------
 * Public API
 * --------------------------------------------------------------------- */

/*
 * Compute the pyramid_layout for a physical output of the given size.
 *
 *   mode          — ASPECT_SQUARE | ASPECT_DISPLAY | ASPECT_CUSTOM
 *   custom_w/_h   — only used when mode == ASPECT_CUSTOM; specify pixel
 *                   dimensions of each quadrant (will be downscaled to fit)
 *   grid_mode     — true → 2×2 grid, false → diamond/cross arrangement
 */
void pyramid_layout_compute(pyramid_layout      *layout,
                            int                  phys_w,
                            int                  phys_h,
                            pyramid_aspect_mode  mode,
                            int                  custom_w,
                            int                  custom_h,
                            bool                 grid_mode,
                            int                  offset_x,
                            int                  offset_y,
                            int                  diamond_gap_x,
                            int                  diamond_gap_y,
                            float                display_mm_w,
                            float                display_mm_h,
                            float                diamond_gap_mm);

/*
 * Allocate the offscreen FBO at the given virtual-desktop resolution.
 * Returns false on GL error.
 */
bool pyramid_fbo_create(pyramid_fbo *fbo, int width, int height);

/* Release GL objects owned by the FBO. */
void pyramid_fbo_destroy(pyramid_fbo *fbo);

/*
 * Compile and link the blit shader pair at the given file paths.
 * Returns false on compile/link error (error logged to stderr).
 */
bool pyramid_shader_create(pyramid_shader *shader,
                           const char     *vert_path,
                           const char     *frag_path);

/* Release GL objects owned by the shader. */
void pyramid_shader_destroy(pyramid_shader *shader);

/*
 * Blit the virtual-desktop texture into each of the 4 quadrant viewports
 * on the currently-bound default framebuffer (the output back-buffer).
 */
void pyramid_blit(const pyramid_shader *shader,
                  const pyramid_layout *layout,
                  GLuint                src_texture,
                  float                 brightness);

#endif /* PYRAMID_H */
