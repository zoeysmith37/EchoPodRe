#include "now_playing_screen.h"

#include <stddef.h>

#include "core/format.h"
#include "core/i18n.h"
#include "core/string_builder.h"
#include "gfx/image.h"
#include "settings/settings.h"
#include "ui/header.h"
#include "ui/icons.h"
#include "ui/label.h"
#include "ui/marquee.h"

enum {
    COVER_TOP = 26,
    COVER_SIDE = 88,
    COVER_GAP = 10,
    PLACEHOLDER_WASH = 4,
    NOTE_GRID = 88,
    NOTE_HEAD_X = 37,
    NOTE_HEAD_Y = 61,
    NOTE_HEAD_RX = 12,
    NOTE_HEAD_RY = 9,
    NOTE_TILT_COS = 15,
    NOTE_TILT_SIN = 6,
    NOTE_TILT_SCALE = 16,
    NOTE_STEM_LEFT = 45,
    NOTE_STEM_RIGHT = 49,
    NOTE_TOP = 20,
    NOTE_FLAG_LENGTH = 15,
    NOTE_FLAG_DEPTH = 9,
    TITLE_TOP = 24,
    ARTIST_TOP = 44,
    ALBUM_TOP = 62,
    TEXT_LINE_HEIGHT = 20,
    FORMAT_TOP = 98,
    DETAIL_TOP = 80,
    MODES_TOP = 80,
    SMALL_LINE_HEIGHT = 16,
    CODEC_PADDING = 4,
    TRACK_NUMBER_GAP = 6,
    DEFAULT_SPECTRUM_RATE = 44100,
    SPECTRUM_PERIOD_MS = 40,
    BAR_FALL = 3,
    PEAK_FALL = 1,
    BARS_TOP = 66,
    BARS_HEIGHT = 46,
    BAR_GAP = 2,
    PEAK_HEIGHT = 2,
    CODEC_GAP = 7,
    PROGRESS_TOP = 128,
    PROGRESS_HEIGHT = 3,
    TIMES_TOP = 121,
    TIMES_INLINE_GAP = 6,
    MARKER_WIDTH = 2,
    MARKER_OVERHANG = 2,
    TIME_CAPACITY = 16,
    BADGE_SIZE = 40,
    BADGE_ICON_SIZE = 18,
    STATUS_CAPACITY = 64,
    BITRATE_CAPACITY = 24,
    RATE_CAPACITY = 16,
    PORTRAIT_COVER_GAP = 12,
    PORTRAIT_TEXT_GAP = 10,
    PORTRAIT_FORMAT_GAP = 4,
    PORTRAIT_BOTTOM_MARGIN = 2,
    PORTRAIT_PROGRESS_GAP = 3,
    PORTRAIT_TIMES_GAP = 2
};

typedef struct Layout {
    int cover_left;
    int cover_top;
    int cover_size;
    int title_top;
    int format_top;
    int detail_top;
    int modes_top;
    int progress_top;
    int times_top;
    bool centered;
} Layout;

static const char SEPARATOR[] = " \xC2\xB7 ";

static const StringId SHUFFLE_TEXT[SHUFFLE_MODE_COUNT - 1] = {
    STR_MENU_SHUFFLE_SONGS, STR_MENU_SHUFFLE_ALBUMS, STR_MENU_SHUFFLE_ENDLESS};
static const StringId REPEAT_TEXT[REPEAT_MODE_COUNT - 1] = {STR_MENU_REPEAT_ONE,
                                                            STR_MENU_REPEAT_ALL};

const char *now_playing_codec_name(HalAudioCodec codec)
{
    switch (codec) {
    case HAL_AUDIO_CODEC_FLAC:
        return "FLAC";
    case HAL_AUDIO_CODEC_MP3:
        return "MP3";
    case HAL_AUDIO_CODEC_WAV:
        return "WAV";
    case HAL_AUDIO_CODEC_ALAC:
        return "ALAC";
    case HAL_AUDIO_CODEC_AAC:
        return "AAC";
    case HAL_AUDIO_CODEC_OPUS:
        return "Opus";
    case HAL_AUDIO_CODEC_UNKNOWN:
        return "";
    }
    return "";
}

void now_playing_stream_text(HalAudioFormat format, char *buffer, size_t capacity)
{
    StringBuilder builder = string_builder_make(buffer, capacity);
    if (format.codec == HAL_AUDIO_CODEC_UNKNOWN || format.sample_rate == 0) {
        return;
    }
    if (format.bits_per_sample > 0) {
        string_builder_append_unsigned(&builder, format.bits_per_sample);
        string_builder_append(&builder, "-bit");
        string_builder_append(&builder, SEPARATOR);
    }
    char rate[RATE_CAPACITY];
    format_sample_rate(format.sample_rate, rate, sizeof rate);
    string_builder_append(&builder, rate);
}

void now_playing_detail_text(const PlayerStatus *status, char *buffer, size_t capacity)
{
    StringBuilder builder = string_builder_make(buffer, capacity);
    bool has_bitrate =
        status->format.codec != HAL_AUDIO_CODEC_UNKNOWN && status->format.bitrate_kbps > 0;
    if (has_bitrate) {
        char bitrate[BITRATE_CAPACITY];
        format_bitrate(status->format.bitrate_kbps, bitrate, sizeof bitrate);
        string_builder_append(&builder, bitrate);
    }
}

