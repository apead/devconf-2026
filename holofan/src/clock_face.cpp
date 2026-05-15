// ════════════════════════════════════════════════════════════════════════════
//  clock_face.cpp
//
//  Analog clock layout (8 LEDs radially, 144 columns angularly):
//
//    LED 7 (outer) – hour markers + minute ticks + hand tips
//    LED 5-6       – minute hand (reaches here)
//    LED 3-4       – hour hand (reaches here)
//    LED 1-2       – second hand tail / decoration
//    LED 0 (inner) – all hands root (centre dot)
//
//  12 o'clock = column 0 (hall sensor trigger position, arm pointing at magnet).
//  Angle increases clockwise (same as a clock).
// ════════════════════════════════════════════════════════════════════════════
#include "clock_face.h"
#include "display.h"
#include "config.h"

// ── Helper: draw a hand with anti-aliased edges ───────────────────────────────
// Draws the primary column at full brightness, ±1 adjacent columns at half.
static void draw_hand(uint16_t centre_col, uint8_t row_end, CRGB color) {
    CRGB half = CRGB(color.r / 2, color.g / 2, color.b / 2);
    display_draw_radial_line(centre_col, 0, row_end, color);
    display_draw_radial_line((centre_col + 1) % NUM_COLS,          1, row_end, half);
    display_draw_radial_line((centre_col + NUM_COLS - 1) % NUM_COLS, 1, row_end, half);
}

// ── Public render function ────────────────────────────────────────────────────
void clock_face_render(const struct tm *t) {
    display_clear();

    // ── Minute ticks: 60 marks at outermost LED ───────────────────────────────
    for (int m = 0; m < 60; m++) {
        uint16_t col = (uint16_t)((uint32_t)m * NUM_COLS / 60);
        display_set_pixel(col, NUM_LEDS - 1, CLR_MINUTE_TICK);
    }

    // ── Hour markers: 12 bright marks (overwrite minute ticks) ───────────────
    for (int h = 0; h < 12; h++) {
        uint16_t col = (uint16_t)((uint32_t)h * NUM_COLS / 12);
        // Two-pixel tall marker for the main hours
        display_set_pixel(col, NUM_LEDS - 1, CLR_HOUR_MARKER);
        display_set_pixel(col, NUM_LEDS - 2, CLR_HOUR_MARKER);
    }

    // ── Second hand ────────────────────────────────────────────────────────────
    // 0–59 s → cols 0 to NUM_COLS-1
    uint16_t sec_col = (uint16_t)((uint32_t)t->tm_sec * NUM_COLS / 60);
    draw_hand(sec_col, NUM_LEDS - 1, CLR_SECOND_HAND);

    // ── Minute hand ────────────────────────────────────────────────────────────
    // Smooth: account for elapsed seconds within the minute.
    uint32_t min_total_s = (uint32_t)t->tm_min * 60 + t->tm_sec;
    uint16_t min_col = (uint16_t)(min_total_s * NUM_COLS / 3600);
    draw_hand(min_col, NUM_LEDS - 2, CLR_MINUTE_HAND);

    // ── Hour hand ──────────────────────────────────────────────────────────────
    // Smooth: account for minutes and seconds within the hour.
    uint32_t hour_total_s = (uint32_t)(t->tm_hour % 12) * 3600
                           + (uint32_t)t->tm_min * 60
                           + t->tm_sec;
    uint16_t hour_col = (uint16_t)(hour_total_s * NUM_COLS / 43200);
    draw_hand(hour_col, (NUM_LEDS / 2) - 1, CLR_HOUR_HAND);

    // ── Centre dot ─────────────────────────────────────────────────────────────
    // Overwrite all columns at LED 0 with a solid ring to mark hub.
    for (uint16_t c = 0; c < NUM_COLS; c++) {
        frame_buffer[c][0] = CLR_CENTER_DOT;
    }
}
