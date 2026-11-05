#include <string.h>

#include "check.h"
#include "tags_internal.h"

static bool utf16le_decodes_to(const uint16_t *units, size_t count, const char *expected)
{
    uint8_t bytes[64];
    for (size_t index = 0; index < count; index++) {
        bytes[2 * index] = (uint8_t)units[index];
        bytes[2 * index + 1] = (uint8_t)(units[index] >> 8);
    }
    char out[TRACK_TAG_TEXT_CAPACITY];
    tag_decode(out, bytes, (uint32_t)(2 * count), TAG_UTF16LE);
    return strcmp(expected, out) == 0;
}

static void a_last_character_from_u9000_up_is_kept(void)
{
    static const uint16_t ARTIST[] = {0x5E73, 0x6CA2, 0x9032};
    CHECK(utf16le_decodes_to(ARTIST, 3, "\xE5\xB9\xB3\xE6\xB2\xA2\xE9\x80\xB2"));
    static const uint16_t ALBUM[] = {0x767D, 0x864E, 0x91CE};
    CHECK(utf16le_decodes_to(ALBUM, 3, "\xE7\x99\xBD\xE8\x99\x8E\xE9\x87\x8E"));
}

static void a_last_hangul_syllable_is_kept(void)
{
    static const uint16_t TITLE[] = {0xAF43, 0xAC08, 0xD53C};
    CHECK(utf16le_decodes_to(TITLE, 3, "\xEA\xBD\x83\xEA\xB0\x88\xED\x94\xBC"));
}

static void a_last_greek_letter_is_kept(void)
{
    static const uint16_t WORD[] = {0x03B1, 0x037B};
    CHECK(utf16le_decodes_to(WORD, 2, "\xCE\xB1\xCD\xBB"));
}

static void real_trailing_spaces_are_still_trimmed(void)
{
    static const uint16_t PADDED[] = {0x0041, 0x0020, 0x3000, 0x0009};
    CHECK(utf16le_decodes_to(PADDED, 4, "A"));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(a_last_character_from_u9000_up_is_kept),
        TEST_CASE(a_last_hangul_syllable_is_kept),
        TEST_CASE(a_last_greek_letter_is_kept),
        TEST_CASE(real_trailing_spaces_are_still_trimmed),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
