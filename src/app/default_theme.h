#pragma once

#include <stdbool.h>

#include "ui/theme.h"

extern const Theme DEFAULT_THEME;

Theme default_theme_for(bool portrait);
void default_theme_apply_accent(Theme *theme, int accent);
