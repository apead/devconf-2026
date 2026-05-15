#pragma once
// ════════════════════════════════════════════════════════════════════════════
//  pov_engine.h – Hall-sensor + hardware-timer based column sequencer
//
//  One revolution = NUM_COLS timer ticks.
//  Hall sensor FALLING edge   → resets column to 0, reseeds timer interval.
//  Hardware timer tick        → increments column, sets pov_col_ready flag.
//
//  Both arm column indices are derived here:
//    arm1 = pov_current_col
//    arm2 = pov_arm2_col()  (180 ° = +72 columns, wraps)
// ════════════════════════════════════════════════════════════════════════════
#include <Arduino.h>

// ── Shared state (read from main loop, written only by ISRs) ─────────────────
extern volatile uint16_t pov_current_col;       // 0 … NUM_COLS-1
extern volatile uint32_t pov_rotation_period_us;// µs for last full revolution
extern volatile uint32_t pov_rotation_count;    // total revolutions since boot
extern volatile bool     pov_col_ready;         // set by timer ISR; clear after use

// ── API ───────────────────────────────────────────────────────────────────────
void     pov_init();          // Call once in setup()
uint16_t pov_arm2_col();      // Column index for the 180°-opposite arm
float    pov_rpm();           // Measured RPM (0 if no revolution yet)
