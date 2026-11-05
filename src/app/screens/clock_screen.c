#include "clock_screen.h"

#include "core/i18n.h"
#include "core/string_builder.h"
#include "hal/clock.h"
#include "ui/header.h"
#include "ui/label.h"
#include "ui/navigation.h"

enum {
    TIME_TOP = 44,
    DATE_TOP = 84,
    LINE_HEIGHT = 22,
    FIELD_PADDING = 3,
    FIELD_CAPACITY = 6,
    DEFAULT_YEAR = 2026,
    DEFAULT_HOUR = 12,
    HOURS = 24,
    MINUTES = 60,
    MONTHS = 12,
    YEARS = WALL_TIME_LAST_YEAR - WALL_TIME_FIRST_YEAR + 1,
    SUMMARY_PERIOD_MS = 1000
};

static const SoftKeys CLOCK_KEYS = {{
    [SOFT_KEY_VOLUME_DOWN] = {STR_KEY_MINUS, STRING_COUNT},
    [SOFT_KEY_VOLUME_UP] = {STR_KEY_PLUS, STRING_COUNT},
    [SOFT_KEY_PLAY] = {STR_KEY_NEXT_FIELD, STRING_COUNT},
    [SOFT_KEY_MENU] = {STRING_COUNT, STRING_COUNT},
    [SOFT_KEY_BACK] = {STR_KEY_SAVE, STR_KEY_HOLD_HOME},
}};

static int wrapped(int value, int low, int count)
{
    return low + ((value - low) % count + count) % count;
}

WallTime clock_screen_step(WallTime time, ClockField field, int delta)
{
    int values[CLOCK_FIELD_COUNT] = {time.hour, time.minute, time.day, time.month, time.year};
    static const uint16_t LOWEST[CLOCK_FIELD_COUNT] = {0, 0, 1, 1, WALL_TIME_FIRST_YEAR};
    static const uint8_t COUNTS[CLOCK_FIELD_COUNT] = {HOURS, MINUTES, 0, MONTHS, YEARS};
    int count =
        field == CLOCK_FIELD_DAY ? wall_time_days_in_month(time.year, time.month) : COUNTS[field];
    values[field] = wrapped(values[field] + delta, LOWEST[field], count);
    time = (WallTime){.year = (uint16_t)values[CLOCK_FIELD_YEAR],
                      .month = (uint8_t)values[CLOCK_FIELD_MONTH],
                      .day = (uint8_t)values[CLOCK_FIELD_DAY],
                      .hour = (uint8_t)values[CLOCK_FIELD_HOUR],
                      .minute = (uint8_t)values[CLOCK_FIELD_MINUTE]};
    uint8_t last = wall_time_days_in_month(time.year, time.month);
    time.day = time.day > last ? last : time.day;
    return time;
}

static void enter(void *context, uint32_t now_ms)
{
    (void)now_ms;
    ClockScreen *clock = context;
    clock->field = CLOCK_FIELD_HOUR;
    clock->changed = false;
    if (!hal_wall_clock_read(&clock->time)) {
        clock->time = (WallTime){.year = DEFAULT_YEAR, .month = 1, .day = 1, .hour = DEFAULT_HOUR};
    }
}

static ScreenAction leave(ClockScreen *clock, ScreenAction action)
{
    if (clock->changed) {
        bool saved = hal_wall_clock_write(clock->time);
        toast_show(clock->toast, i18n_text(saved ? STR_CLOCK_SAVED : STR_CLOCK_MISSING),
                   hal_clock_milliseconds());
    }
    return action;
}

static ScreenAction handle_key(void *context, KeyEvent event, uint32_t now_ms)
{
    (void)now_ms;
    ClockScreen *clock = context;
    NavigationIntent intent = navigation_from_key(event).intent;
    switch (intent) {
    case NAVIGATION_NEXT:
    case NAVIGATION_PREVIOUS:
        clock->time =
            clock_screen_step(clock->time, clock->field, intent == NAVIGATION_NEXT ? 1 : -1);
        clock->changed = true;
        return screen_action_none();
    case NAVIGATION_SELECT:
        clock->field = (ClockField)((clock->field + 1) % CLOCK_FIELD_COUNT);
        return screen_action_none();
    case NAVIGATION_BACK:
    case NAVIGATION_HOME:
        return leave(clock, navigation_exit_action(event));
    case NAVIGATION_OPTIONS:
    case NAVIGATION_NONE:
        return screen_action_none();
    }
    return screen_action_none();
}

static void update(void *context, uint32_t now_ms)
{
    (void)context;
    (void)now_ms;
}

