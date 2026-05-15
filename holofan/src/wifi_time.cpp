// ════════════════════════════════════════════════════════════════════════════
//  wifi_time.cpp
// ════════════════════════════════════════════════════════════════════════════
#include "wifi_time.h"
#include "config.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <time.h>
#include "esp_sntp.h"   // sntp_set_time_sync_notification_cb (Arduino-ESP32 ≥ 2.0.4)

#ifndef DISABLE_RTC
  #include <Wire.h>
  #include <RTClib.h>
  static RTC_DS3231 rtc;
  static bool rtc_ok = false;
#endif

static bool time_synced = false;

// ── NTP callback ──────────────────────────────────────────────────────────────
// Called by the ESP32 SNTP stack when the time is successfully set.
static void on_ntp_sync(struct timeval *tv) {
    time_synced = true;

#ifndef DISABLE_RTC
    if (rtc_ok) {
        // Write NTP time into the RTC so it can survive WiFi outages.
        time_t now = tv->tv_sec;
        rtc.adjust(DateTime(now));
    }
#endif
}

// ── Public API ────────────────────────────────────────────────────────────────
void wifi_time_init() {
#ifndef DISABLE_RTC
    Wire.begin(SDA_PIN, SCL_PIN);
    rtc_ok = rtc.begin();
    if (rtc_ok && rtc.lostPower()) {
        // RTC lost power – reset to compile time as rough fallback.
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
#endif

#ifndef DISABLE_WIFI
    WiFiManager wm;
    wm.setConfigPortalTimeout(WIFI_TIMEOUT_S);

    // Silent connect attempt (no blocking portal on subsequent boots).
    bool connected = wm.autoConnect(WIFI_AP_NAME, WIFI_AP_PASS);

    if (connected) {
        // Register SNTP callback and kick off sync.
        sntp_set_time_sync_notification_cb(on_ntp_sync);
        setenv("TZ", TIMEZONE_POSIX, 1);
        tzset();
        configTime(0, 0, NTP_SERVER1, NTP_SERVER2);
        // configTime uses SNTP internally; on_ntp_sync fires asynchronously.
    }
#endif

    // If no WiFi and no RTC, fall back to a fixed placeholder time
    // (1 Jan 2024 00:00:00) so the display still shows something.
    if (!time_synced) {
#ifndef DISABLE_RTC
        if (!rtc_ok) {
#endif
            struct timeval tv = { .tv_sec = 1704067200, .tv_usec = 0 };
            settimeofday(&tv, nullptr);
#ifndef DISABLE_RTC
        } else {
            // Use RTC as source of truth.
            DateTime dt = rtc.now();
            struct timeval tv = { .tv_sec = (time_t)dt.unixtime(), .tv_usec = 0 };
            settimeofday(&tv, nullptr);
            time_synced = true;
        }
#endif
    }
}

void wifi_time_get(struct tm *out) {
    time_t now = time(nullptr);
    localtime_r(&now, out);
}

bool wifi_time_is_synced() {
    return time_synced;
}
