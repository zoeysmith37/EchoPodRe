#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "sound/equalizer_presets.h"

enum {
    AUTOEQ_WORD_CAPACITY = 10
};

typedef struct AutoEqPoint {
    int32_t hz;
    int32_t tenths;
} AutoEqPoint;

typedef struct AutoEq {
    AutoEqPoint below[EQUALIZER_CUSTOM_BANDS];
    AutoEqPoint above[EQUALIZER_CUSTOM_BANDS];
    char word[AUTOEQ_WORD_CAPACITY];
    uint8_t word_length;
    bool graphic;
    bool graphic_has_hz;
    bool in_number;
    bool negative;
    bool after_point;
    bool fraction_taken;
    int32_t whole;
    int32_t tenth;
    int32_t pending_hz;
    int32_t filter_hz;
    int32_t filter_tenths;
    bool has_filter_hz;
    bool has_filter_gain;
    uint8_t wanted;
    uint32_t points;
} AutoEq;

void autoeq_begin(AutoEq *fit);
void autoeq_feed(AutoEq *fit, const char *text, size_t length);
bool autoeq_finish(AutoEq *fit, int8_t gains[EQUALIZER_CUSTOM_BANDS]);
