#include "facecache.h"
#include "menu.h"
#include "motion.h"
#include "skin.h"

static const char *out;
static uint16_t top_pixels[SCREEN_W * SCREEN_H];
static uint16_t bottom_pixels[SCREEN_W * SCREEN_H];
static canvas_t top = { top_pixels, SCREEN_W, SCREEN_H };
static canvas_t bottom = { bottom_pixels, SCREEN_W, SCREEN_H };
static face_cache_t cache;
static theme_t theme;

static void save(const char *name)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.bmp", out, name);
    FILE *file = fopen(path, "wb");
    CHECK(file);
    int height = SCREEN_H * 2 + 8;
    uint32_t size = SCREEN_W * height * 3;
    uint32_t header[13] = { size + 54, 0, 54, 40, SCREEN_W, height, 1 | 24 << 16, 0, size, 2835, 2835, 0, 0 };
    fwrite("BM", 1, 2, file);
    fwrite(header, 4, 13, file);
    for (int y = height - 1; y >= 0; y--)
        for (int x = 0; x < SCREEN_W; x++)
        {
            uint16_t pixel = y < SCREEN_H ? top_pixels[y * SCREEN_W + x] : y >= SCREEN_H + 8 ? bottom_pixels[(y - SCREEN_H - 8) * SCREEN_W + x] : 0;
            uint8_t color[3] = { (pixel >> 10 & 31) * 255 / 31, (pixel >> 5 & 31) * 255 / 31, (pixel & 31) * 255 / 31 };
            fwrite(color, 1, 3, file);
        }
    fclose(file);
}

static void draw(const carousel_t *carousel, const char *name)
{
    status_t status = { 14, 5, 15, false };
    while (face_cache_load_next(&cache, carousel) || art_cache_load(&cache, carousel))
        ;
    draw_carousel_top(&top, &theme, carousel, &status);
    draw_carousel_bottom(&bottom, &theme, carousel, &status);
    save(name);
}

static void film(carousel_t *carousel, motion_t motion, const char *name)
{
    carousel_start_motion(carousel, motion);
    int part = motion_frames(motion, carousel->system) / 9;
    for (int i = 0; i < 9; i++)
    {
        char title[64];
        snprintf(title, sizeof(title), "%s-%s-%d", system_folder(carousel->system), name, i);
        draw(carousel, title);
        carousel_step(carousel, part);
    }
    carousel->motion = MOTION_NONE;
}

static void draw_menus(const game_t *game)
{
    static uint16_t strip[SCREEN_W * STRIP_H];
    static uint16_t picture[MENU_PICTURE_W * MENU_PICTURE_H];
    size_t size;
    font_t tiny, small;
    void *data[] = { file_read("build/menu/menu_tiny.bin", &size), NULL, NULL };
    CHECK(font_open(&tiny, data[0], size));
    data[1] = file_read("build/menu/menu_small.bin", &size);
    CHECK(font_open(&small, data[1], size));
    data[2] = file_read("build/menu/menu_wood.bin", &size);
    menu_skin_t skin = { &tiny, &small, data[2], strip };
    for (int i = 0; i < MENU_PICTURE_W * MENU_PICTURE_H; i++)
        picture[i] = i / MENU_PICTURE_W / 2 << 5 | 12;
    draw_strip(strip, &theme, game);
    menu_t menu;
    menu_open(&menu, true, true, true);
    menu.status = (status_t){ 14, 5, 15, false };
    menu.slots[0] = (menu_slot_t){ true, true, 26, 12, 21, 14, 5, picture };
    menu.row = 1;
    menu.asking = MENU_LOAD;
    for (int page = PAGE_ROWS; page <= PAGE_ASK; page++)
    {
        char name[32];
        snprintf(name, sizeof(name), "menu-%s-%d", system_folder(game->system), page);
        menu.page = page;
        draw_menu(&bottom, &skin, &menu, NULL);
        save(name);
    }
    draw_progress(&bottom, &skin, "SAVING", 40);
    save("menu-saving");
    for (int i = 0; i < 3; i++)
        free(data[i]);
}

int main(int argc, char **argv)
{
    CHECK(argc == 3);
    out = argv[2];
    theme = skin_open();
    theme.face = face_cache_get;
    theme.art = face_cache_art;
    theme.context = &cache;
    cache.root = argv[1];
    cache.fonts[FACE_SIDE] = &skin_tiny;
    cache.fonts[FACE_MIDDLE] = &skin_small;
    memcpy(cache.plain, skin_plain, sizeof(cache.plain));
    library_t library;
    carousel_t carousel;
    CHECK(library_scan(&library, argv[1]));
    carousel_init(&carousel, &library, NULL);
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        carousel.system = system;
        for (int i = 0; i < library.size[system]; i++)
        {
            char name[32];
            snprintf(name, sizeof(name), "%s-%02d", system_folder(system), i);
            carousel.at[system] = i;
            draw(&carousel, name);
        }
        if (library.size[system] > 0)
            draw_menus(carousel_game(&carousel, 0));
        if (library.size[system] < 3)
            continue;
        carousel.at[system] = 1;
        film(&carousel, MOTION_INSERT, "insert");
        film(&carousel, MOTION_EJECT, "eject");
        carousel.slide = CART_UNIT / 2;
        draw(&carousel, system_folder(system));
        carousel.slide = 0;
    }
    settings_t settings = { .volume = VOLUME_MEDIUM, .confirm_load = true };
    draw_settings(&bottom, &theme, &settings, ROW_VOLUME);
    save("settings");
    draw_settings(&bottom, &theme, &settings, ROW_PICO_LAUNCHER);
    save("settings-open");
    draw_message(&bottom, &theme, "NO EJECT", "This game cannot be ejected. To leave it, turn the console off.", "B BACK", "A PLAY");
    save("message");
    library_t none = { 0 };
    carousel_init(&carousel, &none, NULL);
    draw(&carousel, "empty");
    face_cache_clear(&cache);
    library_free(&library);
    skin_close();
    return 0;
}
