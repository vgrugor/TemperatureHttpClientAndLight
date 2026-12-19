#include "presentation/api/LightApiProtocol.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace LightApiProtocol {

namespace {

// DS18B20 datasheet range; DallasTemperature reports -127 °C when the sensor is missing.
constexpr float MIN_SENSOR_TEMPERATURE_C = -55.0f;
constexpr float MAX_SENSOR_TEMPERATURE_C = 125.0f;
// Sensor::value starts at __FLT_MIN__ until the first read.
constexpr float UNREAD_SENSOR_VALUE = FLT_MIN;

bool parseBoundedInt(const char* text, int min, int max, int& out) {
    if (text == nullptr || *text == '\0') {
        return false;
    }

    int value = 0;
    for (const char* digit = text; *digit != '\0'; digit++) {
        if (*digit < '0' || *digit > '9') {
            return false;
        }

        value = value * 10 + (*digit - '0');

        if (value > max) {
            return false;
        }
    }

    if (value < min) {
        return false;
    }

    out = value;

    return true;
}

bool parseZone(const char* text, Zone& out) {
    static const struct {
        const char* name;
        Zone zone;
    } ZONES[] = {
        {"all", Zone::ALL},
        {"front", Zone::FRONT},
        {"middle", Zone::MIDDLE},
        {"back", Zone::BACK},
    };

    for (const auto& entry : ZONES) {
        if (strcmp(text, entry.name) == 0) {
            out = entry.zone;

            return true;
        }
    }

    return false;
}

}  // namespace

Error parseLightCommand(const char* zone, const char* level, LightCommand& out) {
    if (zone == nullptr) {
        return Error::MISSING_ZONE;
    }

    Zone parsedZone;
    if (!parseZone(zone, parsedZone)) {
        return Error::UNKNOWN_ZONE;
    }

    if (level == nullptr) {
        return Error::MISSING_LEVEL;
    }

    int parsedLevel;
    if (!parseBoundedInt(level, MIN_LEVEL_PERCENT, MAX_LEVEL_PERCENT, parsedLevel)) {
        return Error::INVALID_LEVEL;
    }

    out = {parsedZone, parsedLevel};

    return Error::NONE;
}

Error parseTimerMinutes(const char* minutes, int& out) {
    if (minutes == nullptr) {
        return Error::MISSING_MINUTES;
    }

    if (!parseBoundedInt(minutes, MIN_TIMER_MINUTES, MAX_TIMER_MINUTES, out)) {
        return Error::INVALID_MINUTES;
    }

    return Error::NONE;
}

const char* errorCode(Error error) {
    switch (error) {
        case Error::NONE:
            return "";
        case Error::MISSING_ZONE:
            return "missing_zone";
        case Error::UNKNOWN_ZONE:
            return "unknown_zone";
        case Error::MISSING_LEVEL:
            return "missing_level";
        case Error::INVALID_LEVEL:
            return "invalid_level";
        case Error::MISSING_MINUTES:
            return "missing_minutes";
        case Error::INVALID_MINUTES:
            return "invalid_minutes";
    }

    return "unknown_error";
}

bool isTemperatureAvailable(float temperatureC) {
    return isfinite(temperatureC)
        && temperatureC != UNREAD_SENSOR_VALUE
        && temperatureC >= MIN_SENSOR_TEMPERATURE_C
        && temperatureC <= MAX_SENSOR_TEMPERATURE_C;
}

size_t formatState(const State& state, char* buffer, size_t size) {
    char all[8] = "null";
    if (state.frontPercent == state.middlePercent && state.middlePercent == state.backPercent) {
        snprintf(all, sizeof(all), "%d", state.frontPercent);
    }

    char timer[16] = "null";
    if (state.timerActive) {
        // Round up so a running timer never reports 0 s.
        unsigned long seconds = (state.timerRemainingMs + 999UL) / 1000UL;
        snprintf(timer, sizeof(timer), "%lu", seconds);
    }

    char temperature[16] = "null";
    if (isTemperatureAvailable(state.temperatureC)) {
        snprintf(temperature, sizeof(temperature), "%.2f", state.temperatureC);
    }

    int length = snprintf(
        buffer,
        size,
        "{\"levels\":{\"all\":%s,\"front\":%d,\"middle\":%d,\"back\":%d},"
        "\"timer_remaining_s\":%s,\"temperature_c\":%s}",
        all,
        state.frontPercent,
        state.middlePercent,
        state.backPercent,
        timer,
        temperature
    );

    if (length < 0 || static_cast<size_t>(length) >= size) {
        return 0;
    }

    return static_cast<size_t>(length);
}

size_t formatError(Error error, char* buffer, size_t size) {
    int length = snprintf(buffer, size, "{\"error\":\"%s\"}", errorCode(error));

    if (length < 0 || static_cast<size_t>(length) >= size) {
        return 0;
    }

    return static_cast<size_t>(length);
}

}  // namespace LightApiProtocol
