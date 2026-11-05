#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    WALL_TIME_RTC_BYTES = 7,
    WALL_TIME_FIRST_YEAR = 2000,
    WALL_TIME_LAST_YEAR = 2099,
    WALL_TIME_TEXT_CAPACITY = 6
};

typedef struct WallTime {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} WallTime;

uint8_t wall_time_days_in_month(uint16_t year, uint8_t month);
bool wall_time_valid(WallTime time);
bool wall_time_from_rtc(const uint8_t registers[WALL_TIME_RTC_BYTES], WallTime *time);
void wall_time_to_rtc(WallTime time, uint8_t registers[WALL_TIME_RTC_BYTES]);
void wall_time_clock_text(WallTime time, char *text, size_t capacity);
