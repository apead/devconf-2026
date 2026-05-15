// ════════════════════════════════════════════════════════════════════════════
//  display.cpp
// ════════════════════════════════════════════════════════════════════════════
#include "display.h"

// ── Frame buffer ─────────────────────────────────────────────────────────────
CRGB frame_buffer[NUM_COLS][NUM_LEDS];

// ── Physical LED arrays (fed to FastLED) ────────────────────────────────────
static CRGB leds_arm1[NUM_LEDS];
static CRGB leds_arm2[NUM_LEDS];

// ── Lifecycle ─────────────────────────────────────────────────────────────────
void display_init() {
    // Two independent RMT channels drive both arms in parallel.
    FastLED.addLeds<WS2812B, LED_PIN_ARM1, GRB>(leds_arm1, NUM_LEDS);
    FastLED.addLeds<WS2812B, LED_PIN_ARM2, GRB>(leds_arm2, NUM_LEDS);
    FastLED.setBrightness(LED_BRIGHTNESS);
    FastLED.clear(true);
    display_clear();
}

// ── Buffer operations ────────────────────────────────────────────────────────
void display_clear() {
    memset(frame_buffer, 0, sizeof(frame_buffer));
}

void display_set_pixel(uint16_t col, uint8_t row, CRGB color) {
    if (col >= NUM_COLS || row >= NUM_LEDS) return;
    frame_buffer[col][row] = color;
}

void display_draw_radial_line(uint16_t col, uint8_t row_start, uint8_t row_end, CRGB color) {
    if (col >= NUM_COLS) return;
    if (row_start > row_end) { uint8_t t = row_start; row_start = row_end; row_end = t; }
    if (row_end >= NUM_LEDS) row_end = NUM_LEDS - 1;
    for (uint8_t r = row_start; r <= row_end; r++) {
        frame_buffer[col][r] = color;
    }
}

void display_fill_arc(uint16_t col_start, uint16_t col_end, uint8_t row, CRGB color) {
    if (row >= NUM_LEDS) return;
    if (col_start >= NUM_COLS || col_end >= NUM_COLS) return;
    // Inclusive span from col_start to col_end, wrapping forward through 0.
    // span == 1 when col_start == col_end (single-column arc).
    uint16_t span = (uint16_t)((col_end + NUM_COLS - col_start) % NUM_COLS) + 1;
    for (uint16_t i = 0; i < span; i++) {
        frame_buffer[(col_start + i) % NUM_COLS][row] = color;
    }
}

// ── Output ────────────────────────────────────────────────────────────────────
void display_show(uint16_t arm1_col, uint16_t arm2_col) {
    // Snapshot column indices (volatile reads in caller, passed by value here).
    const CRGB *col1 = frame_buffer[arm1_col % NUM_COLS];
    const CRGB *col2 = frame_buffer[arm2_col % NUM_COLS];

    memcpy(leds_arm1, col1, sizeof(CRGB) * NUM_LEDS);
    memcpy(leds_arm2, col2, sizeof(CRGB) * NUM_LEDS);

    // FastLED.show() on ESP32 uses RMT DMA – non-blocking after first byte.
    FastLED.show();
}
