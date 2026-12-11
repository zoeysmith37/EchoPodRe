#include "favorites_store.h"

#include "core/i18n.h"
#include "hal/storage.h"

const char FAVORITES_STORE_PATH[] = "/.echo/favorites.bin";
const char RECENT_STORE_PATH[] = "/.echo/recent.bin";

static bool read_favorites(const char *path, uint8_t *bytes, uint32_t *length)
{
    HalFile file;
    if (!hal_file_open(&file, path)) {
        return false;
    }
    *length = file.size < FAVORITES_FILE_CAPACITY ? file.size : FAVORITES_FILE_CAPACITY;
    bool read = hal_file_read(file, 0, bytes, *length);
    hal_file_close(&file);
    return read;
}

void favorites_store_load(FavoritesStore *store, const Library *library)
{
    favorites_store_load_from(store, library, FAVORITES_STORE_PATH);
}

void favorites_store_load_from(FavoritesStore *store, const Library *library, const char *path)
{
    uint8_t bytes[FAVORITES_FILE_CAPACITY];
    uint32_t length = 0;
    store->library = library;
    store->revision++;
    if (!read_favorites(path, bytes, &length) ||
        !favorites_decode(bytes, length, &store->favorites)) {
        favorites_clear(&store->favorites);
    }
}

bool favorites_store_contains_album(const FavoritesStore *store, uint16_t album)
{
    if (store->favorites.count == 0) {
        return false;
    }
    return favorites_contains(&store->favorites, library_album_key(store->library, album));
}

static bool save(const FavoritesStore *store, const char *path)
{
    uint8_t bytes[FAVORITES_FILE_CAPACITY];
    uint32_t length = favorites_encode(&store->favorites, bytes);
    return hal_file_write(path, bytes, length);
}

FavoriteResult favorites_store_toggle_album(FavoritesStore *store, uint16_t album)
{
    uint32_t key = library_album_key(store->library, album);
    bool present = favorites_contains(&store->favorites, key);
    if (!present && store->favorites.count == FAVORITES_CAPACITY) {
        return (FavoriteResult){.change = FAVORITE_FULL, .saved = true};
    }
    favorites_toggle(&store->favorites, key);
    store->revision++;
    FavoriteChange change = present ? FAVORITE_REMOVED : FAVORITE_ADDED;
    return (FavoriteResult){.change = change, .saved = save(store, FAVORITES_STORE_PATH)};
}

void favorites_store_note_recent(FavoritesStore *store, uint16_t album)
{
    uint32_t key = library_album_key(store->library, album);
    if (store->favorites.count > 0 && store->favorites.keys[0] == key) {
        return;
    }
    favorites_put_first(&store->favorites, key, RECENT_CAPACITY);
    store->revision++;
    (void)save(store, RECENT_STORE_PATH);
}

const char *favorites_store_message(FavoriteResult result)
{
    if (!result.saved) {
        return i18n_text(STR_MENU_FAVORITES_SAVE_FAILED);
    }
    switch (result.change) {
    case FAVORITE_ADDED:
        return i18n_text(STR_MENU_FAVORITES_ADDED);
    case FAVORITE_REMOVED:
        return i18n_text(STR_MENU_FAVORITES_REMOVED);
    case FAVORITE_FULL:
        return i18n_text(STR_MENU_FAVORITES_FULL);
    }
    return "";
}
