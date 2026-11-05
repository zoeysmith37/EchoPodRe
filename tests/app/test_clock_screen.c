#include <string.h>

#include "check.h"
#include "default_theme.h"
#include "fake_hal.h"
#include "screens/clock_screen.h"

enum {
    NOW_MS = 1000
};

static ClockScreen clock;
static Toast toast;

static Screen *open_clock(void)
{
    Screen *screen = clock_screen_init(&clock, &DEFAULT_THEME, &toast);
    screen->enter(screen->context, NOW_MS);
    return screen;
}

static KeyEvent press(Key key)
{
    return (KeyEvent){.key = key, .gesture = KEY_GESTURE_PRESS};
}

static WallTime noon_on(uint16_t year, uint8_t month, uint8_t day)
{
    return (WallTime){.year = year, .month = month, .day = day, .hour = 12};
}

static void steps_wrap_round_each_field(void)
{
    WallTime time = {.year = 2026, .month = 12, .day = 31, .hour = 23, .minute = 59};
    WallTime later = clock_screen_step(time, CLOCK_FIELD_MINUTE, 1);
    CHECK(later.minute == 0 && later.hour == 23);
    CHECK(clock_screen_step(time, CLOCK_FIELD_HOUR, 1).hour == 0);
    CHECK(clock_screen_step(time, CLOCK_FIELD_MONTH, 1).month == 1);
    CHECK(clock_screen_step(time, CLOCK_FIELD_DAY, 1).day == 1);
    CHECK(clock_screen_step(noon_on(2026, 1, 1), CLOCK_FIELD_DAY, -1).day == 31);
    CHECK(clock_screen_step(noon_on(2099, 1, 1), CLOCK_FIELD_YEAR, 1).year == 2000);
}

static void changing_month_keeps_the_day_inside_it(void)
{
    WallTime time = clock_screen_step(noon_on(2026, 1, 31), CLOCK_FIELD_MONTH, 1);
    CHECK(time.month == 2 && time.day == 28);
    time = clock_screen_step(noon_on(2028, 3, 30), CLOCK_FIELD_MONTH, -1);
    CHECK(time.day == 29);
}

static void the_screen_starts_from_the_chip_time(void)
{
    fake_hal_reset();
    fake_hal_set_wall_clock(
        true, (WallTime){.year = 2027, .month = 5, .day = 9, .hour = 7, .minute = 30});
    open_clock();
    CHECK(clock.time.year == 2027 && clock.time.hour == 7 && clock.time.minute == 30);
}

static void adjusting_and_leaving_writes_the_chip(void)
{
    fake_hal_reset();
    fake_hal_set_wall_clock(true, noon_on(2026, 6, 1));
    Screen *screen = open_clock();
    screen->handle_key(screen->context, press(KEY_VOLUME_UP), NOW_MS);
    screen->handle_key(screen->context, press(KEY_PLAY), NOW_MS);
    screen->handle_key(screen->context, press(KEY_VOLUME_DOWN), NOW_MS);
    ScreenAction action = screen->handle_key(screen->context, press(KEY_BACK), NOW_MS);
    CHECK(action.type == SCREEN_ACTION_POP);
    WallTime saved = fake_hal_wall_clock();
    CHECK(saved.hour == 13 && saved.minute == 59 && saved.day == 1);
}

static void leaving_untouched_writes_nothing(void)
{
    fake_hal_reset();
    fake_hal_set_wall_clock(true, noon_on(2026, 6, 1));
    Screen *screen = open_clock();
    fake_hal_set_wall_clock(true, noon_on(2030, 1, 1));
    screen->handle_key(screen->context, press(KEY_BACK), NOW_MS);
    CHECK(fake_hal_wall_clock().year == 2030);
}

static uint32_t later_ms = NOW_MS;

static void move_on(void)
{
    later_ms += 5000;
    fake_hal_set_milliseconds(later_ms);
}

static void a_missing_chip_starts_at_a_default_and_reads_not_set(void)
{
    fake_hal_reset();
    move_on();
    fake_hal_set_wall_clock(false, (WallTime){0});
    open_clock();
    CHECK(clock.time.year == 2026 && clock.time.month == 1 && clock.time.day == 1);
    CHECK(strcmp("Not set", clock_screen_summary(&clock)) == 0);
}

static void the_summary_reads_hours_and_minutes(void)
{
    fake_hal_reset();
    move_on();
    fake_hal_set_wall_clock(true,
                            (WallTime){.year = 2026, .month = 3, .day = 4, .hour = 9, .minute = 5});
    CHECK(strcmp("09:05", clock_screen_summary(&clock)) == 0);
}

static void the_summary_reads_the_chip_at_most_once_a_second(void)
{
    fake_hal_reset();
    move_on();
    fake_hal_set_wall_clock(true, (WallTime){.year = 2026, .month = 3, .day = 4, .hour = 9});
    clock_screen_summary(&clock);
    int reads = fake_hal_wall_clock_reads();
    for (int frame = 0; frame < 30; frame++) {
        clock_screen_summary(&clock);
    }
    CHECK_EQUAL(reads, fake_hal_wall_clock_reads());
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(steps_wrap_round_each_field),
        TEST_CASE(changing_month_keeps_the_day_inside_it),
        TEST_CASE(the_screen_starts_from_the_chip_time),
        TEST_CASE(adjusting_and_leaving_writes_the_chip),
        TEST_CASE(leaving_untouched_writes_nothing),
        TEST_CASE(a_missing_chip_starts_at_a_default_and_reads_not_set),
        TEST_CASE(the_summary_reads_hours_and_minutes),
        TEST_CASE(the_summary_reads_the_chip_at_most_once_a_second),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
