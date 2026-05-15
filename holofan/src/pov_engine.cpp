// ════════════════════════════════════════════════════════════════════════════
//  pov_engine.cpp
//
//  Hall sensor ISR:
//    • Measures revolution period.
//    • Resets column counter to 0 (sync to physical angle).
//    • Updates timer alarm to track actual RPM (adaptive).
//
//  Hardware timer ISR:
//    • Fires NUM_COLS times per revolution.
//    • Advances pov_current_col and signals the main loop.
//
//  Thread safety: all shared variables are volatile and updated atomically
//  (32-bit reads/writes are atomic on Xtensa).  The main loop clears
//  pov_col_ready with a single write; no mutex needed for single-producer use.
// ════════════════════════════════════════════════════════════════════════════
#include "pov_engine.h"
#include "config.h"

// ── Shared state ─────────────────────────────────────────────────────────────
volatile uint16_t pov_current_col        = 0;
volatile uint32_t pov_rotation_period_us = (uint32_t)(60000000UL / TARGET_RPM);
volatile uint32_t pov_rotation_count     = 0;
volatile bool     pov_col_ready          = false;

// ── Module-private ────────────────────────────────────────────────────────────
static hw_timer_t          *pov_timer     = nullptr;
static volatile uint32_t    last_hall_us  = 0;

// ── Timer ISR ─────────────────────────────────────────────────────────────────
void IRAM_ATTR pov_timer_isr() {
    pov_current_col = (pov_current_col + 1) % NUM_COLS;
    pov_col_ready   = true;
}

// ── Hall-sensor ISR ───────────────────────────────────────────────────────────
void IRAM_ATTR pov_hall_isr() {
    uint32_t now    = micros();
    uint32_t period = now - last_hall_us;
    last_hall_us    = now;

    // Sanity-check the measured period before using it.
    // Guard band: 10 × MIN_COL_US … 10 × MAX_COL_US (per revolution).
    uint32_t min_period = (uint32_t)MIN_COL_US * NUM_COLS;
    uint32_t max_period = (uint32_t)MAX_COL_US * NUM_COLS;

    if (period >= min_period && period <= max_period) {
        pov_rotation_period_us = period;

        // Reseed the timer so column width matches actual speed.
        uint32_t col_us = period / NUM_COLS;
        if (col_us < MIN_COL_US) col_us = MIN_COL_US;
        if (col_us > MAX_COL_US) col_us = MAX_COL_US;
        timerAlarmWrite(pov_timer, col_us, true);
    }

    // Hard-sync: restart column count from 0 at the magnet position.
    pov_current_col = 0;
    pov_rotation_count++;
}

// ── Public API ────────────────────────────────────────────────────────────────
void pov_init() {
    // Hall sensor input – KY-003 / OH3144 module has on-board pull-up.
    // If using a bare A3144, add a 10 kΩ pull-up to 3.3 V externally.
    pinMode(HALL_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(HALL_PIN), pov_hall_isr, FALLING);

    // Hardware timer 0, prescaler = 80 → 1 tick = 1 µs (80 MHz APB clock / 80).
    pov_timer = timerBegin(0, 80, true);
    timerAttachInterrupt(pov_timer, &pov_timer_isr, true);
    timerAlarmWrite(pov_timer, NOMINAL_COL_US, true);
    timerAlarmEnable(pov_timer);
}

uint16_t pov_arm2_col() {
    return (pov_current_col + ARM_OFFSET_COLS) % NUM_COLS;
}

float pov_rpm() {
    uint32_t p = pov_rotation_period_us;   // single volatile read
    if (p == 0) return 0.0f;
    return 60000000.0f / (float)p;
}
