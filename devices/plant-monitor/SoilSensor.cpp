#include "SoilSensor.hpp"

SoilSensorClass SoilSensor;

void SoilSensorClass::sample() {
    const int raw = analogRead(cfg::SOIL_PIN);

    long moisture = map(raw, cfg::SOIL_DRY_ADC, cfg::SOIL_WET_ADC, 0, 100);
    moisture = constrain(moisture, 0, 100);

    latest = SoilReading{ static_cast<uint8_t>(moisture) };
}

JsonDocument SoilReading::toJson() const {
    JsonDocument doc;
    doc[MOISTURE.name] = moisture;

    return doc;
}