static const char *header_text(NowPlayingScreen *now_playing)
{
    PlayQueuePlace place = now_playing->status.place;
    if (place.total == 0) {
        return now_playing->screen.title;
    }
    StringBuilder text = string_builder_make(now_playing->place, sizeof now_playing->place);
    string_builder_append_unsigned(&text, place.number);
    string_builder_append(&text, " / ");
    string_builder_append_unsigned(&text, place.total);
    return now_playing->place;
}

static NowPlayingCommand by_gesture(KeyGesture gesture, NowPlayingCommand press,
                                    NowPlayingCommand hold)
{
    switch (gesture) {
    case KEY_GESTURE_PRESS:
        return press;
    case KEY_GESTURE_LONG_PRESS:
        return hold;
    case KEY_GESTURE_REPEAT:
        return NOW_PLAYING_NONE;
    }
    return NOW_PLAYING_NONE;
}

uint32_t now_playing_scrub_target(uint32_t position_ms, uint32_t duration_ms, int32_t delta_ms)
{
    int64_t target = (int64_t)position_ms + delta_ms;
    if (target < 0) {
        return 0;
    }
    return target > duration_ms ? duration_ms : (uint32_t)target;
}

static NowPlayingCommand scrub_command_for(KeyEvent event)
{
    bool held = event.gesture != KEY_GESTURE_PRESS;
    switch (event.key) {
    case KEY_VOLUME_UP:
        return held ? NOW_PLAYING_SCRUB_FORWARD_FAST : NOW_PLAYING_SCRUB_FORWARD;
    case KEY_VOLUME_DOWN:
        return held ? NOW_PLAYING_SCRUB_BACK_FAST : NOW_PLAYING_SCRUB_BACK;
    case KEY_PLAY:
        return by_gesture(event.gesture, NOW_PLAYING_SCRUB_COMMIT, NOW_PLAYING_NONE);
    case KEY_BACK:
        return by_gesture(event.gesture, NOW_PLAYING_SCRUB_CANCEL, NOW_PLAYING_HOME);
    case KEY_MENU:
    case KEY_POWER:
        return NOW_PLAYING_NONE;
    }
    return NOW_PLAYING_NONE;
}

NowPlayingCommand now_playing_command_for(KeyEvent event, bool scrubbing)
{
    if (scrubbing) {
        return scrub_command_for(event);
    }
    switch (event.key) {
    case KEY_VOLUME_UP:
        return by_gesture(event.gesture, NOW_PLAYING_VOLUME_UP, NOW_PLAYING_NEXT);
    case KEY_VOLUME_DOWN:
        return by_gesture(event.gesture, NOW_PLAYING_VOLUME_DOWN, NOW_PLAYING_PREVIOUS);
    case KEY_PLAY:
        return by_gesture(event.gesture, NOW_PLAYING_TOGGLE_PAUSE, NOW_PLAYING_SCRUB_START);
    case KEY_BACK:
        return by_gesture(event.gesture, NOW_PLAYING_LEAVE, NOW_PLAYING_HOME);
    case KEY_MENU:
        return by_gesture(event.gesture, NOW_PLAYING_UP_NEXT, NOW_PLAYING_VISUALISER);
    case KEY_POWER:
        return NOW_PLAYING_NONE;
    }
    return NOW_PLAYING_NONE;
}

int now_playing_progress_width(uint32_t position_ms, uint32_t duration_ms, int width)
{
    if (duration_ms == 0) {
        return 0;
    }
    if (position_ms >= duration_ms) {
        return width;
    }
    return (int)((uint64_t)position_ms * (uint64_t)width / duration_ms);
}

NowPlayingFeedback now_playing_feedback_for(NowPlayingCommand command, PlayerState after)
{
    switch (command) {
    case NOW_PLAYING_VOLUME_UP:
    case NOW_PLAYING_VOLUME_DOWN:
        return NOW_PLAYING_FEEDBACK_VOLUME;
    case NOW_PLAYING_NEXT:
        return NOW_PLAYING_FEEDBACK_NEXT;
    case NOW_PLAYING_PREVIOUS:
        return NOW_PLAYING_FEEDBACK_PREVIOUS;
    case NOW_PLAYING_TOGGLE_PAUSE:
        return after == PLAYER_PAUSED ? NOW_PLAYING_FEEDBACK_PAUSE : NOW_PLAYING_FEEDBACK_PLAY;
    default:
        return NOW_PLAYING_FEEDBACK_NONE;
    }
}

bool now_playing_feedback_visible(NowPlayingFeedback feedback, uint32_t started_ms, uint32_t now_ms)
{
    if (feedback == NOW_PLAYING_FEEDBACK_NONE) {
        return false;
    }
    uint32_t duration = feedback == NOW_PLAYING_FEEDBACK_VOLUME ? NOW_PLAYING_VOLUME_FEEDBACK_MS
                                                                : NOW_PLAYING_BADGE_MS;
    return now_ms - started_ms < duration;
}

int now_playing_volume_width(uint8_t volume, int width)
{
    uint8_t level = volume < SETTINGS_VOLUME_MAX ? volume : SETTINGS_VOLUME_MAX;
    return level * width / SETTINGS_VOLUME_MAX;
}

static void move_scrub(NowPlayingScreen *now_playing, int32_t delta_ms)
{
    now_playing->scrub_position_ms = now_playing_scrub_target(
        now_playing->scrub_position_ms, now_playing->status.duration_ms, delta_ms);
}

