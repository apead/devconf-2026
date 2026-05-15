#pragma once
// ════════════════════════════════════════════════════════════════════════════
//  display.h – Frame buffer and drawing primitives
//
//  Frame buffer layout:
//    CRGB frame_buffer[NUM_COLS][NUM_LEDS]
//    frame_buffer[col][0] = innermost LED (hub side)
//    frame_buffer[col][7] = outermost LED (tip side)
//
//  Arm mapping:
//    Arm 1 reads frame_buffer[pov_current_col]
//    Arm 2 reads frame_buffer[pov_arm2_col()]
//
//  display_show() is called from the main loop when pov_col_ready is set.
//  It copies one column slice to each arm's LED array and calls FastLED.show().
//  FastLED uses the ESP32 RMT peripheral (DMA) so it does not block the CPU.
// ════════════════════════════════════════════════════════════════════════════
#include <FastLED.h>
#include "config.h"

extern CRGB frame_buffer[NUM_COLS][NUM_LEDS];

// ── Lifecycle ─────────────────────────────────────────────────────────────────
void display_init();

// ── Buffer operations ────────────────────────────────────────────────────────
void display_clear();

// Set a single pixel; col and row are silently clamped.
void display_set_pixel(uint16_t col, uint8_t row, CRGB color);

// Draw a vertical line (radial) at one column from row_start to row_end.
void display_draw_radial_line(uint16_t col, uint8_t row_start, uint8_t row_end, CRGB color);

// Fill one row (ring) from col_start to col_end (inclusive, wraps).
void display_fill_arc(uint16_t col_start, uint16_t col_end, uint8_t row, CRGB color);

// ── Output ────────────────────────────────────────────────────────────────────
// Copy frame_buffer columns to physical LEDs and call FastLED.show().
// arm1_col and arm2_col must be pre-computed (pov_current_col / pov_arm2_col()).
void display_show(uint16_t arm1_col, uint16_t arm2_col);
