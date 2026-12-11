#include "sound/replay_gain.h"

enum {
    LOWEST_HUNDREDTHS = -6000,
    HUNDREDTHS_PER_DB = 100,
    STEP_UP_Q16 = 73533,
    STEP_DOWN_Q16 = 58409,
    LINEAR_PER_HUNDREDTH_X100 = 7545,
    SQUARE_PER_HUNDREDTH = 4343,
    SQUARE_SCALE = 100000,
    Q16_SHIFT = 16,
    PEAK_DIGITS = 6,
    PEAK_ONE = 1000000,
    PEAK_WHOLE_LIMIT = 100
};

static const char *skip_spaces(const char *text)
{
    while (*text == ' ' || *text == '\t') {
        text++;
    }
    return text;
}

static bool is_digit(char character)
{
    return character >= '0' && character <= '9';
}

bool replay_gain_parse(const char *text, int32_t *hundredths)
{
    text = skip_spaces(text);
    bool negative = *text == '-';
    if (*text == '-' || *text == '+') {
        text++;
    }
    if (!is_digit(*text)) {
        return false;
    }
    int32_t value = 0;
    while (is_digit(*text)) {
        value = value < LOWEST_HUNDREDTHS * -1 ? value * 10 + (*text - '0') : value;
        text++;
    }
    value *= HUNDREDTHS_PER_DB;
    if (*text == '.') {
        text++;
        int32_t scale = HUNDREDTHS_PER_DB / 10;
        while (is_digit(*text)) {
            value += scale * (*text - '0');
            scale /= 10;
            text++;
        }
    }
    value = negative ? -value : value;
    *hundredths = value < LOWEST_HUNDREDTHS ? LOWEST_HUNDREDTHS : value;
    return true;
}

uint32_t replay_gain_peak_q16(const char *text)
{
    text = skip_spaces(text);
    if (!is_digit(*text)) {
        return 0;
    }
    uint32_t whole = 0;
    while (is_digit(*text)) {
        whole = whole < PEAK_WHOLE_LIMIT ? whole * 10 + (uint32_t)(*text - '0') : whole;
        text++;
    }
    uint32_t micro = 0;
    uint32_t scale = PEAK_ONE / 10;
    if (*text == '.') {
        text++;
        for (int digit = 0; digit < PEAK_DIGITS && is_digit(*text); digit++) {
            micro += scale * (uint32_t)(*text - '0');
            scale /= 10;
            text++;
        }
    }
    uint64_t total = (uint64_t)whole * PEAK_ONE + micro;
    return (uint32_t)((total * REPLAY_GAIN_UNITY + PEAK_ONE / 2) / PEAK_ONE);
}

static uint64_t scaled(uint64_t value, uint64_t factor)
{
    return (value * factor + (1u << (Q16_SHIFT - 1))) >> Q16_SHIFT;
}

uint32_t replay_gain_multiplier(int32_t hundredths, uint32_t peak_q16)
{
    if (hundredths > REPLAY_GAIN_MAX_BOOST_HUNDREDTHS) {
        hundredths = REPLAY_GAIN_MAX_BOOST_HUNDREDTHS;
    }
    if (hundredths < LOWEST_HUNDREDTHS) {
        hundredths = LOWEST_HUNDREDTHS;
    }
    uint64_t multiplier = REPLAY_GAIN_UNITY;
    int32_t whole = hundredths / HUNDREDTHS_PER_DB;
    int32_t rest = hundredths % HUNDREDTHS_PER_DB;
    for (int32_t step = 0; step < (whole < 0 ? -whole : whole); step++) {
        multiplier = scaled(multiplier, whole < 0 ? STEP_DOWN_Q16 : STEP_UP_Q16);
    }
    int64_t fraction = REPLAY_GAIN_UNITY + (int64_t)rest * LINEAR_PER_HUNDREDTH_X100 / 100 +
                       (int64_t)rest * rest * SQUARE_PER_HUNDREDTH / SQUARE_SCALE;
    multiplier = scaled(multiplier, (uint64_t)fraction);
    uint64_t ceiling = (uint64_t)REPLAY_GAIN_UNITY * REPLAY_GAIN_UNITY;
    if (peak_q16 > 0 && multiplier * peak_q16 > ceiling) {
        multiplier = ceiling / peak_q16;
    }
    return (uint32_t)multiplier;
}
