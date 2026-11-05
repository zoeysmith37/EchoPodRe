#include "default_theme.h"

#include "fonts/fonts.h"
#include "hal/display.h"
#include "settings/settings.h"

const Theme DEFAULT_THEME = {
    .colors =
        {
            .background = COLOR_RGB(0, 0, 0),
            .text = COLOR_RGB(246, 242, 246),
            .text_secondary = COLOR_RGB(131, 129, 131),
            .text_tertiary = COLOR_RGB(82, 81, 82),
            .selection_background = COLOR_RGB(32, 153, 255),
            .selection_top = COLOR_RGB(32, 153, 255),
            .selection_shine = COLOR_RGB(32, 153, 255),
            .selection_text = COLOR_RGB(255, 255, 255),
            .header_background = COLOR_RGB(0, 0, 0),
            .header_top = COLOR_RGB(0, 0, 0),
            .header_text = COLOR_RGB(246, 242, 246),
            .divider = COLOR_RGB(131, 129, 131),
            .scrollbar_thumb = COLOR_RGB(131, 129, 131),
            .danger = COLOR_RGB(235, 77, 61),
            .success = COLOR_RGB(52, 199, 89),
            .chevron = COLOR_RGB(246, 242, 246),
            .value = COLOR_RGB(32, 153, 255),
            .soft_key_text = COLOR_RGB(246, 242, 246),
            .soft_key_hint = COLOR_RGB(131, 129, 131),
        },
    .fonts =
        {
            .title = &FONT_INTER_SEMIBOLD_16,
            .body = &FONT_INTER_REGULAR_14,
            .small = &FONT_INTER_REGULAR_12,
        },
    .metrics =
        {
            .screen_width = HAL_DISPLAY_WIDTH,
            .screen_height = HAL_DISPLAY_HEIGHT,
            .header_height = 20,
            .header_inset = 96,
            .row_height = 20,
            .padding = 8,
            .scrollbar_width = 3,
            .scrollbar_inset = 2,
            .detail_gap = 8,
            .status_icon_size = 10,
            .footer_height = 25,
        },
    .marquee = {.pause_ms = 1200, .speed_px_per_s = 40, .gap_px = 32},
};

enum {
    PORTRAIT_STATUS_HEIGHT = 16,
    PORTRAIT_TITLE_HEIGHT = 24
};

Theme default_theme_for(bool portrait)
{
    Theme theme = DEFAULT_THEME;
    if (portrait) {
        theme.metrics.screen_width = HAL_DISPLAY_SHORT_SIDE;
        theme.metrics.screen_height = HAL_DISPLAY_LONG_SIDE;
        theme.metrics.status_height = PORTRAIT_STATUS_HEIGHT;
        theme.metrics.header_height = PORTRAIT_STATUS_HEIGHT + PORTRAIT_TITLE_HEIGHT;
        theme.metrics.header_inset = theme.metrics.padding;
        theme.metrics.footer_height = 0;
    }
    return theme;
}

static const Color ACCENTS[ACCENT_COUNT] = {
    COLOR_RGB(32, 153, 255), COLOR_RGB(255, 69, 58),  COLOR_RGB(255, 149, 0),
    COLOR_RGB(48, 209, 88),  COLOR_RGB(175, 82, 222), COLOR_RGB(255, 55, 135),
};

void default_theme_apply_accent(Theme *theme, int accent)
{
    Color color = ACCENTS[accent >= 0 && accent < ACCENT_COUNT ? accent : 0];
    theme->colors.selection_background = color;
    theme->colors.selection_top = color;
    theme->colors.selection_shine = color;
    theme->colors.value = color;
}
