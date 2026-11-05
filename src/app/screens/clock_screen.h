#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "core/wall_time.h"
#include "ui/screen.h"
#include "ui/theme.h"
#include "ui/toast.h"

typedef enum ClockField {
    CLOCK_FIELD_HOUR,
    CLOCK_FIELD_MINUTE,
    CLOCK_FIELD_DAY,
    CLOCK_FIELD_MONTH,
    CLOCK_FIELD_YEAR,
    CLOCK_FIELD_COUNT
} ClockField;

typedef struct ClockScreen {
    Screen screen;
    const Theme *theme;
    Toast *toast;
    WallTime time;
    ClockField field;
    bool changed;
} ClockScreen;

Screen *clock_screen_init(ClockScreen *clock, const Theme *theme, Toast *toast);
ScreenAction clock_screen_open(void *context);
const char *clock_screen_summary(const void *context);
WallTime clock_screen_step(WallTime time, ClockField field, int delta);
