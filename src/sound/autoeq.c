#include "sound/autoeq.h"

#include "dsp/equalizer.h"

enum {
    WANT_NONE,
    WANT_HZ,
    WANT_GAIN,
    MIN_POINTS = 2,
    WHOLE_LIMIT = 1000000,
    TENTHS_PER_UNIT = 10,
    HALF_UNIT = 5
};

static bool word_is(const AutoEq *fit, const char *expected)
{
    for (int index = 0; index < fit->word_length; index++) {
        if (expected[index] != fit->word[index]) {
            return false;
        }
    }
    return expected[fit->word_length] == '\0';
}

static void add_point(AutoEq *fit, int32_t hz, int32_t tenths)
{
    if (hz <= 0) {
        return;
    }
    fit->points++;
    for (int band = 0; band < EQUALIZER_CUSTOM_BANDS; band++) {
        int32_t center = EQUALIZER_CUSTOM_FREQUENCIES[band];
        AutoEqPoint point = {hz, tenths};
        if (hz <= center && (fit->below[band].hz < 0 || hz > fit->below[band].hz)) {
            fit->below[band] = point;
        }
        if (hz >= center && (fit->above[band].hz < 0 || hz < fit->above[band].hz)) {
            fit->above[band] = point;
        }
    }
}

static void end_number(AutoEq *fit)
{
    if (!fit->in_number) {
        return;
    }
    int32_t tenths = fit->whole * TENTHS_PER_UNIT + fit->tenth;
    int32_t whole = fit->whole;
    if (fit->negative) {
        tenths = -tenths;
        whole = -whole;
    }
    if (fit->graphic) {
        if (!fit->graphic_has_hz) {
            fit->pending_hz = whole;
        } else {
            add_point(fit, fit->pending_hz, tenths);
        }
        fit->graphic_has_hz = !fit->graphic_has_hz;
    } else if (fit->wanted == WANT_HZ) {
        fit->filter_hz = whole;
        fit->has_filter_hz = true;
    } else if (fit->wanted == WANT_GAIN) {
        fit->filter_tenths = tenths;
        fit->has_filter_gain = true;
    }
    fit->wanted = WANT_NONE;
    fit->in_number = false;
    fit->negative = false;
}

static void end_word(AutoEq *fit)
{
    if (fit->word_length == 0) {
        return;
    }
    if (word_is(fit, "GraphicEQ")) {
        fit->graphic = true;
        fit->graphic_has_hz = false;
    } else if (word_is(fit, "Fc")) {
        fit->wanted = WANT_HZ;
    } else if (word_is(fit, "Gain")) {
        fit->wanted = WANT_GAIN;
    }
    fit->word_length = 0;
}

static void end_line(AutoEq *fit)
{
    if (fit->has_filter_hz && fit->has_filter_gain) {
        add_point(fit, fit->filter_hz, fit->filter_tenths);
    }
    fit->has_filter_hz = false;
    fit->has_filter_gain = false;
    fit->graphic = false;
    fit->wanted = WANT_NONE;
}

static bool is_letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static void take_digit(AutoEq *fit, int digit)
{
    end_word(fit);
    if (!fit->in_number) {
        fit->in_number = true;
        fit->after_point = false;
        fit->fraction_taken = false;
        fit->whole = 0;
        fit->tenth = 0;
    }
    if (fit->after_point) {
        if (!fit->fraction_taken) {
            fit->tenth = digit;
            fit->fraction_taken = true;
        }
    } else if (fit->whole < WHOLE_LIMIT) {
        fit->whole = fit->whole * TENTHS_PER_UNIT + digit;
    }
}

static void take_other(AutoEq *fit, char c)
{
    if (c == '.' && fit->in_number && !fit->after_point) {
        fit->after_point = true;
        return;
    }
    end_number(fit);
    if (is_letter(c)) {
        if (fit->word_length < AUTOEQ_WORD_CAPACITY - 1) {
            fit->word[fit->word_length++] = c;
        }
        fit->negative = false;
        return;
    }
    end_word(fit);
    fit->negative = c == '-';
    if (c == '\n') {
        end_line(fit);
    }
}

void autoeq_begin(AutoEq *fit)
{
    *fit = (AutoEq){.wanted = WANT_NONE};
    for (int band = 0; band < EQUALIZER_CUSTOM_BANDS; band++) {
        fit->below[band].hz = -1;
        fit->above[band].hz = -1;
    }
}

void autoeq_feed(AutoEq *fit, const char *text, size_t length)
{
    for (size_t index = 0; index < length; index++) {
        char c = text[index];
        if (c >= '0' && c <= '9') {
            take_digit(fit, c - '0');
        } else {
            take_other(fit, c);
        }
    }
}

static int32_t tenths_at(const AutoEq *fit, int band)
{
    AutoEqPoint below = fit->below[band];
    AutoEqPoint above = fit->above[band];
    if (below.hz < 0) {
        return above.tenths;
    }
    if (above.hz < 0 || above.hz == below.hz) {
        return below.tenths;
    }
    int64_t along = EQUALIZER_CUSTOM_FREQUENCIES[band] - below.hz;
    int64_t span = above.hz - below.hz;
    return below.tenths + (int32_t)((above.tenths - below.tenths) * along / span);
}

static int8_t whole_decibels(int32_t tenths)
{
    int32_t rounded = (tenths + (tenths >= 0 ? HALF_UNIT : -HALF_UNIT)) / TENTHS_PER_UNIT;
    rounded = rounded < EQUALIZER_GAIN_MIN_DB   ? EQUALIZER_GAIN_MIN_DB
              : rounded > EQUALIZER_GAIN_MAX_DB ? EQUALIZER_GAIN_MAX_DB
                                                : rounded;
    return (int8_t)rounded;
}

bool autoeq_finish(AutoEq *fit, int8_t gains[EQUALIZER_CUSTOM_BANDS])
{
    end_number(fit);
    end_word(fit);
    end_line(fit);
    if (fit->points < MIN_POINTS) {
        return false;
    }
    for (int band = 0; band < EQUALIZER_CUSTOM_BANDS; band++) {
        gains[band] = whole_decibels(tenths_at(fit, band));
    }
    return true;
}
