#include "facecache.h"
#include "skin.h"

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
    cache.fonts[FACE_SIDE] = &skin_tiny;
    cache.fonts[FACE_MIDDLE] = &skin_small;
    memcpy(cache.plain, skin_plain, sizeof(cache.plain));
}

static bool is_plain(int game)
{
    return face_cache_get(&cache, &games[game]) == &cache.plain[SYSTEM_NDS];
}

static void put_art(const char *root, const char *name)
{
    uint16_t header[10] = { 1, 1, 1, 1, 0, 0, 0, 0, 10, 100 };
    uint8_t data[26] = "SLA1";
    memcpy(data + 4, header, 20);
    data[25] = 0x80;
    put_bytes(root, name, data, sizeof(data));
}

static void loads_the_middle_cart_first(void)
{
    const char *root = temp_root();
    set_up(root, 5);
    int order[] = { 0, 1, 4, 2, 3 };
    for (int i = 0; i < 5; i++)
    {
        CHECK(is_plain(order[i]));
        CHECK(face_cache_load_next(&cache, &carousel));
        CHECK(!is_plain(order[i]));
    }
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
                CHECK(!is_plain((i + offset + 40) % 40));
    }
    CHECK(is_plain(20));
    face_cache_clear(&cache);
    remove_tree(root);
}

static void card_images_win_over_plain_ones(void)
{
    const char *root = temp_root();
    set_up(root, 1);
    put_bytes(root, "_slot/labels/NDS/0.slf", skin_data[9], skin_size[9]);
    CHECK(face_cache_load_next(&cache, &carousel));
    CHECK(face_cache_get(&cache, &games[0])->image[FACE_MIDDLE].w == 144);
    face_cache_clear(&cache);
    remove_tree(root);
}

static void art_waits_for_the_shelf_to_rest(void)
{
    const char *root = temp_root();
    set_up(root, 3);
    put_art(root, "_slot/art/NDS/0.sla");
    put_art(root, "_slot/art/NDS/2.sla");
    CHECK(!face_cache_art(&cache, &games[0]));
    carousel.slide = 10;
    CHECK(!art_cache_load(&cache, &carousel));
    carousel.slide = 0;
    CHECK(art_cache_load(&cache, &carousel));
    CHECK(face_cache_art(&cache, &games[0]) && !face_cache_art(&cache, &games[1]));
    CHECK(!art_cache_load(&cache, &carousel));
    carousel.at[SYSTEM_NDS] = 1;
    CHECK(art_cache_load(&cache, &carousel));
    CHECK(!face_cache_art(&cache, &games[1]) && !face_cache_art(&cache, &games[0]));
    CHECK(!art_cache_load(&cache, &carousel));
    carousel.at[SYSTEM_NDS] = 2;
    CHECK(art_cache_load(&cache, &carousel) && face_cache_art(&cache, &games[2]));
    face_cache_clear(&cache);
    remove_tree(root);
}

static void no_games_loads_nothing(void)
{
    set_up("/nowhere", 0);
    CHECK(!face_cache_load_next(&cache, &carousel) && !art_cache_load(&cache, &carousel));
}

int main(void)
{
    skin_open();
    loads_the_middle_cart_first();
    a_long_scroll_keeps_what_is_on_screen();
    card_images_win_over_plain_ones();
    art_waits_for_the_shelf_to_rest();
    no_games_loads_nothing();
    skin_close();
    return 0;
}
