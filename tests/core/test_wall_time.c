#include <string.h>

#include "check.h"
#include "core/wall_time.h"

static const WallTime TEATIME = {
    .year = 2026, .month = 11, .day = 5, .hour = 16, .minute = 7, .second = 42};

static void a_time_survives_the_round_trip_through_the_chip(void)
{
    uint8_t registers[WALL_TIME_RTC_BYTES];
    wall_time_to_rtc(TEATIME, registers);
    CHECK_EQUAL(0x42, registers[0]);
    CHECK_EQUAL(0x07, registers[1]);
    CHECK_EQUAL(0x16, registers[2]);
    CHECK_EQUAL(0x05, registers[3]);
    CHECK_EQUAL(0x11, registers[5]);
    CHECK_EQUAL(0x26, registers[6]);
    WallTime read;
    CHECK(wall_time_from_rtc(registers, &read));
    CHECK(memcmp(&TEATIME, &read, sizeof read) == 0);
}

static void the_weekday_is_worked_out_from_the_date(void)
{
    uint8_t registers[WALL_TIME_RTC_BYTES];
    wall_time_to_rtc(TEATIME, registers);
    CHECK_EQUAL(4, registers[4]);
    wall_time_to_rtc((WallTime){.year = 2000, .month = 1, .day = 1}, registers);
    CHECK_EQUAL(6, registers[4]);
}

static void a_chip_that_lost_power_has_no_time(void)
{
    uint8_t registers[WALL_TIME_RTC_BYTES];
    wall_time_to_rtc(TEATIME, registers);
    registers[0] |= 0x80;
    WallTime read;
    CHECK(!wall_time_from_rtc(registers, &read));
}

static void nonsense_registers_are_refused(void)
{
    uint8_t registers[WALL_TIME_RTC_BYTES];
    wall_time_to_rtc(TEATIME, registers);
    registers[2] = 0x25;
    WallTime read;
    CHECK(!wall_time_from_rtc(registers, &read));
    wall_time_to_rtc(TEATIME, registers);
    registers[1] = 0x0A;
    CHECK(!wall_time_from_rtc(registers, &read));
    wall_time_to_rtc((WallTime){.year = 2026, .month = 2, .day = 28}, registers);
    registers[3] = 0x30;
    CHECK(!wall_time_from_rtc(registers, &read));
}

static void february_has_a_leap_day_every_fourth_year(void)
{
    CHECK_EQUAL(29, wall_time_days_in_month(2028, 2));
    CHECK_EQUAL(28, wall_time_days_in_month(2026, 2));
    CHECK_EQUAL(31, wall_time_days_in_month(2026, 12));
    CHECK_EQUAL(0, wall_time_days_in_month(2026, 13));
}

static void the_clock_reads_in_twenty_four_hours(void)
{
    char text[WALL_TIME_TEXT_CAPACITY];
    wall_time_clock_text(TEATIME, text, sizeof text);
    CHECK(strcmp("16:07", text) == 0);
    wall_time_clock_text((WallTime){.year = 2026, .month = 1, .day = 1, .hour = 0, .minute = 5},
                         text, sizeof text);
    CHECK(strcmp("00:05", text) == 0);
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(a_time_survives_the_round_trip_through_the_chip),
        TEST_CASE(the_weekday_is_worked_out_from_the_date),
        TEST_CASE(a_chip_that_lost_power_has_no_time),
        TEST_CASE(nonsense_registers_are_refused),
        TEST_CASE(february_has_a_leap_day_every_fourth_year),
        TEST_CASE(the_clock_reads_in_twenty_four_hours),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
