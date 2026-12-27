#include <arduino-timer.h>
#include <array>
#include "ClimateSensor.hpp"
#include "Clock.hpp"
#include "Config.hpp"
#include "Display.hpp"
#include "SoilSensor.hpp"
#include "Telemetry.hpp"

Timer<5> timer;

constexpr std::array SENSORS = {
    ClimateSensor.CONFIG,
    SoilSensor.CONFIG,
};

bool plotReadings(void*) {
    const auto climate = ClimateSensor.lastReading();
    const auto soil    = SoilSensor.lastReading();

    Serial.print(F("Temperature:"));
    Serial.print(climate ? climate->temperature : NAN);
    Serial.print(F(",Humidity:"));
    Serial.print(climate ? climate->humidity : NAN);
    Serial.print(F(",SoilMoisture:"));
    Serial.print(soil ? soil->moisture : NAN);
    Serial.println();

    return true;
}

bool readSensors(void*) {
    ClimateSensor.sample();
    SoilSensor.sample();
    return true;
}

bool refreshDisplay(void*) {
    Display.refresh(ClimateSensor.lastReading(), SoilSensor.lastReading(), Telemetry.address(), Clock.now());
    return true;
}

bool publishTelemetry(void*) {
    if (const auto reading = ClimateSensor.lastReading())
        Telemetry.publish(ClimateSensor.CONFIG.sensorId, *reading);
    if (const auto reading = SoilSensor.lastReading())
        Telemetry.publish(SoilSensor.CONFIG.sensorId, *reading);
    return true;
}

bool updateLed(void*) {
    static uint32_t flashes = 0;
    static bool ledOn = false;

    if (ledOn) {
        digitalWrite(LED_BUILTIN, HIGH);
        ledOn = false;
    } else if (flashes != Telemetry.publishCount()) {
        digitalWrite(LED_BUILTIN, LOW); // active-low
        ledOn = true;
        ++flashes;
    }
    return true;
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);

    ClimateSensor.begin();
    SoilSensor.begin();
    Display.begin();
    Telemetry.begin(SENSORS.data(), SENSORS.size());
    Clock.begin();

    timer.every(cfg::SAMPLE_INTERVAL_MS,  readSensors);
    timer.every(cfg::PLOT_INTERVAL_MS,    plotReadings);
    timer.every(cfg::DISPLAY_INTERVAL_MS, refreshDisplay);
    timer.every(cfg::PUBLISH_INTERVAL_MS, publishTelemetry);
    timer.every(cfg::LED_FLASH_MS,        updateLed);
}

void loop() {
    Telemetry.loop();
    timer.tick();
}
