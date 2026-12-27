#pragma once

#include <Arduino.h>
#include <DHT.h>

namespace cfg {
    constexpr auto DHT_PIN   = D6;
    constexpr auto DHT_MODEL = DHT11;

    constexpr auto SOIL_PIN     = A0;
    constexpr int  SOIL_DRY_ADC = 800;
    constexpr int  SOIL_WET_ADC = 350;

    constexpr char     MQTT_BROKER[]          = "iot-homesense-bejxs.azure-devices.net";
    constexpr uint16_t MQTT_PORT              = 8883;
    constexpr uint16_t MQTT_BUFFER_SIZE       = 512;
    constexpr uint16_t MQTT_SOCKET_TIMEOUT_S  = 5;
    constexpr uint8_t  MQTT_SCHEMA_VERSION    = 1;
    constexpr unsigned long MQTT_RECONNECT_INTERVAL_MS = 10000;

    constexpr char NTP_SERVER[] = "pool.ntp.org";
    constexpr char TIME_ZONE[]  = "CET-1CEST,M3.5.0,M10.5.0/3"; // Europe/Belgrade

    constexpr char ROOM[]              = "bedroom";
    constexpr char CLIMATE_SENSOR_ID[] = "dht-1";
    constexpr char SOIL_SENSOR_ID[]    = "soil-1";

    constexpr unsigned long SAMPLE_INTERVAL_MS  = 30000;
    constexpr unsigned long PLOT_INTERVAL_MS    = 2000;
    constexpr unsigned long DISPLAY_INTERVAL_MS = 1000;
    constexpr unsigned long LED_FLASH_MS        = 200;
    constexpr unsigned long PUBLISH_INTERVAL_MS = 60000;
}
