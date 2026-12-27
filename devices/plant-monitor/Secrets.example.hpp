#pragma once

#include <Arduino.h>

namespace secrets {
    constexpr char WIFI_SSID[] = "YOUR_WIFI_SSID";
    constexpr char WIFI_PASS[] = "YOUR_WIFI_PASSWORD";

    constexpr char MQTT_CA_CERT[] PROGMEM = "";
    constexpr char MQTT_CLIENT_CERT[] PROGMEM = "";
    constexpr char MQTT_PRIVATE_KEY[] PROGMEM = "";
}
