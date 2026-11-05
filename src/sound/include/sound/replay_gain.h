#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
    REPLAY_GAIN_UNITY = 65536,
    REPLAY_GAIN_MAX_BOOST_HUNDREDTHS = 600
};

bool replay_gain_parse(const char *text, int32_t *hundredths);
uint32_t replay_gain_peak_q16(const char *text);
uint32_t replay_gain_multiplier(int32_t hundredths, uint32_t peak_q16);
