#pragma once

#include <optional>
#include <ArduinoJson.h>
#include <Arduino.h>
#include "Config.hpp"
#include "SensorField.hpp"

struct SoilReading {
    static constexpr char METRIC[] = "soil";
    static constexpr SensorField MOISTURE{"moisture", "%"};
    static constexpr std::initializer_list<SensorField> FIELDS = { MOISTURE };

    uint8_t moisture;

    JsonDocument toJson() const;
};

class SoilSensorClass {
public:
    static constexpr SensorConfig CONFIG{
        cfg::SOIL_SENSOR_ID,
        SoilReading::METRIC,
        SoilReading::FIELDS,
    };

    SoilSensorClass() = default;
    SoilSensorClass(const SoilSensorClass&) = delete;
    SoilSensorClass& operator=(const SoilSensorClass&) = delete;

    void begin() { 
		sample();
	}

    void sample();
    std::optional<SoilReading> lastReading() const { return latest; }

private:
    std::optional<SoilReading> latest;
};

extern SoilSensorClass SoilSensor;