static void field_text(const ClockScreen *clock, ClockField field, char *text, size_t capacity)
{
    StringBuilder builder = string_builder_make(text, capacity);
    unsigned value = field == CLOCK_FIELD_HOUR     ? clock->time.hour
                     : field == CLOCK_FIELD_MINUTE ? clock->time.minute
                     : field == CLOCK_FIELD_DAY    ? clock->time.day
                     : field == CLOCK_FIELD_MONTH  ? clock->time.month
                                                   : clock->time.year;
    if (value < 10) {
        string_builder_append_char(&builder, '0');
    }
    string_builder_append_unsigned(&builder, value);
}

typedef struct Piece {
    ClockField field;
    const char *separator;
} Piece;

static int piece_width(const ClockScreen *clock, const Font *font, Piece piece)
{
    if (piece.separator != NULL) {
        return text_width(font, piece.separator);
    }
    char text[FIELD_CAPACITY];
    field_text(clock, piece.field, text, sizeof text);
    return text_width(font, text) + 2 * FIELD_PADDING;
}

static void draw_line(const ClockScreen *clock, Canvas *canvas, int top, const Piece *pieces,
                      int count)
{
    const Theme *theme = clock->theme;
    const Font *font = theme->fonts.body;
    int total = 0;
    for (int index = 0; index < count; index++) {
        total += piece_width(clock, font, pieces[index]);
    }
    int x = (theme->metrics.screen_width - total) / 2;
    for (int index = 0; index < count; index++) {
        Piece piece = pieces[index];
        int width = piece_width(clock, font, piece);
        Rect area = {x, top, width, LINE_HEIGHT};
        TextStyle style = {.font = font, .color = theme->colors.text};
        if (piece.separator != NULL) {
            style.color = theme->colors.text_secondary;
            label_draw(canvas, style, (Label){.area = area, .text = piece.separator});
        } else {
            char text[FIELD_CAPACITY];
            field_text(clock, piece.field, text, sizeof text);
            if (piece.field == clock->field) {
                canvas_fill_rect(canvas, area, theme->colors.selection_background);
                style.color = theme->colors.selection_text;
            }
            label_draw(canvas, style,
                       (Label){.area = label_centered_area(font, area, text), .text = text});
        }
        x += width;
    }
}

static void draw(void *context, Canvas *canvas)
{
    const ClockScreen *clock = context;
    header_draw(canvas, clock->theme, clock->screen.title);
    static const Piece TIME[] = {
        {CLOCK_FIELD_HOUR, NULL}, {CLOCK_FIELD_COUNT, ":"}, {CLOCK_FIELD_MINUTE, NULL}};
    static const Piece DATE[] = {{CLOCK_FIELD_DAY, NULL},
                                 {CLOCK_FIELD_COUNT, "/"},
                                 {CLOCK_FIELD_MONTH, NULL},
                                 {CLOCK_FIELD_COUNT, "/"},
                                 {CLOCK_FIELD_YEAR, NULL}};
    draw_line(clock, canvas, TIME_TOP, TIME, sizeof TIME / sizeof TIME[0]);
    draw_line(clock, canvas, DATE_TOP, DATE, sizeof DATE / sizeof DATE[0]);
}

static const SoftKeys *soft_keys(void *context)
{
    (void)context;
    return &CLOCK_KEYS;
}

ScreenAction clock_screen_open(void *context)
{
    ClockScreen *clock = context;
    return screen_action_push(&clock->screen);
}

const char *clock_screen_summary(const void *context)
{
    (void)context;
    static char summary[WALL_TIME_TEXT_CAPACITY];
    static bool known;
    static bool read_once;
    static uint32_t read_ms;
    uint32_t now_ms = hal_clock_milliseconds();
    if (!read_once || now_ms - read_ms >= SUMMARY_PERIOD_MS) {
        WallTime now;
        read_once = true;
        read_ms = now_ms;
        known = hal_wall_clock_read(&now);
        if (known) {
            wall_time_clock_text(now, summary, sizeof summary);
        }
    }
    return known ? summary : i18n_text(STR_CLOCK_NOT_SET);
}

Screen *clock_screen_init(ClockScreen *clock, const Theme *theme, Toast *toast)
{
    *clock = (ClockScreen){.theme = theme, .toast = toast};
    clock->screen = (Screen){
        .title = i18n_text(STR_SETTINGS_CLOCK),
        .context = clock,
        .enter = enter,
        .handle_key = handle_key,
        .update = update,
        .draw = draw,
        .soft_keys = soft_keys,
    };
    return &clock->screen;
}
