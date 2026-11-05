#include "dsp/spectrum.h"

#include <stdbool.h>

enum {
    STEPS = 256,
    QUARTER = STEPS / 4,
    HALF = STEPS / 2,
    FRACTION_BITS = 8,
    FRACTION_ONE = 1 << FRACTION_BITS,
    COEFFICIENT_BITS = 14,
    WINDOW_PEAK = SPECTRUM_WINDOW / 2,
    INPUT_SHIFT = 2,
    QUIET_QUARTER_BITS = 4 * 22 - 4 * 2 * INPUT_SHIFT,
    LEVEL_NUMERATOR = 3,
    LEVEL_DENOMINATOR = 4
};

static const int16_t COSINE[QUARTER + 1] = {
    16384, 16379, 16364, 16340, 16305, 16261, 16207, 16143, 16069, 15986, 15893, 15791, 15679,
    15557, 15426, 15286, 15137, 14978, 14811, 14635, 14449, 14256, 14053, 13842, 13623, 13395,
    13160, 12916, 12665, 12406, 12140, 11866, 11585, 11297, 11003, 10702, 10394, 10080, 9760,
    9434,  9102,  8765,  8423,  8076,  7723,  7366,  7005,  6639,  6270,  5897,  5520,  5139,
    4756,  4370,  3981,  3590,  3196,  2801,  2404,  2006,  1606,  1205,  804,   402,   0};

static const uint16_t BAND_HZ[SPECTRUM_BANDS] = {100,  125,  155,  194,  242,  301,   376,   469,
                                                 584,  729,  908,  1133, 1412, 1761,  2196,  2738,
                                                 3414, 4257, 5308, 6619, 8253, 10291, 12832, 16000};

static int32_t cosine_step(uint32_t step)
{
    step %= STEPS;
    if (step > HALF) {
        step = STEPS - step;
    }
    return step <= QUARTER ? COSINE[step] : -COSINE[HALF - step];
}

static int32_t twice_cosine(uint32_t hz, uint32_t sample_rate)
{
    uint32_t phase = (uint32_t)(((uint64_t)hz * STEPS << FRACTION_BITS) / sample_rate);
    uint32_t step = phase >> FRACTION_BITS;
    int32_t fraction = (int32_t)(phase & (FRACTION_ONE - 1));
    int32_t low = cosine_step(step);
    int32_t high = cosine_step(step + 1);
    return 2 * (low + (high - low) * fraction / FRACTION_ONE);
}

static int32_t windowed(const int16_t *samples, int index)
{
    int32_t rise = index < WINDOW_PEAK ? index : SPECTRUM_WINDOW - 1 - index;
    return samples[index] * rise / WINDOW_PEAK;
}

static int quarter_log2(uint64_t power)
{
    if (power == 0) {
        return 0;
    }
    int bits = 63 - __builtin_clzll(power);
    int fraction = bits >= 2 ? (int)(power >> (bits - 2)) & 3 : 0;
    return bits * 4 + fraction;
}

static int32_t scaled(int32_t coefficient, int32_t value)
{
    return (int32_t)(((int64_t)coefficient * value) >> COEFFICIENT_BITS);
}

static uint8_t band_level(const int16_t *samples, int32_t coefficient)
{
    int32_t previous = 0;
    int32_t earlier = 0;
    for (int index = 0; index < SPECTRUM_WINDOW; index++) {
        int32_t current =
            (windowed(samples, index) >> INPUT_SHIFT) + scaled(coefficient, previous) - earlier;
        earlier = previous;
        previous = current;
    }
    int64_t power = (int64_t)previous * previous + (int64_t)earlier * earlier -
                    (int64_t)scaled(coefficient, previous) * earlier;
    int level = (quarter_log2(power > 0 ? (uint64_t)power : 0) - QUIET_QUARTER_BITS) *
                LEVEL_NUMERATOR / LEVEL_DENOMINATOR;
    return (uint8_t)(level < 0 ? 0 : level >= SPECTRUM_TOP ? SPECTRUM_TOP - 1 : level);
}

void spectrum_analyse(const int16_t samples[SPECTRUM_WINDOW], uint32_t sample_rate,
                      uint8_t levels[SPECTRUM_BANDS])
{
    for (int band = 0; band < SPECTRUM_BANDS; band++) {
        bool audible = sample_rate > 2u * BAND_HZ[band];
        levels[band] = audible ? band_level(samples, twice_cosine(BAND_HZ[band], sample_rate)) : 0;
    }
}
