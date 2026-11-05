#pragma once

#include <stdint.h>

enum {
    SPECTRUM_WINDOW = 512,
    SPECTRUM_BANDS = 24,
    SPECTRUM_TOP = 64
};

void spectrum_analyse(const int16_t samples[SPECTRUM_WINDOW], uint32_t sample_rate,
                      uint8_t levels[SPECTRUM_BANDS]);
