#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

/* -----------------------------------------------------------------------
 * Defaults
 * --------------------------------------------------------------------- */

void config_defaults(struct pyramid_config *cfg)
{
    memset(cfg, 0, sizeof(*cfg));

    cfg->layout       = LAYOUT_GRID;
    cfg->aspect       = CONFIG_ASPECT_SQUARE;
    cfg->custom_quad_w = 0;
    cfg->custom_quad_h = 0;
    cfg->layout_x_offset = 0;
    cfg->layout_y_offset = 0;
    cfg->diamond_gap_x = -1;
    cfg->diamond_gap_y = -1;
    cfg->display_mm_w  = 0.0f;
    cfg->display_mm_h  = 0.0f;
    cfg->diamond_gap_mm = -1.0f;
    cfg->pyramid_base_mm = 0.0f;
    cfg->quad_size_mm    = 0.0f;

    cfg->startup_cmd[0] = '\0';

    cfg->background_r = 0.0f;
    cfg->background_g = 0.0f;
    cfg->background_b = 0.0f;
    cfg->brightness   = 1.0f;

    /* Default shader paths — resolved relative to the install prefix */
    strncpy(cfg->vert_shader,
            DATADIR "/pyramid-compositor/shaders/blit.vert",
            sizeof(cfg->vert_shader) - 1);
    strncpy(cfg->frag_shader,
            DATADIR "/pyramid-compositor/shaders/blit.frag",
            sizeof(cfg->frag_shader) - 1);
}

/* -----------------------------------------------------------------------
 * Minimal INI parser
 *
 * Handles:
 *   key = value
 *   # comments
 *   [sections]  (ignored — all keys are in a flat namespace)
 * --------------------------------------------------------------------- */

static char *trim(char *s)
{
    /* Leading whitespace */
    while (isspace((unsigned char)*s)) s++;
    if (*s == '\0') return s;
    /* Trailing whitespace */
    char *end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return s;
}

static void apply_key(struct pyramid_config *cfg,
                      const char *key,
                      const char *value)
{
    if (strcmp(key, "layout_mode") == 0) {
        if (strcmp(value, "diamond") == 0) {
            cfg->layout = LAYOUT_DIAMOND;
        } else {
            cfg->layout = LAYOUT_GRID;
        }

    } else if (strcmp(key, "quadrant_aspect") == 0) {
        if (strcmp(value, "display") == 0) {
            cfg->aspect = CONFIG_ASPECT_DISPLAY;
        } else if (strncmp(value, "custom", 6) == 0) {
            cfg->aspect = CONFIG_ASPECT_CUSTOM;
            /* Accept "custom WxH" or just "custom" (use custom_quad_w/h) */
            int w = 0, h = 0;
            if (sscanf(value, "custom %dx%d", &w, &h) == 2) {
                cfg->custom_quad_w = w;
                cfg->custom_quad_h = h;
            }
        } else {
            cfg->aspect = CONFIG_ASPECT_SQUARE;
        }

    } else if (strcmp(key, "custom_quad_w") == 0) {
        cfg->custom_quad_w = atoi(value);

    } else if (strcmp(key, "custom_quad_h") == 0) {
        cfg->custom_quad_h = atoi(value);

    } else if (strcmp(key, "layout_x_offset") == 0) {
        cfg->layout_x_offset = atoi(value);

    } else if (strcmp(key, "layout_y_offset") == 0) {
        cfg->layout_y_offset = atoi(value);

    } else if (strcmp(key, "diamond_gap_x") == 0) {
        cfg->diamond_gap_x = atoi(value);

    } else if (strcmp(key, "diamond_gap_y") == 0) {
        cfg->diamond_gap_y = atoi(value);

    } else if (strcmp(key, "display_mm_w") == 0) {
        cfg->display_mm_w = (float)atof(value);

    } else if (strcmp(key, "display_mm_h") == 0) {
        cfg->display_mm_h = (float)atof(value);

    } else if (strcmp(key, "diamond_gap_mm") == 0) {
        cfg->diamond_gap_mm = (float)atof(value);

    } else if (strcmp(key, "pyramid_base_mm") == 0) {
        cfg->pyramid_base_mm = (float)atof(value);

    } else if (strcmp(key, "quad_size_mm") == 0) {
        cfg->quad_size_mm = (float)atof(value);

    } else if (strcmp(key, "startup_cmd") == 0) {
        strncpy(cfg->startup_cmd, value, sizeof(cfg->startup_cmd) - 1);
        cfg->startup_cmd[sizeof(cfg->startup_cmd) - 1] = '\0';

    } else if (strcmp(key, "background_r") == 0) {
        cfg->background_r = (float)atof(value);

    } else if (strcmp(key, "background_g") == 0) {
        cfg->background_g = (float)atof(value);

    } else if (strcmp(key, "background_b") == 0) {
        cfg->background_b = (float)atof(value);

    } else if (strcmp(key, "brightness") == 0) {
        cfg->brightness = (float)atof(value);
        if (cfg->brightness < 0.0f) cfg->brightness = 0.0f;
        if (cfg->brightness > 4.0f) cfg->brightness = 4.0f;

    } else if (strcmp(key, "vert_shader") == 0) {
        strncpy(cfg->vert_shader, value, sizeof(cfg->vert_shader) - 1);
        cfg->vert_shader[sizeof(cfg->vert_shader) - 1] = '\0';

    } else if (strcmp(key, "frag_shader") == 0) {
        strncpy(cfg->frag_shader, value, sizeof(cfg->frag_shader) - 1);
        cfg->frag_shader[sizeof(cfg->frag_shader) - 1] = '\0';
    }
}

static bool parse_ini(struct pyramid_config *cfg, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        return false;
    }

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        char *s = trim(line);

        /* Skip blank lines and comments */
        if (*s == '\0' || *s == '#' || *s == ';' || *s == '[') {
            continue;
        }

        char *eq = strchr(s, '=');
        if (!eq) continue;

        *eq = '\0';
        char *key   = trim(s);
        char *value = trim(eq + 1);

        /* Strip inline comments from value */
        char *comment = strchr(value, '#');
        if (!comment) comment = strchr(value, ';');
        if (comment) {
            *comment = '\0';
            value = trim(value);
        }

        apply_key(cfg, key, value);
    }

    fclose(f);
    return true;
}

/* -----------------------------------------------------------------------
 * Public API
 * --------------------------------------------------------------------- */

bool config_load(struct pyramid_config *cfg, const char *path)
{
    config_defaults(cfg);

    if (!parse_ini(cfg, path)) {
        fprintf(stderr, "config: cannot open %s — using defaults\n", path);
        return false;
    }
    return true;
}

bool config_reload(struct pyramid_config *cfg, const char *path)
{
    struct pyramid_config fresh;
    config_defaults(&fresh);

    if (!parse_ini(&fresh, path)) {
        fprintf(stderr, "config: reload failed — keeping current config\n");
        return false;
    }

    *cfg = fresh;
    return true;
}
