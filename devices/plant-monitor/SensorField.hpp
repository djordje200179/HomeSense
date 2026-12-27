#pragma once

#include <initializer_list>

struct SensorField {
    const char* name;
    const char* unit;
};

struct SensorConfig {
    const char* sensorId;
    const char* metric;
    std::initializer_list<SensorField> fields;
};