static void start_scrub(NowPlayingScreen *now_playing)
{
    now_playing->scrubbing = now_playing->status.has_track;
    now_playing->scrub_position_ms = now_playing->status.position_ms;
}

static void commit_scrub(NowPlayingScreen *now_playing)
{
    player_seek(now_playing->config.player, now_playing->scrub_position_ms);
    now_playing->scrubbing = false;
}

static ScreenAction run_scrub_command(NowPlayingScreen *now_playing, NowPlayingCommand command)
{
    switch (command) {
    case NOW_PLAYING_SCRUB_START:
        start_scrub(now_playing);
        break;
    case NOW_PLAYING_SCRUB_FORWARD:
        move_scrub(now_playing, NOW_PLAYING_SCRUB_STEP_MS);
        break;
    case NOW_PLAYING_SCRUB_FORWARD_FAST:
        move_scrub(now_playing, NOW_PLAYING_SCRUB_FAST_STEP_MS);
        break;
    case NOW_PLAYING_SCRUB_BACK:
        move_scrub(now_playing, -NOW_PLAYING_SCRUB_STEP_MS);
        break;
    case NOW_PLAYING_SCRUB_BACK_FAST:
        move_scrub(now_playing, -NOW_PLAYING_SCRUB_FAST_STEP_MS);
        break;
    case NOW_PLAYING_SCRUB_COMMIT:
        commit_scrub(now_playing);
        break;
    default:
        now_playing->scrubbing = false;
        break;
    }
    return screen_action_none();
}

bool now_playing_shows_visualiser(const NowPlayingScreen *now_playing)
{
    const SettingsStore *settings = now_playing->config.settings;
    return settings != NULL && settings->settings.visualiser;
}

const char *now_playing_screen_view_value(const void *context)
{
    const NowPlayingScreen *now_playing = context;
    return i18n_text(now_playing_shows_visualiser(now_playing) ? STR_ON : STR_OFF);
}

ScreenAction now_playing_screen_toggle_view(void *context)
{
    NowPlayingScreen *now_playing = context;
    SettingsStore *settings = now_playing->config.settings;
    if (settings == NULL) {
        return screen_action_none();
    }
    settings->settings.visualiser = !settings->settings.visualiser;
    for (int band = 0; band < SPECTRUM_BANDS; band++) {
        now_playing->bars[band] = 0;
        now_playing->peaks[band] = 0;
    }
    settings_store_save(settings);
    return screen_action_none();
}

static ScreenAction run_command(NowPlayingScreen *now_playing, NowPlayingCommand command)
{
    Player *player = now_playing->config.player;
    switch (command) {
    case NOW_PLAYING_TOGGLE_PAUSE:
        player_toggle_pause(player);
        break;
    case NOW_PLAYING_NEXT:
        player_skip(player, 1);
        break;
    case NOW_PLAYING_PREVIOUS:
        player_skip(player, -1);
        break;
    case NOW_PLAYING_VOLUME_UP:
        player_change_volume(player, 1);
        break;
    case NOW_PLAYING_VOLUME_DOWN:
        player_change_volume(player, -1);
        break;
    case NOW_PLAYING_LEAVE:
        return screen_action_pop();
    case NOW_PLAYING_UP_NEXT:
        return now_playing->config.up_next != NULL ? screen_action_push(now_playing->config.up_next)
                                                   : screen_action_none();
    case NOW_PLAYING_VISUALISER:
        return now_playing->config.options != NULL ? screen_action_push(now_playing->config.options)
                                                   : now_playing_screen_toggle_view(now_playing);
    case NOW_PLAYING_HOME:
        now_playing->scrubbing = false;
        return screen_action_pop_to_root();
    case NOW_PLAYING_SCRUB_START:
    case NOW_PLAYING_SCRUB_FORWARD:
    case NOW_PLAYING_SCRUB_FORWARD_FAST:
    case NOW_PLAYING_SCRUB_BACK:
    case NOW_PLAYING_SCRUB_BACK_FAST:
    case NOW_PLAYING_SCRUB_COMMIT:
    case NOW_PLAYING_SCRUB_CANCEL:
        return run_scrub_command(now_playing, command);
    case NOW_PLAYING_NONE:
        break;
    }
    return screen_action_none();
}

static void load_texts(NowPlayingScreen *now_playing, uint16_t track_index)
{
    const Library *library = now_playing->config.library;
    LibraryTrack track;
    LibraryAlbum album;
    LibraryGroup artist;
    now_playing->title[0] = '\0';
    now_playing->artist[0] = '\0';
    now_playing->album[0] = '\0';
    now_playing->track_number = 0;
    if (!library_read_track(library, track_index, &track)) {
        return;
    }
    now_playing->track_number = track.number;
    library_read_string(library, track.title, now_playing->title, NOW_PLAYING_TEXT_CAPACITY);
    if (library_read_group(library, LIBRARY_ARTISTS, track.artist, &artist)) {
        library_read_string(library, artist.name, now_playing->artist, NOW_PLAYING_TEXT_CAPACITY);
    }
    now_playing->album_index = track.album;
    if (library_read_album(library, track.album, &album)) {
        library_read_string(library, album.title, now_playing->album, NOW_PLAYING_TEXT_CAPACITY);
    }
}

