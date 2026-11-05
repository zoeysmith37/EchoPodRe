#include "core/wall_time.h"

#include "core/string_builder.h"

enum {
    LOW_VOLTAGE = 0x80,
    SECONDS_MASK = 0x7F,
    MINUTES_MASK = 0x7F,
    HOURS_MASK = 0x3F,
    DAYS_MASK = 0x3F,
    WEEKDAY_MASK = 0x07,
    MONTHS_MASK = 0x1F,
    DECIMAL = 10,
    NIBBLE_SHIFT = 4,
    NIBBLE_MASK = 0x0F,
    FEBRUARY = 2,
    MONTHS = 12,
    HOURS = 24,
    MINUTES = 60,
    LEAP_EVERY = 4,
    DAYS_IN_WEEK = 7,
    SATURDAY_2000 = 6
};

static const uint8_t DAYS[MONTHS] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

uint8_t wall_time_days_in_month(uint16_t year, uint8_t month)
{
    if (month < 1 || month > MONTHS) {
        return 0;
    }
    bool leap = year % LEAP_EVERY == 0;
    return (uint8_t)(DAYS[month - 1] + (month == FEBRUARY && leap ? 1 : 0));
}

bool wall_time_valid(WallTime time)
{
    return time.year >= WALL_TIME_FIRST_YEAR && time.year <= WALL_TIME_LAST_YEAR && time.day >= 1 &&
           time.day <= wall_time_days_in_month(time.year, time.month) && time.hour < HOURS &&
           time.minute < MINUTES && time.second < MINUTES;
}

static bool bcd_value(uint8_t bcd, uint8_t *value)
{
    uint8_t tens = bcd >> NIBBLE_SHIFT;
    uint8_t units = bcd & NIBBLE_MASK;
    *value = (uint8_t)(tens * DECIMAL + units);
    return tens < DECIMAL && units < DECIMAL;
}

static uint8_t bcd_of(uint8_t value)
{
    return (uint8_t)((value / DECIMAL) << NIBBLE_SHIFT | value % DECIMAL);
}

bool wall_time_from_rtc(const uint8_t registers[WALL_TIME_RTC_BYTES], WallTime *time)
{
    uint8_t year = 0;
    WallTime read = {0};
    if ((registers[0] & LOW_VOLTAGE) != 0 ||
        !bcd_value(registers[0] & SECONDS_MASK, &read.second) ||
        !bcd_value(registers[1] & MINUTES_MASK, &read.minute) ||
        !bcd_value(registers[2] & HOURS_MASK, &read.hour) ||
        !bcd_value(registers[3] & DAYS_MASK, &read.day) ||
        !bcd_value(registers[5] & MONTHS_MASK, &read.month) || !bcd_value(registers[6], &year)) {
        return false;
    }
    read.year = (uint16_t)(WALL_TIME_FIRST_YEAR + year);
    if (!wall_time_valid(read)) {
        return false;
    }
    *time = read;
    return true;
}

static uint8_t weekday_of(WallTime time)
{
    uint32_t days = 0;
    for (uint16_t year = WALL_TIME_FIRST_YEAR; year < time.year; year++) {
        days += year % LEAP_EVERY == 0 ? 366u : 365u;
    }
    for (uint8_t month = 1; month < time.month; month++) {
        days += wall_time_days_in_month(time.year, month);
    }
    days += time.day - 1u;
    return (uint8_t)((days + SATURDAY_2000) % DAYS_IN_WEEK);
}

void wall_time_to_rtc(WallTime time, uint8_t registers[WALL_TIME_RTC_BYTES])
{
    registers[0] = bcd_of(time.second);
    registers[1] = bcd_of(time.minute);
    registers[2] = bcd_of(time.hour);
    registers[3] = bcd_of(time.day);
    registers[4] = weekday_of(time) & WEEKDAY_MASK;
    registers[5] = bcd_of(time.month);
    registers[6] = bcd_of((uint8_t)(time.year - WALL_TIME_FIRST_YEAR));
}

static void two_digits(StringBuilder *builder, uint8_t value)
{
    string_builder_append_char(builder, (char)('0' + value / DECIMAL));
    string_builder_append_char(builder, (char)('0' + value % DECIMAL));
}

void wall_time_clock_text(WallTime time, char *text, size_t capacity)
{
    StringBuilder builder = string_builder_make(text, capacity);
    two_digits(&builder, time.hour);
    string_builder_append_char(&builder, ':');
    two_digits(&builder, time.minute);
}
