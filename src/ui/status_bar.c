#include "ui/status_bar.h"

#include "core/i18n.h"
#include "core/string_builder.h"
#include "core/wall_time.h"
#include "gfx/text.h"
#include "ui/icons.h"
#include "ui/label.h"

enum {
    BORDER = 1,
    FILL_INSET = 2,
    NUB_DIVISOR = 5,
    BOLT_WIDTH_TENTHS = 6,
    BLUETOOTH_WIDTH_TENTHS = 7,
    TENTHS = 10,
    FULL_PERCENT = 100
};

static const char WIDEST_PERCENT[] = "100%";

static int icon_top(const Theme *theme)
{
    int band = theme->metrics.status_height > 0 ? theme->metrics.status_height
                                                : theme->metrics.header_height;
    return (band - theme->metrics.status_icon_size) / 2;
}

static int nub_width(int size)
{
    return size / NUB_DIVISOR > 0 ? size / NUB_DIVISOR : 1;
}

static int percent_gap(const Theme *theme)
{
    return theme->metrics.padding / 2 > 0 ? theme->metrics.padding / 2 : 1;
}

static int bluetooth_width(const Theme *theme)
{
    int width = theme->metrics.status_icon_size * BLUETOOTH_WIDTH_TENTHS / TENTHS;
    return width > 0 ? width : 1;
}

static int cluster_left(const Theme *theme)
{
    Rect bolt = status_bar_bolt_area(theme);
    return bolt.x - percent_gap(theme) - text_width(theme->fonts.small, WIDEST_PERCENT) -
           theme->metrics.padding;
}

Rect status_bar_bluetooth_area(const Theme *theme)
{
    int size = theme->metrics.status_icon_size;
    int width = bluetooth_width(theme);
    return (Rect){cluster_left(theme) - width, icon_top(theme), width, size};
}

Rect status_bar_playback_area(const Theme *theme)
{
    int size = theme->metrics.status_icon_size;
    Rect bluetooth = status_bar_bluetooth_area(theme);
    return (Rect){bluetooth.x - percent_gap(theme) - size, icon_top(theme), size, size};
}

Rect status_bar_battery_area(const Theme *theme)
{
    int size = theme->metrics.status_icon_size;
    int width = 2 * size + nub_width(size);
    return (Rect){theme->metrics.screen_width - theme->metrics.padding - width, icon_top(theme),
                  width, size};
}

int status_bar_battery_fill_width(uint8_t percent, int inner_width)
{
    int clamped = percent < FULL_PERCENT ? percent : FULL_PERCENT;
    int width = clamped * inner_width / FULL_PERCENT;
    return clamped > 0 && width == 0 ? 1 : width;
}

void status_bar_percent_text(uint8_t percent, char *text, size_t capacity)
{
    StringBuilder builder = string_builder_make(text, capacity);
    string_builder_append_unsigned(&builder, percent < FULL_PERCENT ? percent : FULL_PERCENT);
    string_builder_append_char(&builder, '%');
}

Rect status_bar_bolt_area(const Theme *theme)
{
    Rect battery = status_bar_battery_area(theme);
    int width = theme->metrics.status_icon_size * BOLT_WIDTH_TENTHS / TENTHS;
    int bolt_width = width > 0 ? width : 1;
    return (Rect){battery.x - percent_gap(theme) - bolt_width, battery.y, bolt_width,
                  battery.height};
}

Rect status_bar_percent_area(const Theme *theme, const char *text, bool charging)
{
    Rect beside = charging ? status_bar_bolt_area(theme) : status_bar_battery_area(theme);
    int width = text_width(theme->fonts.small, text);
    return (Rect){beside.x - percent_gap(theme) - width, beside.y, width, beside.height};
}

void status_bar_volume_text(int half_db, char *text, size_t capacity)
{
    StringBuilder builder = string_builder_make(text, capacity);
    if (half_db < 0) {
        string_builder_append(&builder, i18n_text(STR_VOLUME_MUTED));
        return;
    }
    int rounded = (half_db + 1) / 2;
    if (rounded > 0) {
        string_builder_append_char(&builder, '-');
    }
    string_builder_append_unsigned(&builder, (unsigned)rounded);
    string_builder_append(&builder, " dB");
}

Rect status_bar_volume_area(const Theme *theme, const char *text)
{
    Rect playback = status_bar_playback_area(theme);
    int width = text_width(theme->fonts.small, text);
    return (Rect){playback.x - theme->metrics.padding - width, playback.y, width, playback.height};
}

