#include <string.h>

#include "check.h"
#include "sound/autoeq.h"

static bool fit_text(const char *text, size_t chunk, int8_t gains[EQUALIZER_CUSTOM_BANDS])
{
    AutoEq fit;
    autoeq_begin(&fit);
    size_t length = strlen(text);
    for (size_t offset = 0; offset < length; offset += chunk) {
        size_t piece = length - offset < chunk ? length - offset : chunk;
        autoeq_feed(&fit, text + offset, piece);
    }
    return autoeq_finish(&fit, gains);
}

static const char GRAPHIC[] = "GraphicEQ: 20 -8.0; 63 4.0; 160 -2.4; 400 0.0; 1000 1.6; "
                              "2500 -3.5; 6300 6.2; 16000 -1.4; 20000 -20.0";

static void a_graphic_eq_line_sets_each_band_from_its_frequency(void)
{
    int8_t gains[EQUALIZER_CUSTOM_BANDS];
    CHECK(fit_text(GRAPHIC, strlen(GRAPHIC), gains));
    const int8_t expected[EQUALIZER_CUSTOM_BANDS] = {4, -2, 0, 2, -4, 6, -1};
    for (int band = 0; band < EQUALIZER_CUSTOM_BANDS; band++) {
        CHECK_EQUAL(expected[band], gains[band]);
    }
}

static void the_file_can_arrive_in_any_size_of_piece(void)
{
    int8_t whole[EQUALIZER_CUSTOM_BANDS];
    int8_t pieces[EQUALIZER_CUSTOM_BANDS];
    CHECK(fit_text(GRAPHIC, strlen(GRAPHIC), whole));
    CHECK(fit_text(GRAPHIC, 3, pieces));
    CHECK(memcmp(whole, pieces, sizeof whole) == 0);
}

static void between_points_the_curve_is_interpolated(void)
{
    int8_t gains[EQUALIZER_CUSTOM_BANDS];
    CHECK(fit_text("GraphicEQ: 900 0.0; 1100 4.0", 64, gains));
    CHECK_EQUAL(2, gains[3]);
    CHECK_EQUAL(0, gains[0]);
    CHECK_EQUAL(4, gains[6]);
}

static void filter_lines_give_points_and_the_preamp_is_ignored(void)
{
    static const char PARAMETRIC[] = "Preamp: -6.2 dB\r\n"
                                     "Filter 1: ON LSC Fc 105 Hz Gain 5.6 dB Q 0.70\r\n"
                                     "Filter 2: ON PK Fc 1000 Hz Gain -3.0 dB Q 1.41\r\n"
                                     "Filter 3: ON HSC Fc 10000 Hz Gain 2.0 dB Q 0.70\r\n";
    int8_t gains[EQUALIZER_CUSTOM_BANDS];
    CHECK(fit_text(PARAMETRIC, sizeof PARAMETRIC - 1, gains));
    CHECK_EQUAL(6, gains[0]);
    CHECK_EQUAL(-3, gains[3]);
    CHECK_EQUAL(2, gains[6]);
}

static void gains_stop_at_twelve_decibels(void)
{
    int8_t gains[EQUALIZER_CUSTOM_BANDS];
    CHECK(fit_text("GraphicEQ: 20 30.0; 20000 -30.0", 64, gains));
    CHECK_EQUAL(EQUALIZER_GAIN_MAX_DB, gains[0]);
    CHECK_EQUAL(EQUALIZER_GAIN_MIN_DB, gains[6]);
}

static void text_without_a_curve_is_refused(void)
{
    int8_t gains[EQUALIZER_CUSTOM_BANDS];
    CHECK(!fit_text("Hello there, this is not an EQ file 123", 64, gains));
    CHECK(!fit_text("GraphicEQ: 100 2.0", 64, gains));
    CHECK(!fit_text("", 64, gains));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(a_graphic_eq_line_sets_each_band_from_its_frequency),
        TEST_CASE(the_file_can_arrive_in_any_size_of_piece),
        TEST_CASE(between_points_the_curve_is_interpolated),
        TEST_CASE(filter_lines_give_points_and_the_preamp_is_ignored),
        TEST_CASE(gains_stop_at_twelve_decibels),
        TEST_CASE(text_without_a_curve_is_refused),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
