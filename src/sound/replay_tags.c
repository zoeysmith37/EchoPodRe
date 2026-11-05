#include "sound/replay_tags.h"

#include "sound/replay_gain.h"

enum {
    WINDOW = 512,
    REFILL = 256,
    LOOKAHEAD = WINDOW - REFILL,
    VALUE_CAPACITY = 16,
    VALUE_SEARCH = 24,
    KEY_COUNT = 4,
    OGG_SCAN = 64 * 1024,
    FLAC_BLOCKS = 32,
    FLAC_COMMENT = 4,
    FLAC_LAST = 0x80,
    ID3_HEADER = 10,
    ID3_FRAMES = 256,
    APE_FOOTER = 32,
    ID3V1_SIZE = 128,
    ATOM_HEADER = 8,
    META_SKIP = 4,
    ATOM_LIMIT = 64
};

typedef struct Scanner {
    ReplayRead read;
    void *context;
    uint32_t size;
    ReplayTags *tags;
    uint8_t window[WINDOW];
} Scanner;

static const char *const KEYS[KEY_COUNT] = {
    "replaygain_track_gain",
    "replaygain_album_gain",
    "replaygain_track_peak",
    "replaygain_album_peak",
};

static bool fetch(Scanner *scanner, uint32_t offset, void *buffer, uint32_t length)
{
    return offset <= scanner->size && length <= scanner->size - offset &&
           scanner->read(scanner->context, offset, buffer, length);
}

static uint32_t be32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] << 24 | (uint32_t)bytes[1] << 16 | (uint32_t)bytes[2] << 8 | bytes[3];
}

static uint32_t le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[3] << 24 | (uint32_t)bytes[2] << 16 | (uint32_t)bytes[1] << 8 | bytes[0];
}

static uint32_t syncsafe(const uint8_t *bytes)
{
    return (uint32_t)(bytes[0] & 0x7F) << 21 | (uint32_t)(bytes[1] & 0x7F) << 14 |
           (uint32_t)(bytes[2] & 0x7F) << 7 | (bytes[3] & 0x7F);
}

static bool same(const uint8_t *bytes, const char *text, uint32_t length)
{
    for (uint32_t index = 0; index < length; index++) {
        if (bytes[index] != (uint8_t)text[index]) {
            return false;
        }
    }
    return true;
}

static uint8_t lower(uint8_t byte)
{
    return byte >= 'A' && byte <= 'Z' ? (uint8_t)(byte + ('a' - 'A')) : byte;
}

static bool value_char(uint8_t byte)
{
    return (byte >= '0' && byte <= '9') || byte == '.' || byte == '-' || byte == '+';
}

static uint32_t skip_zeros(const uint8_t *bytes, uint32_t at, uint32_t end)
{
    while (at < end && bytes[at] == 0) {
        at++;
    }
    return at;
}

static uint32_t match_key(const uint8_t *bytes, uint32_t at, uint32_t end, const char *key)
{
    for (const char *wanted = key; *wanted != '\0'; wanted++) {
        at = wanted == key ? at : skip_zeros(bytes, at, end);
        if (at >= end || lower(bytes[at]) != (uint8_t)*wanted) {
            return 0;
        }
        at++;
    }
    return at;
}

static void take_value(ReplayTags *tags, int key, const uint8_t *bytes, uint32_t at, uint32_t end)
{
    uint32_t limit = at + VALUE_SEARCH < end ? at + VALUE_SEARCH : end;
    while (at < limit && !value_char(bytes[at])) {
        at++;
    }
    char text[VALUE_CAPACITY];
    uint32_t length = 0;
    while (at < end && length + 1 < VALUE_CAPACITY) {
        at = skip_zeros(bytes, at, end);
        if (at >= end || !value_char(bytes[at])) {
            break;
        }
        text[length++] = (char)bytes[at++];
    }
    text[length] = '\0';
    if (length == 0) {
        return;
    }
    if (key == 0) {
        tags->has_track = replay_gain_parse(text, &tags->track_hundredths) || tags->has_track;
    } else if (key == 1) {
        tags->has_album = replay_gain_parse(text, &tags->album_hundredths) || tags->has_album;
    } else if (key == 2) {
        tags->track_peak_q16 = replay_gain_peak_q16(text);
    } else {
        tags->album_peak_q16 = replay_gain_peak_q16(text);
    }
}

static void scan(Scanner *scanner, uint32_t start, uint32_t end)
{
    end = end < scanner->size ? end : scanner->size;
    uint32_t filled = 0;
    uint32_t base = start;
    while (base < end) {
        uint32_t want = end - base < WINDOW ? end - base : WINDOW;
        if (filled < want &&
            !fetch(scanner, base + filled, scanner->window + filled, want - filled)) {
            return;
        }
        filled = want;
        bool last = base + filled >= end;
        uint32_t stop = last ? filled : REFILL;
        for (uint32_t at = 0; at < stop; at++) {
            for (int key = 0; key < KEY_COUNT; key++) {
                uint32_t after = match_key(scanner->window, at, filled, KEYS[key]);
                if (after != 0) {
                    take_value(scanner->tags, key, scanner->window, after, filled);
                }
            }
        }
        if (last) {
            return;
        }
        for (uint32_t index = 0; index < filled - REFILL; index++) {
            scanner->window[index] = scanner->window[REFILL + index];
        }
        filled -= REFILL;
        base += REFILL;
    }
}