static void refresh(NowPlayingScreen *now_playing, uint32_t now_ms)
{
    now_playing->now_ms = now_ms;
    now_playing->status = player_status(now_playing->config.player);
    bool changed = !now_playing->has_text || now_playing->text_track != now_playing->status.track;
    if (now_playing->status.has_track && changed) {
        load_texts(now_playing, now_playing->status.track);
        now_playing->has_text = true;
        now_playing->text_track = now_playing->status.track;
        now_playing->text_changed_ms = now_ms;
    }
}

static ScreenAction handle_key(void *context, KeyEvent event, uint32_t now_ms)
{
    NowPlayingScreen *now_playing = context;
    NowPlayingCommand command = now_playing_command_for(event, now_playing->scrubbing);
    ScreenAction action = run_command(now_playing, command);
    refresh(now_playing, now_ms);
    NowPlayingFeedback feedback = now_playing_feedback_for(command, now_playing->status.state);
    if (feedback != NOW_PLAYING_FEEDBACK_NONE) {
        now_playing->feedback = feedback;
        now_playing->feedback_started_ms = now_ms;
    }
    return action;
}

static void enter(void *context, uint32_t now_ms)
{
    NowPlayingScreen *now_playing = context;
    now_playing->has_text = false;
    now_playing->scrubbing = false;
    now_playing->feedback = NOW_PLAYING_FEEDBACK_NONE;
    refresh(now_playing, now_ms);
}

static bool showing(const NowPlayingScreen *now_playing, NowPlayingFeedback feedback)
{
    return now_playing->feedback == feedback &&
           now_playing_feedback_visible(feedback, now_playing->feedback_started_ms,
                                        now_playing->now_ms);
}

static void follow_spectrum(NowPlayingScreen *now_playing)
{
    int16_t samples[SPECTRUM_WINDOW];
    uint8_t levels[SPECTRUM_BANDS] = {0};
    bool playing = now_playing->status.state == PLAYER_PLAYING;
    if (playing && hal_audio_peek(samples, SPECTRUM_WINDOW)) {
        uint32_t rate = now_playing->status.format.sample_rate;
        spectrum_analyse(samples, rate != 0 ? rate : DEFAULT_SPECTRUM_RATE, levels);
    }
    for (int band = 0; band < SPECTRUM_BANDS; band++) {
        int fallen = now_playing->bars[band] - BAR_FALL;
        int bar = levels[band] > fallen ? levels[band] : (fallen > 0 ? fallen : 0);
        now_playing->bars[band] = (uint8_t)bar;
        int peak = now_playing->peaks[band] - PEAK_FALL;
        now_playing->peaks[band] = (uint8_t)(bar > peak ? bar : (peak > 0 ? peak : 0));
    }
}

static void update(void *context, uint32_t now_ms)
{
    NowPlayingScreen *now_playing = context;
    refresh(now_playing, now_ms);
    bool due = now_ms - now_playing->spectrum_ms >= SPECTRUM_PERIOD_MS;
    if (now_playing_shows_visualiser(now_playing) && now_playing->bars_shown && due) {
        now_playing->bars_shown = false;
        now_playing->spectrum_ms = now_ms;
        follow_spectrum(now_playing);
    }
    if (now_playing->config.covers != NULL && now_playing->status.has_track) {
        cover_cache_load_full(now_playing->config.covers, now_playing->album_index);
    }
}

static CoverState cover_state(const NowPlayingScreen *now_playing, Image *image)
{
    const CoverCache *covers = now_playing->config.covers;
    if (covers == NULL || !now_playing->has_text) {
        return COVER_MISSING;
    }
    return cover_cache_full(covers, now_playing->album_index, image);
}

static bool current_cover(const NowPlayingScreen *now_playing, Image *image)
{
    return cover_state(now_playing, image) == COVER_LOADED;
}

static Layout layout_of(const NowPlayingScreen *now_playing)
{
    const Theme *theme = now_playing->config.theme;
    if (!theme_is_portrait(theme)) {
        return (Layout){
            .cover_left = theme->metrics.screen_width - theme->metrics.padding - COVER_SIDE,
            .cover_top = COVER_TOP,
            .cover_size = COVER_SIDE,
            .title_top = TITLE_TOP,
            .format_top = FORMAT_TOP,
            .detail_top = DETAIL_TOP,
            .modes_top = MODES_TOP,
            .progress_top = PROGRESS_TOP,
            .times_top = TIMES_TOP,
            .centered = false,
        };
    }
    Image ignored;
    int cover_top = theme->metrics.header_height + PORTRAIT_COVER_GAP;
    int title_top = cover_top + COVER_FULL_SIZE + PORTRAIT_TEXT_GAP;
    if (!current_cover(now_playing, &ignored) && !now_playing_shows_visualiser(now_playing)) {
        title_top = cover_top + (COVER_FULL_SIZE + PORTRAIT_TEXT_GAP) / 2;
    }
    int times_top = theme->metrics.screen_height - SMALL_LINE_HEIGHT - PORTRAIT_BOTTOM_MARGIN;
    int progress_top = times_top - PORTRAIT_TIMES_GAP - PROGRESS_HEIGHT;
    int modes_top = progress_top - PORTRAIT_PROGRESS_GAP - SMALL_LINE_HEIGHT;
    return (Layout){
        .cover_left = (theme->metrics.screen_width - COVER_FULL_SIZE) / 2,
        .cover_top = cover_top,
        .cover_size = COVER_FULL_SIZE,
        .title_top = title_top,
        .format_top = title_top + 3 * TEXT_LINE_HEIGHT + PORTRAIT_FORMAT_GAP,
        .detail_top = modes_top - SMALL_LINE_HEIGHT,
        .modes_top = modes_top,
        .progress_top = progress_top,
        .times_top = times_top,
        .centered = true,
    };
}

