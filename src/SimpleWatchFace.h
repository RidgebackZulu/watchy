#ifndef SIMPLE_WATCH_FACE_H
#define SIMPLE_WATCH_FACE_H

#include <Watchy.h>

// WiFi credentials (defined in main.cpp)
extern const char* WIFI_SSID;
extern const char* WIFI_PASS;

// Bitcoin price data stored in RTC memory (survives deep sleep)
extern RTC_DATA_ATTR float btcPrice;
extern RTC_DATA_ATTR float btcPriceOld;
extern RTC_DATA_ATTR int lastBtcUpdate;

class SimpleWatchFace : public Watchy {
    using Watchy::Watchy;

public:
    void drawWatchFace();
    void handleButtonPress();
    bool connectWiFiCustom();
    bool syncNTPCustom();
    bool fetchBitcoinPrice();

private:
    void drawTime();
    void drawBitcoin();
    void drawBattery();
};

#endif