static void scan_flac(Scanner *scanner)
{
    uint32_t offset = 4;
    for (int block = 0; block < FLAC_BLOCKS; block++) {
        uint8_t header[4];
        if (!fetch(scanner, offset, header, sizeof header)) {
            return;
        }
        uint32_t length = (uint32_t)header[1] << 16 | (uint32_t)header[2] << 8 | header[3];
        if ((header[0] & 0x7F) == FLAC_COMMENT) {
            scan(scanner, offset + 4, offset + 4 + length);
        }
        if ((header[0] & FLAC_LAST) != 0) {
            return;
        }
        offset += 4 + length;
    }
}

static void scan_id3(Scanner *scanner, const uint8_t *header)
{
    uint8_t version = header[3];
    uint32_t end = ID3_HEADER + syncsafe(header + 6);
    uint32_t frame_header = version < 3 ? 6 : ID3_HEADER;
    uint32_t offset = ID3_HEADER;
    for (int frame = 0; frame < ID3_FRAMES && offset + frame_header <= end; frame++) {
        uint8_t bytes[ID3_HEADER];
        if (!fetch(scanner, offset, bytes, frame_header) || bytes[0] == 0) {
            return;
        }
        uint32_t length = version < 3
                              ? (uint32_t)bytes[3] << 16 | (uint32_t)bytes[4] << 8 | bytes[5]
                          : version > 3 ? syncsafe(bytes + 4)
                                        : be32(bytes + 4);
        if (same(bytes, version < 3 ? "TXX" : "TXXX", version < 3 ? 3 : 4)) {
            scan(scanner, offset + frame_header, offset + frame_header + length);
        }
        offset += frame_header + length;
    }
}

static bool find_atom(Scanner *scanner, uint32_t *start, uint32_t *end, const char *type)
{
    uint32_t offset = *start;
    for (int atom = 0; atom < ATOM_LIMIT && offset + ATOM_HEADER <= *end; atom++) {
        uint8_t header[ATOM_HEADER];
        if (!fetch(scanner, offset, header, sizeof header)) {
            return false;
        }
        uint32_t length = be32(header);
        if (length < ATOM_HEADER || length > *end - offset) {
            return false;
        }
        if (same(header + 4, type, 4)) {
            *start = offset + ATOM_HEADER;
            *end = offset + length;
            return true;
        }
        offset += length;
    }
    return false;
}

static void scan_mp4(Scanner *scanner)
{
    uint32_t start = 0;
    uint32_t end = scanner->size;
    if (!find_atom(scanner, &start, &end, "moov") || !find_atom(scanner, &start, &end, "udta") ||
        !find_atom(scanner, &start, &end, "meta")) {
        return;
    }
    start += META_SKIP;
    if (!find_atom(scanner, &start, &end, "ilst")) {
        return;
    }
    while (start < end) {
        uint32_t item_start = start;
        uint32_t item_end = end;
        if (!find_atom(scanner, &item_start, &item_end, "----")) {
            return;
        }
        scan(scanner, item_start, item_end);
        start = item_end;
    }
}

static void scan_ape(Scanner *scanner)
{
    for (uint32_t trailer = 0; trailer <= ID3V1_SIZE; trailer += ID3V1_SIZE) {
        uint8_t footer[APE_FOOTER];
        if (scanner->size < APE_FOOTER + trailer ||
            !fetch(scanner, scanner->size - trailer - APE_FOOTER, footer, sizeof footer)) {
            continue;
        }
        uint32_t length = le32(footer + 12);
        uint32_t footer_at = scanner->size - trailer - APE_FOOTER;
        if (same(footer, "APETAGEX", 8) && length >= APE_FOOTER &&
            length - APE_FOOTER <= footer_at) {
            scan(scanner, footer_at + APE_FOOTER - length, footer_at);
            return;
        }
    }
}

bool replay_tags_read(ReplayRead read, void *context, uint32_t size, ReplayTags *tags)
{
    static Scanner scanner;
    *tags = (ReplayTags){0};
    scanner = (Scanner){.read = read, .context = context, .size = size, .tags = tags};
    uint8_t header[ID3_HEADER + 2];
    if (!fetch(&scanner, 0, header, sizeof header)) {
        return false;
    }
    if (same(header, "fLaC", 4)) {
        scan_flac(&scanner);
    } else if (same(header, "ID3", 3)) {
        scan_id3(&scanner, header);
    } else if (same(header, "OggS", 4)) {
        scan(&scanner, 0, OGG_SCAN);
    } else if (same(header + 4, "ftyp", 4)) {
        scan_mp4(&scanner);
    }
    if (!tags->has_track && !tags->has_album) {
        scan_ape(&scanner);
    }
    return tags->has_track || tags->has_album;
}
