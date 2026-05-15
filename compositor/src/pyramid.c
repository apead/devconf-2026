#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <GLES2/gl2.h>

#include "pyramid.h"

/* -----------------------------------------------------------------------
 * Layout computation
 * --------------------------------------------------------------------- */

/*
 * Build a column-major 3x3 UV transform matrix.
 *
 * The matrix maps incoming UV coordinates (from the fullscreen quad, which
 * runs 0→1 in both axes) into the texture space that produces the correct
 * per-quadrant image for the Pepper's Ghost pyramid.
 *
 * We compose two operations:
 *   1. Horizontal flip:  u → 1-u
 *   2. Optional rotation by a multiple of 90°
 *
 * Column-major layout (GLSL mat3 convention):
 *   [0] [3] [6]
 *   [1] [4] [7]
 *   [2] [5] [8]
 */
static void build_uv_transform(float *m, int rot90_steps, bool flip_vert)
{
    /*
     * Base flip matrix.
     *
     * Top/bottom faces (FRONT, BACK) reflect left-right toward the apex:
     *   horizontal flip:  u → 1-u
     *   [ -1  0  1 ]
     *   [  0  1  0 ]
     *   [  0  0  1 ]
     *
     * Side faces (LEFT, RIGHT) reflect top-bottom toward the apex after the
     * 90° rotation.  Using a horizontal flip there produces an upside-down
     * image; a vertical flip is needed instead:  v → 1-v
     *   [  1  0  0 ]
     *   [  0 -1  1 ]
     *   [  0  0  1 ]
     *
     * Column-major layout (GLSL mat3 convention):
     *   [0] [3] [6]
     *   [1] [4] [7]
     *   [2] [5] [8]
     */
    float base[9];
    if (flip_vert) {
        /* vertical flip: v → 1-v */
        base[0] =  1.0f; base[1] = 0.0f; base[2] = 0.0f;
        base[3] =  0.0f; base[4] =-1.0f; base[5] = 0.0f;
        base[6] =  0.0f; base[7] = 1.0f; base[8] = 1.0f;
    } else {
        /* horizontal flip: u → 1-u */
        base[0] = -1.0f; base[1] = 0.0f; base[2] = 0.0f;
        base[3] =  0.0f; base[4] = 1.0f; base[5] = 0.0f;
        base[6] =  1.0f; base[7] = 0.0f; base[8] = 1.0f;
    }

    /*
     * Rotation matrices about the UV centre (0.5, 0.5).
     * We translate to origin, rotate, translate back.
     *
     * rot90 (CCW 90°):
     *  [ 0 -1  1 ]    centre-corrected
     *  [ 1  0  0 ]
     *  [ 0  0  1 ]
     *
     * rot180:
     *  [-1  0  1 ]
     *  [ 0 -1  1 ]
     *  [ 0  0  1 ]
     *
     * rot270 (CW 90°):
     *  [ 0  1  0 ]
     *  [-1  0  1 ]
     *  [ 0  0  1 ]
     *
     * All in column-major order.
     */
    float rot[4][9] = {
        /* 0° — identity */
        { 1.0f, 0.0f, 0.0f,
          0.0f, 1.0f, 0.0f,
          0.0f, 0.0f, 1.0f },
        /* 90° CCW */
        { 0.0f, 1.0f, 0.0f,
         -1.0f, 0.0f, 0.0f,
          1.0f, 0.0f, 1.0f },
        /* 180° */
        {-1.0f, 0.0f, 0.0f,
          0.0f,-1.0f, 0.0f,
          1.0f, 1.0f, 1.0f },
        /* 270° CCW (= 90° CW) */
        { 0.0f,-1.0f, 0.0f,
          1.0f, 0.0f, 0.0f,
          0.0f, 1.0f, 1.0f },
    };

    /* Multiply: result = rot[steps] * base (column-major 3x3) */
    const float *R = rot[rot90_steps & 3];
    for (int col = 0; col < 3; col++) {
        for (int row = 0; row < 3; row++) {
            float sum = 0.0f;
            for (int k = 0; k < 3; k++) {
                /* R[k*3 + row] * base[col*3 + k] */
                sum += R[k * 3 + row] * base[col * 3 + k];
            }
            m[col * 3 + row] = sum;
        }
    }
}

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
                            float                diamond_gap_mm)
{
    assert(layout);
    assert(phys_w > 0 && phys_h > 0);

    int quad_w, quad_h;

    switch (mode) {
    case ASPECT_CUSTOM:
        /* Scale custom dimensions down to fit inside half the physical size */
        if (custom_w > 0 && custom_h > 0) {
            int max_w = phys_w / 2;
            int max_h = phys_h / 2;
            float scale = 1.0f;
            if (custom_w > max_w) scale = (float)max_w / custom_w;
            if ((int)(custom_h * scale) > max_h)
                scale = (float)max_h / custom_h;
            quad_w = (int)(custom_w * scale);
            quad_h = (int)(custom_h * scale);
        } else {
            /* Fallthrough to ASPECT_SQUARE */
            goto square;
        }
        break;

    case ASPECT_DISPLAY:
        /* Quadrant matches display aspect; divisor depends on layout */
        quad_w = phys_w / (grid_mode ? 2 : 3);
        quad_h = phys_h / (grid_mode ? 2 : 3);
        break;

    case ASPECT_SQUARE:
    default:
    square:;
        /*
         * Grid:    largest square in phys_w/2 × phys_h/2 per cell.
         * Diamond: largest square in phys_w/3 × phys_h/3 per cell.
         *          The cross uses a 3-column × 3-row cell grid; each arm
         *          occupies one cell.  This guarantees the 4 arms meet at
         *          edges (not overlapping corners).
         */
        if (grid_mode) {
            int half_w = phys_w / 2;
            int half_h = phys_h / 2;
            quad_w = quad_h = (half_w < half_h) ? half_w : half_h;
        } else {
            int third_w = phys_w / 3;
            int third_h = phys_h / 3;
            quad_w = quad_h = (third_w < third_h) ? third_w : third_h;
        }
        break;
    }

    layout->quad_w = quad_w;
    layout->quad_h = quad_h;

    if (grid_mode) {
        /*
         * 2×2 grid, centred on the physical output.
         *
         * Physical display:
         *   ┌──────────────────┐
         *   │  margin_y        │
         *   │  [Q2][Q3]        │
         *   │  [Q0][Q1]        │
         *   │  margin_y        │
         *   └──────────────────┘
         *
         * GL coordinates: y=0 is bottom.
         *
         * Quadrant assignments (indices match pyramid_quadrant enum):
         *   FRONT(0) = bottom-left
         *   RIGHT(1) = bottom-right
         *   BACK (2) = top-left
         *   LEFT (3) = top-right
         */
        int total_w = quad_w * 2;
        int total_h = quad_h * 2;
        int margin_x = (phys_w - total_w) / 2 + offset_x;
        int margin_y = (phys_h - total_h) / 2 + offset_y;

        int x0 = margin_x;
        int x1 = margin_x + quad_w;
        int y0 = margin_y;             /* bottom row */
        int y1 = margin_y + quad_h;    /* top row    */

        /* FRONT: bottom-left, horizontal flip */
        layout->quads[QUAD_FRONT].x = x0;
        layout->quads[QUAD_FRONT].y = y0;
        layout->quads[QUAD_FRONT].w = quad_w;
        layout->quads[QUAD_FRONT].h = quad_h;
        build_uv_transform(layout->quads[QUAD_FRONT].uv_transform, 0, false);

        /* RIGHT: bottom-right, vertical flip + 270° */
        layout->quads[QUAD_RIGHT].x = x1;
        layout->quads[QUAD_RIGHT].y = y0;
        layout->quads[QUAD_RIGHT].w = quad_w;
        layout->quads[QUAD_RIGHT].h = quad_h;
        build_uv_transform(layout->quads[QUAD_RIGHT].uv_transform, 3, true);

        /* BACK: top-left, horizontal flip + 180° */
        layout->quads[QUAD_BACK].x = x0;
        layout->quads[QUAD_BACK].y = y1;
        layout->quads[QUAD_BACK].w = quad_w;
        layout->quads[QUAD_BACK].h = quad_h;
        build_uv_transform(layout->quads[QUAD_BACK].uv_transform, 2, false);

        /* LEFT: top-right, vertical flip + 90° */
        layout->quads[QUAD_LEFT].x = x1;
        layout->quads[QUAD_LEFT].y = y1;
        layout->quads[QUAD_LEFT].w = quad_w;
        layout->quads[QUAD_LEFT].h = quad_h;
        build_uv_transform(layout->quads[QUAD_LEFT].uv_transform, 1, true);

    } else {
        /*
         * Diamond / cross layout — four quadrants positioned around the
         * screen centre.  The horizontal and vertical inner gaps (distance
         * from screen centre to each quadrant's nearest edge) can be set
         * independently so the four arms can be made equidistant from the
         * pyramid apex even on a non-square screen.
         *
         *       . [BACK]  .
         *    [LEFT]  +  [RIGHT]      + = screen centre
         *       . [FRONT] .
         *
         * The four arms must sit the same PHYSICAL distance from the apex
         * for a Pepper's-ghost pyramid to look correct.  When the panel's
         * physical size (display_mm_w / display_mm_h) is known, gaps are
         * computed in millimetres so non-square pixels are compensated for.
         *
         * Priority of the gap value:
         *   1. diamond_gap_x / diamond_gap_y (per-axis pixel override)
         *   2. diamond_gap_mm (single physical distance, if mm dims known)
         *   3. Auto: largest gap in mm (or px if mm unknown) that fits both
         *      axes, so the cross is centred and equidistant.
         *
         * GL coordinates: y = 0 is the bottom of the screen.
         */
        bool have_mm = (display_mm_w > 0.0f && display_mm_h > 0.0f);
        float mm_per_px_x = have_mm ? (display_mm_w / (float)phys_w) : 1.0f;
        float mm_per_px_y = have_mm ? (display_mm_h / (float)phys_h) : 1.0f;

        /* Largest pixel headroom on each axis */
        int head_x_px = phys_w / 2 - quad_w;
        int head_y_px = phys_h / 2 - quad_h;
        if (head_x_px < 0) head_x_px = 0;
        if (head_y_px < 0) head_y_px = 0;

        /* Largest gap (in mm) that fits on BOTH axes */
        float head_x_mm = head_x_px * mm_per_px_x;
        float head_y_mm = head_y_px * mm_per_px_y;
        float auto_mm   = (head_x_mm < head_y_mm) ? head_x_mm : head_y_mm;

        /* Pick the gap in mm — explicit > auto */
        float gap_mm = (diamond_gap_mm >= 0.0f) ? diamond_gap_mm : auto_mm;

        /* Convert to per-axis pixel gaps (equal in mm => unequal in px on
         * non-square pixels — that's the whole point). */
        int gap_x = (int)(gap_mm / mm_per_px_x + 0.5f);
        int gap_y = (int)(gap_mm / mm_per_px_y + 0.5f);

        /* Per-axis pixel override wins if specified */
        if (diamond_gap_x >= 0) gap_x = diamond_gap_x;
        if (diamond_gap_y >= 0) gap_y = diamond_gap_y;

        int cx = phys_w / 2 + offset_x;
        int cy = phys_h / 2 + offset_y;

        /* FRONT: bottom arm — top edge sits gap_y below centre */
        layout->quads[QUAD_FRONT].x = cx - quad_w / 2;
        layout->quads[QUAD_FRONT].y = cy - gap_y - quad_h;
        layout->quads[QUAD_FRONT].w = quad_w;
        layout->quads[QUAD_FRONT].h = quad_h;
        build_uv_transform(layout->quads[QUAD_FRONT].uv_transform, 0, false);

        /* BACK: top arm — bottom edge sits gap_y above centre */
        layout->quads[QUAD_BACK].x = cx - quad_w / 2;
        layout->quads[QUAD_BACK].y = cy + gap_y;
        layout->quads[QUAD_BACK].w = quad_w;
        layout->quads[QUAD_BACK].h = quad_h;
        build_uv_transform(layout->quads[QUAD_BACK].uv_transform, 2, false);

        /* LEFT/RIGHT are rotated 90°.  Swap quad_w and quad_h so the
         * quad is portrait-shaped — after the 90° UV rotation the content
         * fills it without stretching.  The gap still measures from screen
         * centre to the quad's nearest edge (now quad_h wide). */
        layout->quads[QUAD_LEFT].x = cx - gap_x - quad_h;
        layout->quads[QUAD_LEFT].y = cy - quad_w / 2;
        layout->quads[QUAD_LEFT].w = quad_h;
        layout->quads[QUAD_LEFT].h = quad_w;
        build_uv_transform(layout->quads[QUAD_LEFT].uv_transform, 1, true);

        layout->quads[QUAD_RIGHT].x = cx + gap_x;
        layout->quads[QUAD_RIGHT].y = cy - quad_w / 2;
        layout->quads[QUAD_RIGHT].w = quad_h;
        layout->quads[QUAD_RIGHT].h = quad_w;
        build_uv_transform(layout->quads[QUAD_RIGHT].uv_transform, 3, true);
    }
}

