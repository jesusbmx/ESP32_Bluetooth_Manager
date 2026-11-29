
#pragma once

#include <WiFi.h>
#include "Config.h"

namespace WiFiManager {

    inline bool begin() {

        WiFi.mode(WIFI_AP);

        if (!WiFi.softAP(
            Config::WIFI_SSID,
            Config::WIFI_PASSWORD,
            Config::WIFI_CHANNEL,
            false,
            Config::WIFI_MAX_CLIENTS
        )) {
            return false;
        }

        Serial.println("\n[WiFi] Access Point iniciado");
        Serial.printf("[WiFi] SSID: %s\n", Config::WIFI_SSID);
        Serial.printf("[WiFi] IP: %s\n",
                      WiFi.softAPIP().toString().c_str());

        return true;
    }

}
