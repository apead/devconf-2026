#pragma once
// ════════════════════════════════════════════════════════════════════════════
//  font5x8.h  –  5-column × 8-row pixel font
//
//  Each entry is 5 bytes; byte[0] = leftmost column.
//
//  Bit-to-row mapping (HoloFan convention: row 0 = inner/hub, row 7 = outer/tip):
//    bit 0 (LSB) = OUTERMOST LED  (row 7, glyph 'top' visually – furthest from hub)
//    bit 7 (MSB) = INNERMOST LED  (row 0, glyph 'bottom' – closest to hub)
//  This way the natural reading orientation of the glyph (drawn 'upright' in the
//  bitmap below) appears upright when viewed on the spinning fan, with the top
//  of each character at the rim.
//  Characters: '0'-'9', ':', ' '
//
//  Usage in a POV display:
//    for (int cx = 0; cx < 5; cx++) {
//        uint8_t col_bits = FONT5x8[ch_index][cx];
//        for (int bit = 0; bit < 8; bit++) {
//            if (col_bits & (1 << bit)) {
//                uint8_t row = (NUM_LEDS - 1) - bit;   // bit0 → row 7 (outer)
//                display_set_pixel(start_col + cx, row, color);
//            }
//        }
//    }
// ════════════════════════════════════════════════════════════════════════════

// Character index helpers
#define FONT_IDX_0    0
#define FONT_IDX_1    1
#define FONT_IDX_2    2
#define FONT_IDX_3    3
#define FONT_IDX_4    4
#define FONT_IDX_5    5
#define FONT_IDX_6    6
#define FONT_IDX_7    7
#define FONT_IDX_8    8
#define FONT_IDX_9    9
#define FONT_IDX_COLON  10
#define FONT_IDX_SPACE  11
#define FONT_NUM_CHARS  12

// Returns index for ASCII char c, or FONT_IDX_SPACE for unsupported glyphs.
inline int font_index(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c == ':')             return FONT_IDX_COLON;
    return FONT_IDX_SPACE;
}

// ── Bitmap data ───────────────────────────────────────────────────────────────
// Columns left-to-right, bits bottom-to-top (bit0 = row0 = inner LED).
static const uint8_t FONT5x8[FONT_NUM_CHARS][5] = {
    // 0
    { 0x3E, 0x51, 0x49, 0x45, 0x3E },
    // 1
    { 0x00, 0x42, 0x7F, 0x40, 0x00 },
    // 2
    { 0x42, 0x61, 0x51, 0x49, 0x46 },
    // 3
    { 0x21, 0x41, 0x45, 0x4B, 0x31 },
    // 4
    { 0x18, 0x14, 0x12, 0x7F, 0x10 },
    // 5
    { 0x27, 0x45, 0x45, 0x45, 0x39 },
    // 6
    { 0x3C, 0x4A, 0x49, 0x49, 0x30 },
    // 7
    { 0x01, 0x71, 0x09, 0x05, 0x03 },
    // 8
    { 0x36, 0x49, 0x49, 0x49, 0x36 },
    // 9
    { 0x06, 0x49, 0x49, 0x29, 0x1E },
    // : (colon – 2 pixels, centred)
    { 0x00, 0x36, 0x36, 0x00, 0x00 },
    // ' ' (space)
    { 0x00, 0x00, 0x00, 0x00, 0x00 },
};