static int text_right(const NowPlayingScreen *now_playing)
{
    const Theme *theme = now_playing->config.theme;
    int right = theme->metrics.screen_width - theme->metrics.padding;
    if (theme_is_portrait(theme) || now_playing_shows_visualiser(now_playing)) {
        return right;
    }
    return right - COVER_SIDE - COVER_GAP;
}

static Label centered_if(bool centered, const Font *font, Label label)
{
    int width = text_width(font, label.text);
    if (centered && width < label.area.width) {
        label.area.x += (label.area.width - width) / 2;
        label.area.width = width;
    }
    return label;
}

static Rect column_area(const NowPlayingScreen *now_playing, int top, int height)
{
    const Theme *theme = now_playing->config.theme;
    int left = theme->metrics.padding;
    return (Rect){left, top, text_right(now_playing) - left, height};
}

static bool in_note(int x, int y)
{
    int dx = x - NOTE_HEAD_X;
    int dy = y - NOTE_HEAD_Y;
    int64_t along = NOTE_TILT_COS * dx - NOTE_TILT_SIN * dy;
    int64_t across = NOTE_TILT_SIN * dx + NOTE_TILT_COS * dy;
    int64_t wide = NOTE_TILT_SCALE * NOTE_HEAD_RX;
    int64_t tall = NOTE_TILT_SCALE * NOTE_HEAD_RY;
    if (along * along * tall * tall + across * across * wide * wide <= wide * wide * tall * tall) {
        return true;
    }
    bool stem = x >= NOTE_STEM_LEFT && x < NOTE_STEM_RIGHT && y >= NOTE_TOP && y <= NOTE_HEAD_Y;
    int out = x - NOTE_STEM_RIGHT;
    bool flag = out >= 0 && out < NOTE_FLAG_LENGTH && y >= NOTE_TOP + out * 6 / 10 &&
                y <= NOTE_TOP + NOTE_FLAG_DEPTH + out * 12 / 10;
    return stem || flag;
}

static void draw_placeholder(const Theme *theme, Canvas *canvas, Layout layout)
{
    int size = layout.cover_size;
    Color white = COLOR_RGB(255, 255, 255);
    Color warm = COLOR_RGB(255, 120, 150);
    Color accent = theme->colors.value;
    Color first = color_blend(white, warm, PLACEHOLDER_WASH);
    Color last = color_blend(white, accent, PLACEHOLDER_WASH);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int u = x * NOTE_GRID / size;
            int v = y * NOTE_GRID / size;
            uint8_t across = (uint8_t)((x + y) * COLOR_ALPHA_OPAQUE / (2 * size - 2));
            uint8_t down = (uint8_t)(v * COLOR_ALPHA_OPAQUE / NOTE_GRID);
            Color color =
                in_note(u, v) ? color_blend(warm, accent, down) : color_blend(first, last, across);
            canvas_blend_pixel(canvas, (Point){layout.cover_left + x, layout.cover_top + y}, color,
                               COLOR_ALPHA_OPAQUE);
        }
    }
}

static void draw_cover(const NowPlayingScreen *now_playing, Canvas *canvas)
{
    Image cover;
    CoverState state = cover_state(now_playing, &cover);
    Layout layout = layout_of(now_playing);
    if (state == COVER_MISSING) {
        draw_placeholder(now_playing->config.theme, canvas, layout);
        return;
    }
    if (state != COVER_LOADED) {
        return;
    }
    int size = layout.cover_size;
    image_draw_quad(
        canvas, cover,
        (Quad){layout.cover_left, size, layout.cover_top, size, layout.cover_top, size});
}

static Rect line_area(const Theme *theme, int top, int height)
{
    int padding = theme->metrics.padding;
    return (Rect){padding, top, theme->metrics.screen_width - 2 * padding, height};
}

static void draw_text_line(const NowPlayingScreen *now_playing, Canvas *canvas, Label label,
                           TextStyle style)
{
    int width = text_width(style.font, label.text);
    if (width <= label.area.width) {
        label_draw(canvas, style, centered_if(layout_of(now_playing).centered, style.font, label));
        return;
    }
    MarqueeTiming timing = now_playing->config.theme->marquee;
    uint32_t elapsed = now_playing->now_ms - now_playing->text_changed_ms;
    int offset = marquee_offset(timing, width, label.area.width, elapsed);
    label_draw_scrolling(canvas, style, label, (Marquee){.offset = offset, .gap = timing.gap_px});
}

