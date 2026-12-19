#ifndef PRESENTATION_API_LIGHT_API_PROTOCOL_H
#define PRESENTATION_API_LIGHT_API_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

// Board-independent part of the HTTP API: request validation and JSON responses.
// Kept free of Arduino types so it can be tested on the host (pio test -e native).
namespace LightApiProtocol {

constexpr int MIN_LEVEL_PERCENT = 0;
constexpr int MAX_LEVEL_PERCENT = 100;
constexpr int MIN_TIMER_MINUTES = 0;  // 0 cancels the timer
constexpr int MAX_TIMER_MINUTES = 240;

enum class Zone { ALL, FRONT, MIDDLE, BACK };

enum class Error {
    NONE,
    MISSING_ZONE,
    UNKNOWN_ZONE,
    MISSING_LEVEL,
    INVALID_LEVEL,
    MISSING_MINUTES,
    INVALID_MINUTES,
};

struct LightCommand {
    Zone zone;
    int levelPercent;
};

// Target levels in percent, the off timer and the last temperature reading.
struct State {
    int frontPercent;
    int middlePercent;
    int backPercent;
    bool timerActive;
    uint32_t timerRemainingMs;
    float temperatureC;  // raw sensor value; unavailable readings become null
};

// A missing parameter is nullptr. Numbers must be plain decimal digits.
// out is written only when the result is Error::NONE.
Error parseLightCommand(const char* zone, const char* level, LightCommand& out);
Error parseTimerMinutes(const char* minutes, int& out);

// Machine-readable error code, e.g. "unknown_zone"; "" for Error::NONE.
const char* errorCode(Error error);

// False before the first read, for DS18B20 "disconnected" (-127 °C),
// non-finite and out-of-range values.
bool isTemperatureAvailable(float temperatureC);

// Write NUL-terminated JSON into buffer. Return its length, or 0 if it does not fit.
size_t formatState(const State& state, char* buffer, size_t size);
size_t formatError(Error error, char* buffer, size_t size);

}  // namespace LightApiProtocol

#endif  // PRESENTATION_API_LIGHT_API_PROTOCOL_H
