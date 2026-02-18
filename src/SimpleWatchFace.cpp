#include "SimpleWatchFace.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <Arduino_JSON.h>
#include <esp_adc_cal.h>
#include <driver/adc.h>

// DSEG7_Classic_Bold_53 font is already included via Watchy.h

#define DARKMODE false

// RTC memory variables for Bitcoin price (survive deep sleep)
RTC_DATA_ATTR float btcPrice = 0;
RTC_DATA_ATTR float btcPriceOld = 0;
RTC_DATA_ATTR int lastBtcUpdate = -1;

void SimpleWatchFace::drawWatchFace() {
    // Check if we need to update Bitcoin price (every minute)
    if (lastBtcUpdate != currentTime.Minute) {
        fetchBitcoinPrice();
        lastBtcUpdate = currentTime.Minute;
    }

    // Set colors based on mode
    uint16_t bgColor = DARKMODE ? GxEPD_BLACK : GxEPD_WHITE;
    uint16_t fgColor = DARKMODE ? GxEPD_WHITE : GxEPD_BLACK;

    // Fill background
    display.fillScreen(bgColor);
    display.setTextColor(fgColor);

    // Draw all elements
    drawTime();
    drawBitcoin();
    drawBattery();
}

void SimpleWatchFace::drawTime() {
    uint16_t fgColor = DARKMODE ? GxEPD_WHITE : GxEPD_BLACK;
    display.setTextColor(fgColor);

    display.setFont(&DSEG7_Classic_Bold_53);

    int hour = currentTime.Hour;
    bool isPM = false;

    // Convert to 12-hour format
    if (hour == 0) {
        hour = 12;
    } else if (hour == 12) {
        isPM = true;
    } else if (hour > 12) {
        hour -= 12;
        isPM = true;
    }

    // Format time string
    char timeStr[6];
    sprintf(timeStr, "%2d:%02d", hour, currentTime.Minute);

    // Center the time on display
    display.setCursor(5, 80);
    display.print(timeStr);

    // Draw AM/PM indicator below the time
    display.setFont();  // Default font
    display.setTextSize(2);
    display.setCursor(170, 85);
    display.print(isPM ? "PM" : "AM");
}

