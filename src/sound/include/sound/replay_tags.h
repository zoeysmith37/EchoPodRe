#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct ReplayTags {
    bool has_track;
    bool has_album;
    int32_t track_hundredths;
    int32_t album_hundredths;
    uint32_t track_peak_q16;
    uint32_t album_peak_q16;
} ReplayTags;

typedef bool (*ReplayRead)(void *context, uint32_t offset, void *buffer, uint32_t length);

bool replay_tags_read(ReplayRead read, void *context, uint32_t size, ReplayTags *tags);
