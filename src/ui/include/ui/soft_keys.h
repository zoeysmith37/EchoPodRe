#pragma once

#include "core/key_tracker.h"
#include "core/strings.h"
#include "gfx/canvas.h"
#include "ui/theme.h"

enum {
    SOFT_KEY_COUNT = 5,
    SOFT_KEY_VOLUME_DOWN = 0,
    SOFT_KEY_VOLUME_UP = 1,
    SOFT_KEY_PLAY = 2,
    SOFT_KEY_MENU = 3,
    SOFT_KEY_BACK = 4
};

typedef struct SoftKey {
    StringId label;
    StringId hint;
} SoftKey;

typedef struct SoftKeys {
    SoftKey keys[SOFT_KEY_COUNT];
} SoftKeys;

extern const SoftKeys SOFT_KEYS_LIST;
extern const SoftKeys SOFT_KEYS_CHOICE;
extern const SoftKeys SOFT_KEYS_MESSAGE;

void soft_keys_draw(Canvas *canvas, const Theme *theme, const SoftKeys *keys, unsigned pressed);
int soft_key_index(Key key);
