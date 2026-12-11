#include "ui/header.h"

#include "ui/label.h"

enum {
    DIVIDER_HEIGHT = 1
};

void header_draw(Canvas *canvas, const Theme *theme, const char *title)
{
    Rect area = theme_header_area(theme);
    Rect divider = {area.x, area.y + area.height - DIVIDER_HEIGHT, area.width, DIVIDER_HEIGHT};
    int left = theme->metrics.padding;
    int right = theme->metrics.header_inset > left ? theme->metrics.header_inset : left;
    Rect title_row = theme_title_area(theme);
    Rect title_area = {title_row.x + left, title_row.y, title_row.width - left - right,
                       title_row.height - DIVIDER_HEIGHT};
    TextStyle style = {.font = theme->fonts.body, .color = theme->colors.header_text};
    Rect body = {area.x, area.y, area.width, area.height - DIVIDER_HEIGHT};
    canvas_fill_gradient(canvas, body, theme->colors.header_top, theme->colors.header_background);
    canvas_fill_rect(canvas, divider, theme->colors.divider);
    label_draw(canvas, style, (Label){.area = title_area, .text = title});
}
