#pragma once

#include "gfx/canvas.h"

enum {
    MENU_ICON_NONE,
    MENU_ICON_MUSIC,
    MENU_ICON_BOOK,
    MENU_ICON_PODCAST,
    MENU_ICON_SETTINGS,
    MENU_ICON_DIAGNOSTICS,
    MENU_ICON_NOW_PLAYING,
    MENU_ICON_COUNT,
    MENU_ICON_SIZE = 12
};

void icon_draw_play(Canvas *canvas, Rect area, Color color);
void icon_draw_pause(Canvas *canvas, Rect area, Color color);
void icon_draw_stop(Canvas *canvas, Rect area, Color color);
void icon_draw_next(Canvas *canvas, Rect area, Color color);
void icon_draw_previous(Canvas *canvas, Rect area, Color color);
void icon_draw_bolt(Canvas *canvas, Rect area, Color color);
void icon_draw_bluetooth(Canvas *canvas, Rect area, Color color);
void icon_draw_menu(Canvas *canvas, int icon, int left, int top, Color color);
