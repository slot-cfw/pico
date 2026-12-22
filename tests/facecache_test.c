#include "art.h"
#include "facecache.h"

static game_t games[40];
static library_t library;
static carousel_t carousel;
static face_cache_t cache;

static void set_up(const char *root, int count)
{
    static char stems[40][8];
    memset(&library, 0, sizeof(library));
    memset(&cache, 0, sizeof(cache));
    library.games = games;
    library.count = count;
    library.size[SYSTEM_NDS] = count;
    for (int i = 0; i < count; i++)
    {
        snprintf(stems[i], sizeof(stems[i]), "%d", i);
        games[i] = (game_t){ SYSTEM_NDS, "none.nds", stems[i], stems[i] };
    }
    carousel_init(&carousel, &library, NULL);
    cache.root = root;
    cache.fonts[FACE_SMALL] = &art_small;
    cache.fonts[FACE_LARGE] = &art_large;
    for (int system = 0; system < SYSTEM_COUNT; system++)
        for (int size = 0; size < 2; size++)
            CHECK(face_parse(art_data[system], art_size[system], size, &cache.plain[system][size]));
}

static bool is_plain(int game, face_size_t size)
{
    return face_cache_get(&cache, &games[game], size)->pixels == cache.plain[SYSTEM_NDS][size].pixels;
}

static void loads_the_middle_cart_first(void)
{
    const char *root = temp_root();
    set_up(root, 5);
    CHECK(is_plain(0, FACE_SMALL) && is_plain(0, FACE_LARGE));
    CHECK(face_cache_load_next(&cache, &carousel));
    CHECK(!is_plain(0, FACE_SMALL) && is_plain(0, FACE_LARGE));
    CHECK(face_cache_load_next(&cache, &carousel));
    CHECK(!is_plain(0, FACE_LARGE) && is_plain(1, FACE_SMALL));
    CHECK(face_cache_load_next(&cache, &carousel));
    CHECK(!is_plain(1, FACE_SMALL));
    CHECK(face_cache_load_next(&cache, &carousel));
    CHECK(!is_plain(2, FACE_SMALL));
    CHECK(!face_cache_load_next(&cache, &carousel));
    face_cache_clear(&cache);
    remove_tree(root);
}

static void a_long_scroll_keeps_what_is_on_screen(void)
{
    const char *root = temp_root();
    set_up(root, 40);
    for (int i = 0; i < 40; i++)
    {
        carousel.at[SYSTEM_NDS] = i;
        while (face_cache_load_next(&cache, &carousel))
            ;
        for (int offset = -2; offset <= 2; offset++)
            if (carousel_game(&carousel, offset))
                CHECK(!is_plain(i + offset, FACE_SMALL));
        CHECK(!is_plain(i, FACE_LARGE));
    }
    CHECK(is_plain(0, FACE_SMALL));
    face_cache_clear(&cache);
    remove_tree(root);
}

static void card_images_win_over_plain_ones(void)
{
    const char *root = temp_root();
    set_up(root, 1);
    put_bytes(root, "_slot/labels/NDS/0.slf", art_data[SYSTEM_GBA], art_size[SYSTEM_GBA]);
    CHECK(face_cache_load_next(&cache, &carousel));
    CHECK(face_cache_get(&cache, &games[0], FACE_SMALL)->w == 96);
    face_cache_clear(&cache);
    remove_tree(root);
}

static void no_games_loads_nothing(void)
{
    set_up("/nowhere", 0);
    CHECK(!face_cache_load_next(&cache, &carousel));
}

int main(void)
{
    art_open();
    loads_the_middle_cart_first();
    a_long_scroll_keeps_what_is_on_screen();
    card_images_win_over_plain_ones();
    no_games_loads_nothing();
    art_close();
    return 0;
}