/* -----------------------------------------------------------------------
 * FBO management
 * --------------------------------------------------------------------- */

bool pyramid_fbo_create(pyramid_fbo *fbo, int width, int height)
{
    assert(fbo && width > 0 && height > 0);
    memset(fbo, 0, sizeof(*fbo));
    fbo->width  = width;
    fbo->height = height;

    /* Colour texture */
    glGenTextures(1, &fbo->texture);
    glBindTexture(GL_TEXTURE_2D, fbo->texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    /* Framebuffer */
    glGenFramebuffers(1, &fbo->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, fbo->texture, 0);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (status != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "pyramid_fbo_create: framebuffer incomplete "
                        "(status = 0x%04x)\n", status);
        pyramid_fbo_destroy(fbo);
        return false;
    }

    return true;
}

void pyramid_fbo_destroy(pyramid_fbo *fbo)
{
    if (!fbo) return;
    if (fbo->fbo)     glDeleteFramebuffers(1, &fbo->fbo);
    if (fbo->texture) glDeleteTextures(1, &fbo->texture);
    memset(fbo, 0, sizeof(*fbo));
}

/* -----------------------------------------------------------------------
 * Blit shader
 * --------------------------------------------------------------------- */

static GLuint compile_shader(GLenum type, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "pyramid_shader: cannot open %s\n", path);
        return 0;
    }

    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    rewind(f);

    char *src = malloc(len + 1);
    if (!src) { fclose(f); return 0; }
    fread(src, 1, len, f);
    src[len] = '\0';
    fclose(f);

    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, (const char **)&src, NULL);
    glCompileShader(s);
    free(src);

    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(s, sizeof(log), NULL, log);
        fprintf(stderr, "pyramid_shader: compile error in %s:\n%s\n",
                path, log);
        glDeleteShader(s);
        return 0;
    }

    return s;
}