void SimpleWatchFace::drawBitcoin() {
    uint16_t fgColor = DARKMODE ? GxEPD_WHITE : GxEPD_BLACK;
    display.setTextColor(fgColor);
    display.setFont();  // Default font

    int16_t x1, y1;
    uint16_t w, h;

    // Bitcoin price
    display.setTextSize(2);
    char priceStr[20];
    if (btcPrice > 0) {
        sprintf(priceStr, "BTC $%.0f", btcPrice);
    } else {
        sprintf(priceStr, "BTC ---");
    }
    display.getTextBounds(priceStr, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((200 - w) / 2, 115);
    display.print(priceStr);

    // Delta percentage
    display.setTextSize(2);
    char deltaStr[15];
    if (btcPrice > 0 && btcPriceOld > 0) {
        float delta = ((btcPrice - btcPriceOld) / btcPriceOld) * 100.0;
        if (delta >= 0) {
            sprintf(deltaStr, "+%.2f%%", delta);
        } else {
            sprintf(deltaStr, "%.2f%%", delta);
        }
    } else {
        sprintf(deltaStr, "0.00%%");
    }
    display.getTextBounds(deltaStr, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((200 - w) / 2, 145);
    display.print(deltaStr);
}

void SimpleWatchFace::drawBattery() {
    uint16_t fgColor = DARKMODE ? GxEPD_WHITE : GxEPD_BLACK;

    // Battery outline
    display.drawRect(155, 170, 40, 20, fgColor);
    display.fillRect(195, 175, 3, 10, fgColor);  // Battery tip

    // Read battery voltage from pin 35 (actual battery ADC on this unit)
    // Take average of several readings for stability
    uint32_t totalMv = 0;
    for (int i = 0; i < 5; i++) {
        totalMv += analogReadMilliVolts(35);
        delay(2);
    }
    uint32_t avgMv = totalMv / 5;

    // Voltage divider: multiply by 2
    float voltage = (avgMv * 2.0) / 1000.0;

    // Calculate battery level (4.2V = full, 3.3V = empty)
    int level = (int)((voltage - 3.3) / (4.2 - 3.3) * 100);
    if (level > 100) level = 100;
    if (level < 0) level = 0;

    // Fill battery based on level
    int fillWidth = (36 * level) / 100;
    if (fillWidth > 0) {
        display.fillRect(157, 172, fillWidth, 16, fgColor);
    }

    // Battery percentage text
    display.setFont();
    display.setTextSize(1);
    char battStr[5];
    sprintf(battStr, "%d%%", level);
    display.setCursor(155, 160);
    display.print(battStr);
}

bool SimpleWatchFace::connectWiFiCustom() {
    // Full WiFi reset
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(500);

    // Initialize WiFi fresh
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        attempts++;
    }

    return WiFi.status() == WL_CONNECTED;
}

bool SimpleWatchFace::fetchBitcoinPrice() {
    // Connect to WiFi
    if (!connectWiFiCustom()) {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        return false;
    }

    HTTPClient http;
    http.begin("https://api.coingecko.com/api/v3/simple/price?ids=bitcoin&vs_currencies=usd");
    int httpCode = http.GET();

    bool success = false;
    if (httpCode == 200) {
        String payload = http.getString();
        JSONVar json = JSON.parse(payload);

        if (JSON.typeof(json) != "undefined") {
            float newPrice = (double)json["bitcoin"]["usd"];
            if (newPrice > 0) {
                // Store old price for delta calculation
                if (btcPrice > 0) {
                    btcPriceOld = btcPrice;
                }
                btcPrice = newPrice;
                success = true;
            }
        }
    }

    http.end();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    return success;
}

bool SimpleWatchFace::syncNTPCustom() {
    // Show syncing message
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setFont();
    display.setTextSize(2);
    display.setCursor(20, 80);
    display.print("Connecting...");
    display.display(true);

    // Connect to WiFi
    if (!connectWiFiCustom()) {
        display.fillScreen(GxEPD_WHITE);
        display.setCursor(20, 80);
        display.print("WiFi Failed!");
        display.display(true);
        delay(2000);
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        return false;
    }

    // Show connected
    display.fillScreen(GxEPD_WHITE);
    display.setCursor(20, 80);
    display.print("Syncing NTP...");
    display.display(true);

    // Sync NTP
    WiFiUDP ntpUDP;
    NTPClient timeClient(ntpUDP, "pool.ntp.org", settings.gmtOffset);
    timeClient.begin();

    if (timeClient.forceUpdate()) {
        // Get time and set RTC
        tmElements_t tm;
        time_t epochTime = timeClient.getEpochTime();
        breakTime(epochTime, tm);

        currentTime.Year = tm.Year;
        currentTime.Month = tm.Month;
        currentTime.Day = tm.Day;
        currentTime.Hour = tm.Hour;
        currentTime.Minute = tm.Minute;
        currentTime.Second = tm.Second;
        currentTime.Wday = tm.Wday;

        RTC.set(currentTime);

        display.fillScreen(GxEPD_WHITE);
        display.setCursor(30, 80);
        display.print("Time Synced!");
        display.display(true);
        delay(1500);
    } else {
        display.fillScreen(GxEPD_WHITE);
        display.setCursor(20, 80);
        display.print("NTP Failed!");
        display.display(true);
        delay(2000);
    }

    // Cleanup
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    return true;
}

void SimpleWatchFace::handleButtonPress() {
    uint64_t wakeupBit = esp_sleep_get_ext1_wakeup_status();

    // Menu button - sync NTP with our credentials
    if (wakeupBit & MENU_BTN_MASK) {
        syncNTPCustom();
        // Force full restart to reset display state
        ESP.restart();
        return;
    }

    // Let parent handle other buttons
    Watchy::handleButtonPress();
}