Rect status_bar_clock_area(const Theme *theme, const char *text)
{
    Rect volume = status_bar_volume_area(theme, "-99 dB");
    int width = text_width(theme->fonts.small, text);
    return (Rect){volume.x - theme->metrics.padding - width, volume.y, width, volume.height};
}

static void draw_clock(Canvas *canvas, const Theme *theme, StatusBarState state)
{
    char text[WALL_TIME_TEXT_CAPACITY];
    WallTime time = {.year = WALL_TIME_FIRST_YEAR,
                     .month = 1,
                     .day = 1,
                     .hour = state.clock_hour,
                     .minute = state.clock_minute};
    wall_time_clock_text(time, text, sizeof text);
    Rect area = status_bar_clock_area(theme, text);
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.header_text};
    label_draw(canvas, style,
               (Label){.area = label_centered_area(style.font, area, text), .text = text});
}

static void draw_volume(Canvas *canvas, const Theme *theme, int half_db)
{
    char text[STATUS_BAR_VOLUME_CAPACITY];
    status_bar_volume_text(half_db, text, sizeof text);
    Rect area = status_bar_volume_area(theme, text);
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.header_text};
    label_draw(canvas, style,
               (Label){.area = label_centered_area(style.font, area, text), .text = text});
}

static void draw_percent(Canvas *canvas, const Theme *theme, uint8_t percent, bool charging)
{
    char text[STATUS_BAR_PERCENT_CAPACITY];
    status_bar_percent_text(percent, text, sizeof text);
    Rect area = status_bar_percent_area(theme, text, charging);
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.header_text};
    label_draw(canvas, style,
               (Label){.area = label_centered_area(style.font, area, text), .text = text});
}

static Color fill_color(const Theme *theme, StatusBarState state)
{
    if (state.charging) {
        return theme->colors.success;
    }
    return state.battery_percent <= STATUS_BAR_LOW_BATTERY_PERCENT ? theme->colors.danger
                                                                   : theme->colors.header_text;
}

static void draw_outline(Canvas *canvas, Rect body, Color color)
{
    canvas_fill_rect(canvas, (Rect){body.x, body.y, body.width, BORDER}, color);
    canvas_fill_rect(canvas, (Rect){body.x, body.y + body.height - BORDER, body.width, BORDER},
                     color);
    canvas_fill_rect(canvas, (Rect){body.x, body.y, BORDER, body.height}, color);
    canvas_fill_rect(canvas, (Rect){body.x + body.width - BORDER, body.y, BORDER, body.height},
                     color);
}

static void draw_battery(Canvas *canvas, const Theme *theme, StatusBarState state)
{
    Rect area = status_bar_battery_area(theme);
    int size = theme->metrics.status_icon_size;
    Rect body = {area.x, area.y, 2 * size, size};
    int nub = nub_width(size);
    Rect tip = {body.x + body.width, area.y + size / 3, nub, size - 2 * (size / 3)};
    Rect inner = {body.x + FILL_INSET, body.y + FILL_INSET, body.width - 2 * FILL_INSET,
                  body.height - 2 * FILL_INSET};
    Color color = theme->colors.header_text;
    draw_outline(canvas, body, color);
    canvas_fill_rect(canvas, tip, color);
    inner.width = status_bar_battery_fill_width(state.battery_percent, inner.width);
    canvas_fill_rect(canvas, inner, fill_color(theme, state));
}

void status_bar_draw(Canvas *canvas, const Theme *theme, StatusBarState state)
{
    Rect icon = status_bar_playback_area(theme);
    Color color = theme->colors.header_text;
    if (state.playback == STATUS_PLAYBACK_PLAYING) {
        icon_draw_play(canvas, icon, color);
    } else if (state.playback == STATUS_PLAYBACK_PAUSED) {
        icon_draw_pause(canvas, icon, color);
    }
    if (state.bluetooth != STATUS_BLUETOOTH_OFF) {
        Color tint =
            state.bluetooth == STATUS_BLUETOOTH_CONNECTED ? color : theme->colors.text_tertiary;
        icon_draw_bluetooth(canvas, status_bar_bluetooth_area(theme), tint);
    }
    if (state.clock_known) {
        draw_clock(canvas, theme, state);
    }
    if (state.volume_known) {
        draw_volume(canvas, theme, state.volume_half_db);
    }
    if (state.battery_known) {
        draw_battery(canvas, theme, state);
        if (state.charging) {
            icon_draw_bolt(canvas, status_bar_bolt_area(theme), theme->colors.success);
        }
        draw_percent(canvas, theme, state.battery_percent, state.charging);
    }
}