bool pyramid_shader_create(pyramid_shader *shader,
                           const char     *vert_path,
                           const char     *frag_path)
{
    assert(shader && vert_path && frag_path);
    memset(shader, 0, sizeof(*shader));

    GLuint vert = compile_shader(GL_VERTEX_SHADER,   vert_path);
    GLuint frag = compile_shader(GL_FRAGMENT_SHADER, frag_path);
    if (!vert || !frag) {
        if (vert) glDeleteShader(vert);
        if (frag) glDeleteShader(frag);
        return false;
    }

    shader->program = glCreateProgram();
    glAttachShader(shader->program, vert);
    glAttachShader(shader->program, frag);
    glLinkProgram(shader->program);
    glDeleteShader(vert);
    glDeleteShader(frag);

    GLint ok;
    glGetProgramiv(shader->program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetProgramInfoLog(shader->program, sizeof(log), NULL, log);
        fprintf(stderr, "pyramid_shader: link error:\n%s\n", log);
        glDeleteProgram(shader->program);
        shader->program = 0;
        return false;
    }

    shader->u_texture   = glGetUniformLocation(shader->program, "u_texture");
    shader->u_transform = glGetUniformLocation(shader->program, "u_transform");
    shader->u_brightness = glGetUniformLocation(shader->program, "u_brightness");

    /*
     * Fullscreen quad: 4 vertices of (vec2 pos, vec2 uv).
     * Positions are in NDC; UVs run 0→1.
     *
     * Layout: {x, y, u, v}
     */
    static const float quad_verts[] = {
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
    };

    glGenBuffers(1, &shader->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, shader->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_verts), quad_verts,
                 GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return true;
}

