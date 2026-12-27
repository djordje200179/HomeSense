#include "ClimateSensor.hpp"

ClimateSensorClass ClimateSensor;

void ClimateSensorClass::begin() {
    dht.begin();
    sample();
}

void ClimateSensorClass::sample() {
    const ClimateReading reading{ dht.readTemperature(), dht.readHumidity() };
    if (isnan(reading.temperature) || isnan(reading.humidity)) {
        Serial.println(F("ERROR: Failed to read from the climate sensor!"));
        return;
    }
    latest = reading;
}

JsonDocument ClimateReading::toJson() const {
    JsonDocument doc;
    doc[TEMPERATURE.name] = temperature;
    doc[HUMIDITY.name] = humidity;

    return doc;
}
