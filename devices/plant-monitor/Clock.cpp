#include "Clock.hpp"
#include <Arduino.h>
#include "Config.hpp"

ClockClass Clock;

void ClockClass::begin() {
    configTime(cfg::TIME_ZONE, cfg::NTP_SERVER);
    Serial.println(F("Clock initialized; waiting for NTP synchronization."));
}

std::optional<time_t> ClockClass::now() const {
    const time_t currentTime = time(nullptr);
    if (currentTime < MIN_VALID_TIME)
        return std::nullopt;

    return currentTime;
}
