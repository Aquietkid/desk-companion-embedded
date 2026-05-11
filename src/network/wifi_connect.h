#pragma once
#include <WiFi.h>

// WIFI_SSID and WIFI_PASS are injected at compile time from credentials.ini
#ifndef WIFI_SSID
  #error "WIFI_SSID not defined — create credentials.ini (see credentials.ini.example)"
#endif
#ifndef WIFI_PASS
  #error "WIFI_PASS not defined — create credentials.ini (see credentials.ini.example)"
#endif

inline bool connectWifi(uint32_t timeoutMs = 10000) {
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.printf("Connecting to %s", WIFI_SSID);
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > timeoutMs) {
            Serial.println(" timed out.");
            return false;
        }
        delay(500);
        Serial.print(".");
    }
    Serial.printf(" connected. IP: %s\n", WiFi.localIP().toString().c_str());
    return true;
}