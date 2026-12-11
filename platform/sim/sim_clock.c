#include "sim_clock.h"

#include <SDL.h>
#include <stdbool.h>
#include <time.h>

#include "hal/clock.h"

enum {
    MICROSECONDS_PER_SECOND = 1000000
};

typedef struct SimClock {
    bool virtual_time;
    uint32_t virtual_ms;
} SimClock;

static SimClock clock_state;
static int64_t wall_offset_seconds;

void sim_clock_use_virtual_time(uint32_t start_ms)
{
    clock_state = (SimClock){.virtual_time = true, .virtual_ms = start_ms};
}

void sim_clock_advance(uint32_t milliseconds)
{
    clock_state.virtual_ms += milliseconds;
}

uint32_t hal_clock_milliseconds(void)
{
    return clock_state.virtual_time ? clock_state.virtual_ms : (uint32_t)SDL_GetTicks64();
}

uint32_t hal_clock_microseconds(void)
{
    uint64_t counter = SDL_GetPerformanceCounter();
    uint64_t frequency = SDL_GetPerformanceFrequency();
    uint64_t whole_seconds = counter / frequency;
    uint64_t remainder = counter % frequency;
    return (uint32_t)(whole_seconds * MICROSECONDS_PER_SECOND +
                      remainder * MICROSECONDS_PER_SECOND / frequency);
}

bool hal_wall_clock_read(WallTime *time_out)
{
    time_t now = time(NULL) + (time_t)wall_offset_seconds;
    const struct tm *found = localtime(&now);
    if (found == NULL) {
        return false;
    }
    struct tm local = *found;
    WallTime read = {.year = (uint16_t)(local.tm_year + 1900),
                     .month = (uint8_t)(local.tm_mon + 1),
                     .day = (uint8_t)local.tm_mday,
                     .hour = (uint8_t)local.tm_hour,
                     .minute = (uint8_t)local.tm_min,
                     .second = (uint8_t)(local.tm_sec < 60 ? local.tm_sec : 59)};
    if (!wall_time_valid(read)) {
        return false;
    }
    *time_out = read;
    return true;
}

bool hal_wall_clock_write(WallTime wanted)
{
    if (!wall_time_valid(wanted)) {
        return false;
    }
    struct tm local = {.tm_year = wanted.year - 1900,
                       .tm_mon = wanted.month - 1,
                       .tm_mday = wanted.day,
                       .tm_hour = wanted.hour,
                       .tm_min = wanted.minute,
                       .tm_sec = wanted.second,
                       .tm_isdst = -1};
    time_t target = mktime(&local);
    if (target == (time_t)-1) {
        return false;
    }
    wall_offset_seconds = (int64_t)(target - time(NULL));
    return true;
}
