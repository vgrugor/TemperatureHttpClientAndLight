#include <float.h>
#include <math.h>
#include <string.h>

#include <unity.h>

#include "presentation/api/LightApiProtocol.h"

using namespace LightApiProtocol;

namespace {

State makeState(int front, int middle, int back) {
    return {front, middle, back, false, 0, 21.5f};
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_light_command_accepts_every_zone_and_bounds() {
    LightCommand command;

    TEST_ASSERT_EQUAL(Error::NONE, parseLightCommand("all", "0", command));
    TEST_ASSERT_EQUAL(Zone::ALL, command.zone);
    TEST_ASSERT_EQUAL(0, command.levelPercent);

    TEST_ASSERT_EQUAL(Error::NONE, parseLightCommand("front", "100", command));
    TEST_ASSERT_EQUAL(Zone::FRONT, command.zone);
    TEST_ASSERT_EQUAL(100, command.levelPercent);

    TEST_ASSERT_EQUAL(Error::NONE, parseLightCommand("middle", "050", command));
    TEST_ASSERT_EQUAL(Zone::MIDDLE, command.zone);
    TEST_ASSERT_EQUAL(50, command.levelPercent);

    TEST_ASSERT_EQUAL(Error::NONE, parseLightCommand("back", "7", command));
    TEST_ASSERT_EQUAL(Zone::BACK, command.zone);
}

void test_light_command_reports_missing_and_unknown_zone() {
    LightCommand command;

    TEST_ASSERT_EQUAL(Error::MISSING_ZONE, parseLightCommand(nullptr, "50", command));
    TEST_ASSERT_EQUAL(Error::UNKNOWN_ZONE, parseLightCommand("kitchen", "50", command));
    TEST_ASSERT_EQUAL(Error::UNKNOWN_ZONE, parseLightCommand("ALL", "50", command));
    TEST_ASSERT_EQUAL(Error::UNKNOWN_ZONE, parseLightCommand("", "50", command));
}

void test_light_command_rejects_malformed_levels() {
    LightCommand command;
    const char* invalidLevels[] = {"", "101", "-1", "+5", "5.0", "5%", " 5", "abc", "99999999999"};

    TEST_ASSERT_EQUAL(Error::MISSING_LEVEL, parseLightCommand("all", nullptr, command));

    for (const char* level : invalidLevels) {
        TEST_ASSERT_EQUAL_MESSAGE(Error::INVALID_LEVEL, parseLightCommand("all", level, command), level);
    }
}

void test_light_command_leaves_output_untouched_on_error() {
    LightCommand command = {Zone::BACK, 42};

    parseLightCommand("all", "101", command);

    TEST_ASSERT_EQUAL(Zone::BACK, command.zone);
    TEST_ASSERT_EQUAL(42, command.levelPercent);
}

void test_timer_minutes_accepts_zero_to_maximum() {
    int minutes = -1;

    TEST_ASSERT_EQUAL(Error::NONE, parseTimerMinutes("0", minutes));
    TEST_ASSERT_EQUAL(0, minutes);
    TEST_ASSERT_EQUAL(Error::NONE, parseTimerMinutes("240", minutes));
    TEST_ASSERT_EQUAL(240, minutes);
}

void test_timer_minutes_rejects_missing_and_out_of_range() {
    int minutes = 7;

    TEST_ASSERT_EQUAL(Error::MISSING_MINUTES, parseTimerMinutes(nullptr, minutes));
    TEST_ASSERT_EQUAL(Error::INVALID_MINUTES, parseTimerMinutes("241", minutes));
    TEST_ASSERT_EQUAL(Error::INVALID_MINUTES, parseTimerMinutes("-5", minutes));
    TEST_ASSERT_EQUAL(Error::INVALID_MINUTES, parseTimerMinutes("", minutes));
    TEST_ASSERT_EQUAL(7, minutes);
}

void test_state_with_equal_zones_reports_all_level() {
    char body[160];

    TEST_ASSERT_NOT_EQUAL(0, formatState(makeState(50, 50, 50), body, sizeof(body)));
    TEST_ASSERT_EQUAL_STRING(
        "{\"levels\":{\"all\":50,\"front\":50,\"middle\":50,\"back\":50},"
        "\"timer_remaining_s\":null,\"temperature_c\":21.50}",
        body
    );
}

void test_state_with_different_zones_reports_all_as_null() {
    char body[160];

    formatState(makeState(10, 0, 100), body, sizeof(body));

    TEST_ASSERT_NOT_NULL(strstr(body, "{\"all\":null,\"front\":10,\"middle\":0,\"back\":100}"));
}

void test_state_rounds_timer_up_to_whole_seconds() {
    char body[160];
    State state = makeState(0, 0, 0);
    state.timerActive = true;

    state.timerRemainingMs = 1;
    formatState(state, body, sizeof(body));
    TEST_ASSERT_NOT_NULL(strstr(body, "\"timer_remaining_s\":1,"));

    state.timerRemainingMs = 1800000;
    formatState(state, body, sizeof(body));
    TEST_ASSERT_NOT_NULL(strstr(body, "\"timer_remaining_s\":1800,"));

    state.timerRemainingMs = 0;
    formatState(state, body, sizeof(body));
    TEST_ASSERT_NOT_NULL(strstr(body, "\"timer_remaining_s\":0,"));
}

void test_state_reports_unavailable_temperature_as_null() {
    char body[160];
    State state = makeState(0, 0, 0);
    const float unavailable[] = {FLT_MIN, -127.0f, NAN, INFINITY, 126.0f, -56.0f};

    for (float temperature : unavailable) {
        state.temperatureC = temperature;
        formatState(state, body, sizeof(body));
        TEST_ASSERT_NOT_NULL(strstr(body, "\"temperature_c\":null}"));
    }
}

void test_state_keeps_real_zero_and_negative_temperature() {
    char body[160];
    State state = makeState(0, 0, 0);

    state.temperatureC = 0.0f;
    formatState(state, body, sizeof(body));
    TEST_ASSERT_NOT_NULL(strstr(body, "\"temperature_c\":0.00}"));

    state.temperatureC = -12.25f;
    formatState(state, body, sizeof(body));
    TEST_ASSERT_NOT_NULL(strstr(body, "\"temperature_c\":-12.25}"));
}

void test_state_fails_cleanly_when_buffer_is_too_small() {
    char body[16];

    TEST_ASSERT_EQUAL(0, formatState(makeState(50, 50, 50), body, sizeof(body)));
}

void test_longest_state_fits_controller_buffer() {
    char body[160];
    State state = {100, 99, 100, true, 240UL * 60UL * 1000UL, -55.0f};

    TEST_ASSERT_NOT_EQUAL(0, formatState(state, body, sizeof(body)));
}

void test_error_body_carries_machine_code() {
    char body[64];

    formatError(Error::UNKNOWN_ZONE, body, sizeof(body));
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"unknown_zone\"}", body);

    formatError(Error::INVALID_MINUTES, body, sizeof(body));
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"invalid_minutes\"}", body);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_light_command_accepts_every_zone_and_bounds);
    RUN_TEST(test_light_command_reports_missing_and_unknown_zone);
    RUN_TEST(test_light_command_rejects_malformed_levels);
    RUN_TEST(test_light_command_leaves_output_untouched_on_error);
    RUN_TEST(test_timer_minutes_accepts_zero_to_maximum);
    RUN_TEST(test_timer_minutes_rejects_missing_and_out_of_range);
    RUN_TEST(test_state_with_equal_zones_reports_all_level);
    RUN_TEST(test_state_with_different_zones_reports_all_as_null);
    RUN_TEST(test_state_rounds_timer_up_to_whole_seconds);
    RUN_TEST(test_state_reports_unavailable_temperature_as_null);
    RUN_TEST(test_state_keeps_real_zero_and_negative_temperature);
    RUN_TEST(test_state_fails_cleanly_when_buffer_is_too_small);
    RUN_TEST(test_longest_state_fits_controller_buffer);
    RUN_TEST(test_error_body_carries_machine_code);
    return UNITY_END();
}