void pyramid_shader_destroy(pyramid_shader *shader)
{
    if (!shader) return;
    if (shader->vbo)     glDeleteBuffers(1, &shader->vbo);
    if (shader->program) glDeleteProgram(shader->program);
    memset(shader, 0, sizeof(*shader));
}

/* -----------------------------------------------------------------------
 * Blit
 * --------------------------------------------------------------------- */

void pyramid_blit(const pyramid_shader *shader,
                  const pyramid_layout *layout,
                  GLuint                src_texture,
                  float                 brightness)
{
    assert(shader && layout);

    glUseProgram(shader->program);

    /* Bind source texture to unit 0 */
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, src_texture);
    glUniform1i(shader->u_texture, 0);
    glUniform1f(shader->u_brightness, brightness);

    /* Bind the fullscreen quad */
    glBindBuffer(GL_ARRAY_BUFFER, shader->vbo);

    GLint a_pos = glGetAttribLocation(shader->program, "a_position");
    GLint a_uv  = glGetAttribLocation(shader->program, "a_uv");

    glEnableVertexAttribArray(a_pos);
    glVertexAttribPointer(a_pos, 2, GL_FLOAT, GL_FALSE,
                          4 * sizeof(float), (void *)0);

    glEnableVertexAttribArray(a_uv);
    glVertexAttribPointer(a_uv, 2, GL_FLOAT, GL_FALSE,
                          4 * sizeof(float), (void *)(2 * sizeof(float)));

    /* Draw each quadrant */
    for (int i = 0; i < PYRAMID_QUAD_COUNT; i++) {
        const pyramid_quad_rect *q = &layout->quads[i];

        glViewport(q->x, q->y, q->w, q->h);
        glUniformMatrix3fv(shader->u_transform, 1, GL_FALSE,
                           q->uv_transform);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    glDisableVertexAttribArray(a_pos);
    glDisableVertexAttribArray(a_uv);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}
