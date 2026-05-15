#pragma once
// ════════════════════════════════════════════════════════════════════════════
//  wifi_time.h – WiFiManager portal + NTP sync + optional DS3231 fallback
//
//  First boot: opens a captive-portal AP named WIFI_AP_NAME for
//  WIFI_TIMEOUT_S seconds so the user can enter their WiFi credentials.
//  Credentials are stored in flash (WiFiManager handles this).
//
//  After connection: calls configTime() to sync from NTP.
//
//  Optional DS3231 RTC (compile without -DDISABLE_RTC):
//    • If NTP succeeds, RTC is set from NTP.
//    • If WiFi is unavailable, time is read from RTC.
//
//  Usage:
//    wifi_time_init();       // call once in setup()
//    struct tm t;
//    wifi_time_get(&t);      // call in loop() to read current local time
//    bool ok = wifi_time_is_synced();
// ════════════════════════════════════════════════════════════════════════════

void wifi_time_init();
void wifi_time_get(struct tm *out);   // fills *out with current local time
bool wifi_time_is_synced();           // true after NTP or RTC sync