static void draw_track_text(const NowPlayingScreen *now_playing, Canvas *canvas)
{
    const Theme *theme = now_playing->config.theme;
    TextStyle title = {.font = theme->fonts.title, .color = theme->colors.text};
    TextStyle artist = {.font = theme->fonts.body, .color = theme->colors.text_secondary};
    TextStyle album = {.font = theme->fonts.body, .color = theme->colors.text_secondary};
    int top = layout_of(now_playing).title_top;
    Rect title_area = column_area(now_playing, top, TEXT_LINE_HEIGHT);
    if (now_playing->track_number > 0 && !layout_of(now_playing).centered) {
        char number[RATE_CAPACITY];
        StringBuilder digits = string_builder_make(number, sizeof number);
        string_builder_append_unsigned(&digits, now_playing->track_number);
        TextStyle muted = {.font = title.font, .color = theme->colors.text_secondary};
        int width = text_width(muted.font, number) + TRACK_NUMBER_GAP;
        label_draw(canvas, muted, (Label){.area = title_area, .text = number});
        title_area.x += width;
        title_area.width -= width;
    }
    draw_text_line(now_playing, canvas, (Label){title_area, now_playing->title}, title);
    draw_text_line(now_playing, canvas,
                   (Label){column_area(now_playing, top + ARTIST_TOP - TITLE_TOP, TEXT_LINE_HEIGHT),
                           now_playing->artist},
                   artist);
    bool bars_below = now_playing_shows_visualiser(now_playing) && !theme_is_portrait(theme);
    if (!bars_below) {
        draw_text_line(
            now_playing, canvas,
            (Label){column_area(now_playing, top + ALBUM_TOP - TITLE_TOP, TEXT_LINE_HEIGHT),
                    now_playing->album},
            album);
    }
}

static Rect bars_area(const NowPlayingScreen *now_playing)
{
    const Theme *theme = now_playing->config.theme;
    if (theme_is_portrait(theme)) {
        Layout layout = layout_of(now_playing);
        return (Rect){layout.cover_left, layout.cover_top, layout.cover_size, layout.cover_size};
    }
    int padding = theme->metrics.padding;
    return (Rect){padding, BARS_TOP, theme->metrics.screen_width - 2 * padding, BARS_HEIGHT};
}

static void draw_bars(const NowPlayingScreen *now_playing, Canvas *canvas)
{
    const ThemeColors *colors = &now_playing->config.theme->colors;
    Rect area = bars_area(now_playing);
    int pitch = area.width / SPECTRUM_BANDS;
    int left = area.x + (area.width - pitch * SPECTRUM_BANDS) / 2;
    int bottom = area.y + area.height;
    canvas_fill_rect(canvas, (Rect){area.x, bottom, area.width, 1}, colors->text_tertiary);
    for (int band = 0; band < SPECTRUM_BANDS; band++) {
        int x = left + band * pitch;
        int height = now_playing->bars[band] * area.height / (SPECTRUM_TOP - 1);
        canvas_fill_rect(canvas, (Rect){x, bottom - height, pitch - BAR_GAP, height},
                         colors->selection_background);
        int peak = now_playing->peaks[band] * area.height / (SPECTRUM_TOP - 1);
        if (peak > 0) {
            int top = bottom - peak - PEAK_HEIGHT;
            canvas_fill_rect(canvas,
                             (Rect){x, top > area.y ? top : area.y, pitch - BAR_GAP, PEAK_HEIGHT},
                             colors->text);
        }
    }
}

static uint32_t shown_position(const NowPlayingScreen *now_playing)
{
    return now_playing->scrubbing ? now_playing->scrub_position_ms
                                  : now_playing->status.position_ms;
}

typedef struct TimeTexts {
    char left[TIME_CAPACITY];
    char right[TIME_CAPACITY];
} TimeTexts;

static TimeTexts time_texts(const NowPlayingScreen *now_playing)
{
    TimeTexts texts = {.right = "-"};
    uint32_t position_ms = shown_position(now_playing);
    uint32_t duration_ms = now_playing->status.duration_ms;
    uint32_t remaining_ms = duration_ms > position_ms ? duration_ms - position_ms : 0;
    if (showing(now_playing, NOW_PLAYING_FEEDBACK_VOLUME)) {
        StringBuilder label = string_builder_make(texts.left, sizeof texts.left);
        string_builder_append(&label, i18n_text(STR_MENU_VOLUME));
        StringBuilder level = string_builder_make(texts.right, sizeof texts.right);
        string_builder_append_unsigned(&level, now_playing->status.volume);
        return texts;
    }
    format_duration(position_ms, texts.left, sizeof texts.left);
    format_duration(remaining_ms, texts.right + 1, sizeof texts.right - 1);
    return texts;
}

static int time_room(const Font *font, const char *text, const char *narrowest)
{
    int width = text_width(font, text);
    int least = text_width(font, narrowest);
    return (width > least ? width : least) + TIMES_INLINE_GAP;
}

static void draw_progress(const NowPlayingScreen *now_playing, Canvas *canvas)
{
    const Theme *theme = now_playing->config.theme;
    Rect bar = line_area(theme, layout_of(now_playing).progress_top, PROGRESS_HEIGHT);
    if (!theme_is_portrait(theme)) {
        TimeTexts texts = time_texts(now_playing);
        int left = time_room(theme->fonts.small, texts.left, "00:00");
        int right = time_room(theme->fonts.small, texts.right, "-00:00");
        bar.x += left;
        bar.width -= left + right;
    }
    bool volume = showing(now_playing, NOW_PLAYING_FEEDBACK_VOLUME);
    int filled = volume ? now_playing_volume_width(now_playing->status.volume, bar.width)
                        : now_playing_progress_width(shown_position(now_playing),
                                                     now_playing->status.duration_ms, bar.width);
    canvas_fill_rect(canvas, bar, theme->colors.text_tertiary);
    canvas_fill_rect(canvas, (Rect){bar.x, bar.y, filled, bar.height},
                     theme->colors.selection_background);
    if (!volume) {
        canvas_fill_rect(canvas,
                         (Rect){bar.x + filled - MARKER_WIDTH / 2, bar.y - MARKER_OVERHANG,
                                MARKER_WIDTH, bar.height + 2 * MARKER_OVERHANG},
                         theme->colors.text);
    }
}

