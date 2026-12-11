#include "check.h"
#include "sound/replay_gain.h"

static bool parses_to(const char *text, int32_t expected)
{
    int32_t value = 0;
    return replay_gain_parse(text, &value) && value == expected;
}

static bool near(uint32_t value, uint32_t expected, uint32_t slack)
{
    return value + slack >= expected && value <= expected + slack;
}

static void gain_tags_read_in_hundredths_of_a_decibel(void)
{
    CHECK(parses_to("-6.54 dB", -654));
    CHECK(parses_to("+2.5 dB", 250));
    CHECK(parses_to("  3 dB", 300));
    CHECK(parses_to("-0.123456 dB", -12));
    CHECK(parses_to("-99.00 dB", -6000));
    int32_t value = 0;
    CHECK(!replay_gain_parse("loud", &value));
    CHECK(!replay_gain_parse("", &value));
}

static void peaks_read_as_a_fraction_of_full_scale(void)
{
    CHECK_EQUAL(65536u, replay_gain_peak_q16("1.000000"));
    CHECK(near(replay_gain_peak_q16("0.988"), 64750, 1));
    CHECK(near(replay_gain_peak_q16("1.25"), 81920, 1));
    CHECK_EQUAL(0u, replay_gain_peak_q16("none"));
}

static void decibels_become_a_multiplier(void)
{
    CHECK_EQUAL(65536u, replay_gain_multiplier(0, 0));
    CHECK(near(replay_gain_multiplier(-600, 0), 32846, 40));
    CHECK(near(replay_gain_multiplier(-1000, 0), 20724, 30));
    CHECK(near(replay_gain_multiplier(-654, 0), 30866, 40));
    CHECK(near(replay_gain_multiplier(350, 0), 98057, 120));
    CHECK(near(replay_gain_multiplier(99, 0), 73448, 80));
}

static void boosts_stop_at_six_decibels(void)
{
    CHECK(near(replay_gain_multiplier(1200, 0), 130762, 150));
}

static void boosts_never_push_the_peak_past_full_scale(void)
{
    uint32_t peak = replay_gain_peak_q16("0.9");
    CHECK(near(replay_gain_multiplier(300, peak), 72818, 2));
    CHECK(near(replay_gain_multiplier(-600, replay_gain_peak_q16("1.5")), 32846, 40));
    CHECK(near(replay_gain_multiplier(-200, replay_gain_peak_q16("1.5")), 43690, 2));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(gain_tags_read_in_hundredths_of_a_decibel),
        TEST_CASE(peaks_read_as_a_fraction_of_full_scale),
        TEST_CASE(decibels_become_a_multiplier),
        TEST_CASE(boosts_stop_at_six_decibels),
        TEST_CASE(boosts_never_push_the_peak_past_full_scale),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
