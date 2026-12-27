#pragma once

#include <optional>
#include <time.h>

class ClockClass {
public:
    ClockClass() = default;
    ClockClass(const ClockClass&) = delete;
    ClockClass& operator=(const ClockClass&) = delete;

    void begin();

    std::optional<time_t> now() const;

private:
    static constexpr time_t MIN_VALID_TIME = 1767225600; // 2026-01-01 00:00 UTC
};

extern ClockClass Clock;
