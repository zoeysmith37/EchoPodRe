#include <math.h>

#include "check.h"
#include "dsp/spectrum.h"

enum {
    RATE = 44100
};

static const double TURN = 6.283185307179586;

static int16_t samples[SPECTRUM_WINDOW];
static uint8_t levels[SPECTRUM_BANDS];

static void tone(double hz, double amplitude)
{
    for (int index = 0; index < SPECTRUM_WINDOW; index++) {
        samples[index] = (int16_t)(amplitude * sin(TURN * hz * index / RATE));
    }
}

static int loudest_band(void)
{
    int loudest = 0;
    for (int band = 1; band < SPECTRUM_BANDS; band++) {
        if (levels[band] > levels[loudest]) {
            loudest = band;
        }
    }
    return loudest;
}

static void silence_leaves_every_band_empty(void)
{
    tone(1000.0, 0.0);
    spectrum_analyse(samples, RATE, levels);
    for (int band = 0; band < SPECTRUM_BANDS; band++) {
        CHECK_EQUAL(0, levels[band]);
    }
}

static void a_kilohertz_tone_lights_the_bands_around_a_kilohertz(void)
{
    tone(1000.0, 30000.0);
    spectrum_analyse(samples, RATE, levels);
    int loudest = loudest_band();
    CHECK(loudest == 10 || loudest == 11);
    CHECK(levels[loudest] > SPECTRUM_TOP / 2);
    CHECK(levels[loudest] > levels[2] + 10);
    CHECK(levels[loudest] > levels[20] + 10);
}

static void a_low_tone_lights_the_low_bands(void)
{
    tone(150.0, 30000.0);
    spectrum_analyse(samples, RATE, levels);
    CHECK(loudest_band() <= 4);
}

static void a_full_scale_low_tone_at_a_high_rate_stays_in_range(void)
{
    for (int index = 0; index < SPECTRUM_WINDOW; index++) {
        samples[index] = INT16_MAX;
    }
    spectrum_analyse(samples, 192000, levels);
    CHECK(levels[0] > SPECTRUM_TOP / 2);
    CHECK(levels[0] >= levels[SPECTRUM_BANDS - 1]);
}

static void a_quieter_tone_draws_a_shorter_bar(void)
{
    tone(3000.0, 30000.0);
    spectrum_analyse(samples, RATE, levels);
    uint8_t loud = levels[loudest_band()];
    tone(3000.0, 1000.0);
    spectrum_analyse(samples, RATE, levels);
    CHECK(levels[loudest_band()] + 10 < loud);
    CHECK(levels[loudest_band()] > 0);
}

static void bands_above_half_the_rate_stay_empty(void)
{
    tone(5000.0, 30000.0);
    spectrum_analyse(samples, 22050, levels);
    CHECK_EQUAL(0, levels[SPECTRUM_BANDS - 1]);
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(silence_leaves_every_band_empty),
        TEST_CASE(a_kilohertz_tone_lights_the_bands_around_a_kilohertz),
        TEST_CASE(a_low_tone_lights_the_low_bands),
        TEST_CASE(a_full_scale_low_tone_at_a_high_rate_stays_in_range),
        TEST_CASE(a_quieter_tone_draws_a_shorter_bar),
        TEST_CASE(bands_above_half_the_rate_stay_empty),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
