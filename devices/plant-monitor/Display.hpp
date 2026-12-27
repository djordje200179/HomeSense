#pragma once

#include <optional>
#include <time.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include "ClimateSensor.hpp"
#include "SoilSensor.hpp"

class DisplayClass {
public:
    DisplayClass() = default;
    DisplayClass(const DisplayClass&) = delete;
    DisplayClass& operator=(const DisplayClass&) = delete;

    bool begin();
    void refresh(const std::optional<ClimateReading>& climate,
                 const std::optional<SoilReading>& soil,
                 const std::optional<IPAddress>& address,
                 const std::optional<time_t>& currentTime);

private:
    static constexpr uint8_t WIDTH       = 128;
    static constexpr uint8_t HEIGHT      = 64;
    static constexpr uint8_t I2C_ADDRESS = 0x3C;

    Adafruit_SSD1306 display = Adafruit_SSD1306(WIDTH, HEIGHT, &Wire, -1);
};

extern DisplayClass Display;
