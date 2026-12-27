#pragma once

#include <optional>
#include <ArduinoJson.h>
#include <DHT.h>
#include "Config.hpp"
#include "SensorField.hpp"

struct ClimateReading {
    static constexpr char METRIC[] = "climate";
    static constexpr SensorField TEMPERATURE{"temperature", "degC"};
    static constexpr SensorField HUMIDITY{"humidity", "%"};
    static constexpr std::initializer_list<SensorField> FIELDS = { TEMPERATURE, HUMIDITY };

    float temperature;
    float humidity;

    JsonDocument toJson() const;
};

class ClimateSensorClass {
public:
    static constexpr SensorConfig CONFIG{
        cfg::CLIMATE_SENSOR_ID,
        ClimateReading::METRIC,
        ClimateReading::FIELDS,
    };

    ClimateSensorClass() = default;
    ClimateSensorClass(const ClimateSensorClass&) = delete;
    ClimateSensorClass& operator=(const ClimateSensorClass&) = delete;

    void begin();
    void sample();
    std::optional<ClimateReading> lastReading() const { return latest; }

private:
    DHT dht = DHT(cfg::DHT_PIN, cfg::DHT_MODEL);
    std::optional<ClimateReading> latest;
};

extern ClimateSensorClass ClimateSensor;
