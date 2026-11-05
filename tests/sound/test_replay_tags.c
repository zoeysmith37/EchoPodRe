#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "sound/replay_tags.h"

typedef struct Memory {
    uint8_t *bytes;
    uint32_t size;
} Memory;

static bool read_memory(void *context, uint32_t offset, void *buffer, uint32_t length)
{
    const Memory *memory = context;
    if (offset > memory->size || length > memory->size - offset) {
        return false;
    }
    memcpy(buffer, memory->bytes + offset, length);
    return true;
}

static Memory load(const char *folder, const char *name)
{
    char path[512];
    snprintf(path, sizeof path, "%s/%s/%s", ECHO_FIXTURE_DIR, folder, name);
    Memory memory = {NULL, 0};
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return memory;
    }
    fseek(file, 0, SEEK_END);
    memory.size = (uint32_t)ftell(file);
    fseek(file, 0, SEEK_SET);
    memory.bytes = malloc(memory.size);
    memory.size = (uint32_t)fread(memory.bytes, 1, memory.size, file);
    fclose(file);
    return memory;
}

static void every_format_gives_its_gains_and_peaks(void)
{
    static const char *const NAMES[] = {"replaygain.flac", "replaygain.mp3", "replaygain_v23.mp3",
                                        "replaygain.m4a",  "replaygain.ape", "replaygain.ogg"};
    for (size_t index = 0; index < sizeof NAMES / sizeof NAMES[0]; index++) {
        Memory memory = load("replaygain", NAMES[index]);
        CHECK(memory.bytes != NULL);
        ReplayTags tags;
        CHECK(replay_tags_read(read_memory, &memory, memory.size, &tags));
        CHECK(tags.has_track && tags.has_album);
        CHECK_EQUAL(-725, tags.track_hundredths);
        CHECK_EQUAL(-610, tags.album_hundredths);
        CHECK(tags.track_peak_q16 >= 65400 && tags.track_peak_q16 <= 65410);
        CHECK_EQUAL(65536u, tags.album_peak_q16);
        free(memory.bytes);
    }
}

static void untagged_files_have_no_gain(void)
{
    static const char *const NAMES[] = {"tagged.flac", "id3v24.mp3", "aac.m4a", "tagged.ogg",
                                        "untagged.flac"};
    for (size_t index = 0; index < sizeof NAMES / sizeof NAMES[0]; index++) {
        Memory memory = load("tags", NAMES[index]);
        CHECK(memory.bytes != NULL);
        ReplayTags tags;
        CHECK(!replay_tags_read(read_memory, &memory, memory.size, &tags));
        free(memory.bytes);
    }
}

static void damaged_files_never_read_outside_the_file(void)
{
    Memory memory = load("replaygain", "replaygain.m4a");
    uint8_t *copy = malloc(memory.size);
    for (uint32_t flip = 0; flip < memory.size; flip += 1 + memory.size / 400) {
        memcpy(copy, memory.bytes, memory.size);
        copy[flip] ^= 0xFF;
        Memory damaged = {copy, memory.size};
        ReplayTags tags;
        replay_tags_read(read_memory, &damaged, damaged.size, &tags);
    }
    for (uint32_t cut = 0; cut < memory.size; cut += 1 + memory.size / 300) {
        Memory truncated = {memory.bytes, cut};
        ReplayTags tags;
        replay_tags_read(read_memory, &truncated, cut, &tags);
    }
    free(copy);
    free(memory.bytes);
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(every_format_gives_its_gains_and_peaks),
        TEST_CASE(untagged_files_have_no_gain),
        TEST_CASE(damaged_files_never_read_outside_the_file),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