static void draw_right_aligned(Canvas *canvas, TextStyle style, Rect area, const char *text)
{
    int width = text_width(style.font, text);
    Rect right = {area.x + area.width - width, area.y, width, area.height};
    label_draw(canvas, style, (Label){.area = right, .text = text});
}

static void draw_times(const NowPlayingScreen *now_playing, Canvas *canvas)
{
    const Theme *theme = now_playing->config.theme;
    TimeTexts texts = time_texts(now_playing);
    Rect area = line_area(theme, layout_of(now_playing).times_top, SMALL_LINE_HEIGHT);
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.text};
    label_draw(canvas, style, (Label){.area = area, .text = texts.left});
    draw_right_aligned(canvas, style, area, texts.right);
}

static void modes_text(const PlayerStatus *status, char *buffer, size_t capacity)
{
    StringBuilder builder = string_builder_make(buffer, capacity);
    if (status->shuffle != SHUFFLE_OFF) {
        string_builder_append(&builder, i18n_text(SHUFFLE_TEXT[status->shuffle - 1]));
    }
    if (status->shuffle != SHUFFLE_OFF && status->repeat != REPEAT_OFF) {
        string_builder_append(&builder, SEPARATOR);
    }
    if (status->repeat != REPEAT_OFF) {
        string_builder_append(&builder, i18n_text(REPEAT_TEXT[status->repeat - 1]));
    }
}

static void draw_format(const NowPlayingScreen *now_playing, Canvas *canvas)
{
    const Theme *theme = now_playing->config.theme;
    HalAudioFormat format = now_playing->status.format;
    const char *codec = now_playing_codec_name(format.codec);
    if (codec[0] == '\0') {
        return;
    }
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.text_secondary};
    Rect row = column_area(now_playing, layout_of(now_playing).format_top, SMALL_LINE_HEIGHT);
    int codec_width = text_width(style.font, codec) + 2 * CODEC_PADDING;
    char stream[STATUS_CAPACITY];
    now_playing_stream_text(format, stream, sizeof stream);
    int total = codec_width + CODEC_GAP + text_width(style.font, stream);
    if (layout_of(now_playing).centered && total < row.width) {
        row.x += (row.width - total) / 2;
        row.width = total;
    }
    Rect badge = {row.x, row.y, codec_width, row.height};
    canvas_fill_rect(canvas, badge, theme->colors.text_secondary);
    Rect codec_text = label_centered_area(style.font, badge, codec);
    TextStyle badge_style = {.font = style.font, .color = theme->colors.background};
    label_draw(canvas, badge_style, (Label){.area = codec_text, .text = codec});
    int stream_left = badge.x + badge.width + CODEC_GAP;
    Rect stream_area = {stream_left, row.y, row.x + row.width - stream_left, row.height};
    label_draw(canvas, style, (Label){.area = stream_area, .text = stream});
}

static void draw_details(const NowPlayingScreen *now_playing, Canvas *canvas)
{
    const Theme *theme = now_playing->config.theme;
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.text_secondary};
    Layout layout = layout_of(now_playing);
    char detail[STATUS_CAPACITY];
    now_playing_detail_text(&now_playing->status, detail, sizeof detail);
    label_draw(canvas, style,
               centered_if(layout.centered, style.font,
                           (Label){column_area(now_playing, layout.detail_top, SMALL_LINE_HEIGHT),
                                   detail}));
    char modes[STATUS_CAPACITY];
    modes_text(&now_playing->status, modes, sizeof modes);
    if (now_playing->scrubbing) {
        StringBuilder seeking = string_builder_make(modes, sizeof modes);
        string_builder_append(&seeking, i18n_text(STR_MENU_SEEKING_HINT));
    }
    Rect modes_area = column_area(now_playing, layout.modes_top, SMALL_LINE_HEIGHT);
    if (layout.centered) {
        label_draw(canvas, style, centered_if(true, style.font, (Label){modes_area, modes}));
    } else {
        style.color = theme->colors.value;
        draw_right_aligned(canvas, style, modes_area, modes);
    }
}

static void draw_badge_icon(Canvas *canvas, NowPlayingFeedback feedback, Rect area, Color color)
{
    switch (feedback) {
    case NOW_PLAYING_FEEDBACK_NEXT:
        icon_draw_next(canvas, area, color);
        return;
    case NOW_PLAYING_FEEDBACK_PREVIOUS:
        icon_draw_previous(canvas, area, color);
        return;
    case NOW_PLAYING_FEEDBACK_PAUSE:
        icon_draw_pause(canvas, area, color);
        return;
    case NOW_PLAYING_FEEDBACK_PLAY:
        icon_draw_play(canvas, area, color);
        return;
    default:
        return;
    }
}

