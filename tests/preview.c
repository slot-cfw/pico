#include "art.h"

typedef struct
{
    uint16_t *pixels;
    image_t image;
} held_t;

static const char *root;
static const char *out;
static uint16_t top_pixels[SCREEN_W * SCREEN_H];
static uint16_t bottom_pixels[SCREEN_W * SCREEN_H];
static canvas_t top = { top_pixels, SCREEN_W, SCREEN_H };
static canvas_t bottom = { bottom_pixels, SCREEN_W, SCREEN_H };

static const image_t *card_face(void *context, const game_t *game, face_size_t size)
{
    static held_t held[8];
    static int next;
    (void)context;
    held_t *slot = &held[next++ % 8];
    free(slot->pixels);
    slot->pixels = face_load(root, game, size, &slot->image);
    if (!slot->pixels)
    {
        image_t plain;
        banner_t banner;
        CHECK(face_parse(art_data[game->system], art_size[game->system], size, &plain));
        banner_read(game->path, &banner);
        slot->pixels = face_plain(&plain, size == FACE_LARGE ? &art_large : &art_small, game, game->system == SYSTEM_NDS ? &banner : NULL, &slot->image);
    }
    return &slot->image;
}

static const theme_t theme = { &art_small, &art_large, card_face, NULL };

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
    draw_carousel_top(&top, &theme, carousel, &status);
    draw_carousel_bottom(&bottom, &theme, carousel);
    save(name);
}

int main(int argc, char **argv)
{
    CHECK(argc == 3);
    root = argv[1];
    out = argv[2];
    art_open();
    library_t library;
    carousel_t carousel;
    CHECK(library_scan(&library, root));
    carousel_init(&carousel, &library, NULL);
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        if (library.size[system] == 0)
            continue;
        carousel.system = system;
        carousel.at[system] = library.size[system] > 1;
        draw(&carousel, system_folder(system));
        carousel_start_motion(&carousel, MOTION_INSERT);
        for (int i = 0; i < 7; i++)
            carousel_step(&carousel);
        char name[32];
        snprintf(name, sizeof(name), "%s-insert", system_folder(system));
        draw(&carousel, name);
        carousel.motion = MOTION_NONE;
        input_t right = { .right = true };
        carousel_input(&carousel, &right);
        carousel_step(&carousel);
        carousel_step(&carousel);
        snprintf(name, sizeof(name), "%s-slide", system_folder(system));
        draw(&carousel, name);
        carousel.slide = 0;
    }
    settings_t settings = { VOLUME_MEDIUM };
    draw_settings(&bottom, &theme, &settings, ROW_VOLUME);
    save("settings");
    draw_message(&bottom, &theme, "Missing file", "_slot/GBARunner3.nds", "B Back", NULL);
    save("missing");
    library_t none = { 0 };
    carousel_init(&carousel, &none, NULL);
    draw(&carousel, "empty");
    library_free(&library);
    art_close();
    return 0;
}
