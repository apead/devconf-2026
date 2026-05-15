// ════════════════════════════════════════════════════════════════════════════
//  main.cpp – HoloFan POV Clock
//
//  Hardware summary:
//    • ESP32 DevKit V1 30-pin – spins with the arm, powered via slip ring
//    • 2 × WS2812 8-LED sticks – one per arm, driven from GPIO 13 / 14
//    • Hall-effect sensor (KY-003/OH3144) – on arm, magnet on stationary base
//    • N20 800 RPM gearmotor – stationary, wired direct to 5 V (no ESP32 ctrl)
//    • Moflon MMC118-S08 slip ring – carries 5 V + GND only (4 wires + 4 spare)
//
//  Startup sequence:
//    1. display_init()   – configure FastLED, clear LEDs
//    2. wifi_time_init() – WiFiManager portal, NTP sync, optional RTC
//    3. clock_face_render() – pre-render the first frame
//    4. pov_init()       – arm hall ISR, hardware timer
//
//  Main loop:
//    • When pov_col_ready: output current column to both arms via display_show().
//    • Every second: re-render the clock face into frame_buffer.
//    • Every 30 s: print RPM to serial for debugging.
// ════════════════════════════════════════════════════════════════════════════
#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "pov_engine.h"
#include "clock_face.h"
#include "wifi_time.h"

// ── Module-level state ────────────────────────────────────────────────────────
static uint32_t last_render_ms  = 0;
static uint32_t last_debug_ms   = 0;
static uint32_t last_render_sec = UINT32_MAX; // force first render

// ── Startup splash: spinning rainbow so we know the display is alive ──────────
static void splash_screen(uint32_t duration_ms) {
    uint32_t start = millis();
    uint8_t  hue   = 0;
    while (millis() - start < duration_ms) {
        for (uint16_t col = 0; col < NUM_COLS; col++) {
            for (uint8_t row = 0; row < NUM_LEDS; row++) {
                frame_buffer[col][row] = CHSV(hue + col * 2 + row * 10, 255, 150);
            }
        }
        // Advance hue slowly – this loop runs at whatever the timer fires.
        delay(10);
        hue += 3;
    }
    display_clear();
}

// ── setup() ──────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    Serial.println("\n[HoloFan] booting…");

    // 1. Display first – LEDs show splash before WiFi blocks.
    display_init();
    splash_screen(2000);

    // 2. WiFi + time (may block up to WIFI_TIMEOUT_S for portal).
    Serial.println("[HoloFan] starting WiFi / time sync…");
    wifi_time_init();

    if (wifi_time_is_synced()) {
        Serial.println("[HoloFan] time synced.");
    } else {
        Serial.println("[HoloFan] running on fallback time.");
    }

    // 3. Pre-render initial clock frame.
    struct tm t;
    wifi_time_get(&t);
    clock_face_render(&t);
    last_render_sec = t.tm_sec;

    // 4. Start POV engine last – do not drive LEDs until frame is ready.
    pov_init();
    Serial.println("[HoloFan] POV engine started. Motor should be spinning.");
}

// ── loop() ───────────────────────────────────────────────────────────────────
void loop() {
    // ── Column output ─────────────────────────────────────────────────────────
    if (pov_col_ready) {
        // Snapshot the column index ONCE, then derive arm 2 from the snapshot.
        // Reading pov_current_col twice would race with the timer ISR and could
        // place the two arms on columns from different revolutions.
        uint16_t c1 = pov_current_col;
        uint16_t c2 = (c1 + ARM_OFFSET_COLS) % NUM_COLS;
        pov_col_ready = false;          // clear flag before display_show()
        display_show(c1, c2);
    }

    // ── Clock face re-render (once per second) ────────────────────────────────
    uint32_t now_ms = millis();
    if (now_ms - last_render_ms >= 1000) {
        last_render_ms = now_ms;

        struct tm t;
        wifi_time_get(&t);
        if ((uint32_t)t.tm_sec != last_render_sec) {
            clock_face_render(&t);
            last_render_sec = t.tm_sec;
        }
    }

    // ── Debug output (every 30 s) ─────────────────────────────────────────────
    if (now_ms - last_debug_ms >= 30000) {
        last_debug_ms = now_ms;
        Serial.printf("[HoloFan] RPM=%.1f  revolutions=%lu  synced=%d\n",
                      pov_rpm(), pov_rotation_count, wifi_time_is_synced());
    }
}
