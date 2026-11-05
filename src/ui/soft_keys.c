#include "ui/soft_keys.h"

#include "core/i18n.h"
#include "gfx/text.h"
#include "ui/label.h"

enum {
    RULE = 1,
    LABEL_BASELINE = 11,
    HINT_BASELINE = 22,
    SEPARATOR_INSET = 5
};

const SoftKeys SOFT_KEYS_LIST = {{
    [SOFT_KEY_VOLUME_DOWN] = {STR_KEY_UP, STRING_COUNT},
    [SOFT_KEY_VOLUME_UP] = {STR_KEY_DOWN, STRING_COUNT},
    [SOFT_KEY_PLAY] = {STR_KEY_OPEN, STRING_COUNT},
    [SOFT_KEY_MENU] = {STR_KEY_PLAYING, STRING_COUNT},
    [SOFT_KEY_BACK] = {STR_KEY_BACK, STR_KEY_HOLD_HOME},
}};

const SoftKeys SOFT_KEYS_CHOICE = {{
    [SOFT_KEY_VOLUME_DOWN] = {STR_KEY_UP, STRING_COUNT},
    [SOFT_KEY_VOLUME_UP] = {STR_KEY_DOWN, STRING_COUNT},
    [SOFT_KEY_PLAY] = {STR_KEY_SELECT, STRING_COUNT},
    [SOFT_KEY_MENU] = {STR_KEY_PLAYING, STRING_COUNT},
    [SOFT_KEY_BACK] = {STR_KEY_BACK, STR_KEY_HOLD_HOME},
}};

const SoftKeys SOFT_KEYS_MESSAGE = {{
    [SOFT_KEY_VOLUME_DOWN] = {STRING_COUNT, STRING_COUNT},
    [SOFT_KEY_VOLUME_UP] = {STRING_COUNT, STRING_COUNT},
    [SOFT_KEY_PLAY] = {STRING_COUNT, STRING_COUNT},
    [SOFT_KEY_MENU] = {STR_KEY_PLAYING, STRING_COUNT},
    [SOFT_KEY_BACK] = {STR_KEY_BACK, STR_KEY_HOLD_HOME},
}};

static void draw_centered(Canvas *canvas, TextStyle style, Rect cell, int baseline, StringId id)
{
    const char *text = i18n_text(id);
    int width = text_width(style.font, text);
    int left = cell.x + (width < cell.width ? (cell.width - width) / 2 : 0);
    text_draw(canvas, style, (Point){left, cell.y + baseline}, text);
}

static void draw_key(Canvas *canvas, const Theme *theme, Rect cell, SoftKey key)
{
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.soft_key_text};
    Canvas clipped = canvas_clipped(canvas, cell);
    if (key.label == STRING_COUNT || rect_is_empty(clipped.clip)) {
        return;
    }
    if (key.hint == STRING_COUNT) {
        const char *text = i18n_text(key.label);
        label_draw(&clipped, style,
                   (Label){.area = label_centered_area(style.font, cell, text), .text = text});
        return;
    }
    draw_centered(&clipped, style, cell, LABEL_BASELINE, key.label);
    style.color = theme->colors.soft_key_hint;
    draw_centered(&clipped, style, cell, HINT_BASELINE, key.hint);
}

void soft_keys_draw(Canvas *canvas, const Theme *theme, const SoftKeys *keys)
{
    Rect area = theme_footer_area(theme);
    if (area.height <= 0) {
        return;
    }
    canvas_fill_rect(canvas, area, theme->colors.background);
    canvas_fill_rect(canvas, (Rect){area.x, area.y, area.width, RULE}, theme->colors.divider);
    Rect body = {area.x, area.y + RULE, area.width, area.height - RULE};
    for (int index = 0; index < SOFT_KEY_COUNT; index++) {
        int left = body.x + body.width * index / SOFT_KEY_COUNT;
        int right = body.x + body.width * (index + 1) / SOFT_KEY_COUNT;
        if (index > 0) {
            canvas_fill_rect(
                canvas,
                (Rect){left, body.y + SEPARATOR_INSET, RULE, body.height - 2 * SEPARATOR_INSET},
                theme->colors.divider);
        }
        draw_key(canvas, theme, (Rect){left, body.y, right - left, body.height}, keys->keys[index]);
    }
}
