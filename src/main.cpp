#include <Arduino.h>
#include <WiFi.h>
#include "SimpleWatchFace.h"

// WiFi credentials
const char* WIFI_SSID = "ToTheMoon";
const char* WIFI_PASS = "fuckfuckfuckballs";

// Default settings for Watchy
watchySettings settings {
    .cityID = "",              // OpenWeatherMap City ID (optional)
    .lat = "",                 // Latitude for weather (optional)
    .lon = "",                 // Longitude for weather (optional)
    .weatherAPIKey = "",       // OpenWeatherMap API Key (optional)
    .weatherURL = "",          // Weather API URL (optional)
    .weatherUnit = "metric",   // Weather unit (metric/imperial)
    .weatherLang = "en",       // Weather language
    .weatherUpdateInterval = 30,
    .ntpServer = "pool.ntp.org",
    .gmtOffset = -21600,       // CST Dallas (UTC-6 = -6 * 3600)
    .vibrateOClock = false
};

SimpleWatchFace watchFace(settings);

void setup() {
    watchFace.init();
}

void loop() {
    // Empty - Watchy uses deep sleep and wakes on RTC alarm or button press
}