static void draw_badge(const NowPlayingScreen *now_playing, Canvas *canvas)
{
    Image cover;
    NowPlayingFeedback feedback = now_playing->feedback;
    if (feedback == NOW_PLAYING_FEEDBACK_VOLUME || !showing(now_playing, feedback) ||
        !current_cover(now_playing, &cover)) {
        return;
    }
    const Theme *theme = now_playing->config.theme;
    Layout layout = layout_of(now_playing);
    int center_x = layout.cover_left + layout.cover_size / 2;
    int center_y = layout.cover_top + layout.cover_size / 2;
    Rect badge = {center_x - BADGE_SIZE / 2, center_y - BADGE_SIZE / 2, BADGE_SIZE, BADGE_SIZE};
    Rect icon = {center_x - BADGE_ICON_SIZE / 2, center_y - BADGE_ICON_SIZE / 2, BADGE_ICON_SIZE,
                 BADGE_ICON_SIZE};
    canvas_fill_rect(canvas, badge, theme->colors.background);
    draw_badge_icon(canvas, feedback, icon, theme->colors.text);
}

static void draw_nothing_playing(const Theme *theme, Canvas *canvas)
{
    TextStyle style = {.font = theme->fonts.body, .color = theme->colors.text_secondary};
    Rect content = theme_content_area(theme);
    const char *message = i18n_text(STR_MENU_NOTHING_PLAYING);
    Rect area = label_centered_area(style.font, content, message);
    label_draw(canvas, style, (Label){.area = area, .text = message});
}

static void draw(void *context, Canvas *canvas)
{
    NowPlayingScreen *now_playing = context;
    const Theme *theme = now_playing->config.theme;
    canvas_fill_rect(canvas, theme_content_area(theme), theme->colors.background);
    header_draw(canvas, theme, header_text(now_playing));
    if (!now_playing->status.has_track) {
        draw_nothing_playing(theme, canvas);
        return;
    }
    bool visualiser = now_playing_shows_visualiser(now_playing);
    if (visualiser) {
        now_playing->bars_shown = true;
        draw_bars(now_playing, canvas);
    } else {
        draw_cover(now_playing, canvas);
        draw_badge(now_playing, canvas);
    }
    draw_track_text(now_playing, canvas);
    draw_progress(now_playing, canvas);
    if (!visualiser || theme_is_portrait(theme)) {
        draw_format(now_playing, canvas);
        draw_details(now_playing, canvas);
    }
    draw_times(now_playing, canvas);
}

static const SoftKeys PLAYING_KEYS = {{
    [SOFT_KEY_VOLUME_DOWN] = {STR_KEY_VOLUME_DOWN, STR_KEY_HOLD_PREVIOUS},
    [SOFT_KEY_VOLUME_UP] = {STR_KEY_VOLUME_UP, STR_KEY_HOLD_NEXT},
    [SOFT_KEY_PLAY] = {STR_KEY_PAUSE, STR_KEY_HOLD_SEEK},
    [SOFT_KEY_MENU] = {STR_KEY_UP_NEXT, STR_KEY_HOLD_MORE},
    [SOFT_KEY_BACK] = {STR_KEY_BACK, STR_KEY_HOLD_HOME},
}};

static const SoftKeys PAUSED_KEYS = {{
    [SOFT_KEY_VOLUME_DOWN] = {STR_KEY_VOLUME_DOWN, STR_KEY_HOLD_PREVIOUS},
    [SOFT_KEY_VOLUME_UP] = {STR_KEY_VOLUME_UP, STR_KEY_HOLD_NEXT},
    [SOFT_KEY_PLAY] = {STR_KEY_PLAY, STR_KEY_HOLD_SEEK},
    [SOFT_KEY_MENU] = {STR_KEY_UP_NEXT, STR_KEY_HOLD_MORE},
    [SOFT_KEY_BACK] = {STR_KEY_BACK, STR_KEY_HOLD_HOME},
}};

static const SoftKeys SEEKING_KEYS = {{
    [SOFT_KEY_VOLUME_DOWN] = {STR_KEY_SEEK_BACK, STR_KEY_HOLD_FAST},
    [SOFT_KEY_VOLUME_UP] = {STR_KEY_SEEK_FORWARD, STR_KEY_HOLD_FAST},
    [SOFT_KEY_PLAY] = {STR_KEY_JUMP, STRING_COUNT},
    [SOFT_KEY_MENU] = {STRING_COUNT, STRING_COUNT},
    [SOFT_KEY_BACK] = {STR_KEY_CANCEL, STR_KEY_HOLD_HOME},
}};

static const SoftKeys *soft_keys(void *context)
{
    const NowPlayingScreen *now_playing = context;
    if (now_playing->scrubbing) {
        return &SEEKING_KEYS;
    }
    return now_playing->status.state == PLAYER_PLAYING ? &PLAYING_KEYS : &PAUSED_KEYS;
}

Screen *now_playing_screen_init(NowPlayingScreen *now_playing, NowPlayingConfig config)
{
    now_playing->config = config;
    now_playing->has_text = false;
    now_playing->scrubbing = false;
    now_playing->scrub_position_ms = 0;
    now_playing->feedback = NOW_PLAYING_FEEDBACK_NONE;
    now_playing->feedback_started_ms = 0;
    now_playing->status = (PlayerStatus){.state = PLAYER_IDLE};
    now_playing->screen = (Screen){
        .title = i18n_text(STR_MENU_NOW_PLAYING),
        .context = now_playing,
        .hold_volume_keys = true,
        .enter = enter,
        .handle_key = handle_key,
        .update = update,
        .draw = draw,
        .soft_keys = soft_keys,
    };
    return &now_playing->screen;
}
