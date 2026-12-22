#include "canvas.h"
#include "check.h"
#include "face.h"

#define GUARD 512
#define WHITE COLOR(255, 255, 255)
#define BLACK COLOR(0, 0, 0)

static uint16_t memory[GUARD * 2 + SCREEN_W * SCREEN_H];
static canvas_t screen = { memory + GUARD, SCREEN_W, SCREEN_H };
static font_t small;
static font_t large;

static void *read_all(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    CHECK(file);
    fseek(file, 0, SEEK_END);
    *size = ftell(file);
    rewind(file);
    void *data = malloc(*size);
    CHECK(fread(data, 1, *size, file) == *size);
    fclose(file);
    return data;
}

static void start_screen(void)
{
    for (int i = 0; i < GUARD; i++)
        memory[i] = memory[GUARD + SCREEN_W * SCREEN_H + i] = 0x1234;
    canvas_clear(&screen, BLACK);
}

static void guards_hold(void)
{
    for (int i = 0; i < GUARD; i++)
        CHECK(memory[i] == 0x1234 && memory[GUARD + SCREEN_W * SCREEN_H + i] == 0x1234);
}

static bool inked(int x0, int y0, int x1, int y1)
{
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            if (screen.pixels[y * SCREEN_W + x] != BLACK)
                return true;
    return false;
}

static void images_clip_on_every_edge(void)
{
    static uint16_t pixels[96 * 57];
    for (int i = 0; i < 96 * 57; i++)
        pixels[i] = WHITE;
    image_t image = { .w = 96, .h = 57, .pixels = pixels };
    start_screen();
    canvas_image(&screen, &image, -50, -20, false);
    CHECK(screen.pixels[36 * SCREEN_W + 45] == WHITE);
    CHECK(!inked(46, 0, 256, 192) && !inked(0, 37, 256, 192));
    canvas_image(&screen, &image, 220, 170, false);
    CHECK(screen.pixels[191 * SCREEN_W + 255] == WHITE);
    CHECK(!inked(46, 0, 256, 170));
    canvas_image(&screen, &image, 300, 300, false);
    canvas_image(&screen, &image, -300, -300, true);
    canvas_rect(&screen, -5, -5, 10, 10, WHITE);
    canvas_rect(&screen, 250, 190, 100, 100, WHITE);
    guards_hold();
}

static void see_through_pixels_are_skipped(void)
{
    uint16_t pixels[] = { 0x7fff, WHITE };
    image_t image = { .w = 2, .h = 1, .pixels = pixels };
    start_screen();
    canvas_image(&screen, &image, 10, 10, false);
    CHECK(screen.pixels[10 * SCREEN_W + 10] == BLACK);
    CHECK(screen.pixels[10 * SCREEN_W + 11] == WHITE);
}

static void dimmed_halves_each_channel(void)
{
    uint16_t pixels[] = { OPAQUE | 31 | 20 << 5 | 7 << 10 };
    image_t image = { .w = 1, .h = 1, .pixels = pixels };
    start_screen();
    canvas_image(&screen, &image, 0, 0, true);
    CHECK(screen.pixels[0] == (OPAQUE | 15 | 10 << 5 | 3 << 10));
}

static uint8_t *make_face(int sw, int sh, int lw, int lh, size_t *size)
{
    *size = 28 + 2 * (sw * sh + lw * lh);
    uint8_t *data = malloc(*size);
    uint16_t header[12] = { sw, sh, lw, lh, 1, 1, 2, 2, 1, 2, 3, 4 };
    memcpy(data, "SLF1", 4);
    memcpy(data + 4, header, sizeof(header));
    uint16_t *pixels = (uint16_t *)(data + 28);
    for (int i = 0; i < sw * sh + lw * lh; i++)
        pixels[i] = i < sw * sh ? 0x8001 : 0x8002;
    return data;
}

static void patch(uint8_t *data, int field, uint16_t value)
{
    memcpy(data + 4 + field * 2, &value, 2);
}

static void damaged_faces_are_refused(void)
{
    size_t size;
    image_t image;
    uint8_t *data = make_face(8, 6, 10, 12, &size);
    CHECK(face_parse(data, size, FACE_SMALL, &image));
    CHECK(image.w == 8 && image.h == 6 && image.label_h == 2 && image.pixels[0] == 0x8001);
    CHECK(face_parse(data, size, FACE_LARGE, &image));
    CHECK(image.w == 10 && image.h == 12 && image.label_h == 4 && image.pixels[0] == 0x8002);
    CHECK(!face_parse(data, 0, FACE_SMALL, &image));
    CHECK(!face_parse(data, size - 1, FACE_SMALL, &image));
    CHECK(!face_parse(data, size + 1, FACE_SMALL, &image));
    patch(data, 0, 0);
    CHECK(!face_parse(data, size, FACE_SMALL, &image));
    patch(data, 0, 65535);
    CHECK(!face_parse(data, size, FACE_SMALL, &image));
    patch(data, 0, 8);
    patch(data, 10, 65535);
    CHECK(!face_parse(data, size, FACE_LARGE, &image));
    patch(data, 10, 3);
    data[0] = 'X';
    CHECK(!face_parse(data, size, FACE_SMALL, &image));
    free(data);
}

static void faces_load_from_the_card(void)
{
    const char *root = temp_root();
    game_t game = { .system = SYSTEM_GB, .path = "", .stem = "Red (USA)", .title = "Red" };
    image_t image;
    CHECK(!face_load(root, &game, FACE_LARGE, &image));
    size_t size;
    uint8_t *data = make_face(8, 6, 10, 12, &size);
    put_bytes(root, "_slot/labels/GB/Red (USA).slf", data, size);
    uint16_t *pixels = face_load(root, &game, FACE_LARGE, &image);
    CHECK(pixels && image.pixels == pixels && image.w == 10 && pixels[119] == 0x8002);
    free(pixels);
    put_bytes(root, "_slot/labels/GB/Red (USA).slf", data, size - 2);
    CHECK(!face_load(root, &game, FACE_SMALL, &image));
    put_bytes(root, "_slot/labels/GB/Red (USA).slf", data, 20);
    CHECK(!face_load(root, &game, FACE_SMALL, &image));
    free(data);
    remove_tree(root);
}

static void damaged_fonts_are_refused(void)
{
    size_t size;
    uint8_t *data = read_all("launcher/arm9/data/font_small.bin", &size);
    font_t font;
    CHECK(font_open(&font, data, size));
    CHECK(!font_open(&font, data, size - 1));
    CHECK(!font_open(&font, data, 6));
    data[0] = 'X';
    CHECK(!font_open(&font, data, size));
    free(data);
}

static void unknown_letters_get_a_stand_in(void)
{
    int box = text_width(&small, "\xe2\x96\xa1");
    CHECK(box > 0);
    CHECK(text_width(&small, "\xe3\x82\xbc") == box);
    CHECK(text_width(&small, "\xf0\x9f\x8e\xae") == box);
    CHECK(text_width(&small, "\xff\xc3") == 2 * box);
    start_screen();
    canvas_text(&screen, &small, 10, 10, "\xe3\x82", WHITE);
    CHECK(inked(10, 10, 40, 30));
}

static void accents_draw_the_same_either_way(void)
{
    static uint16_t first[SCREEN_W * SCREEN_H];
    CHECK(text_width(&large, "Poke\xcc\x81mon") == text_width(&large, "Pok\xc3\xa9mon"));
    start_screen();
    canvas_text(&screen, &large, 4, 4, "Poke\xcc\x81mon", WHITE);
    memcpy(first, screen.pixels, sizeof(first));
    start_screen();
    canvas_text(&screen, &large, 4, 4, "Pok\xc3\xa9mon", WHITE);
    CHECK(memcmp(first, screen.pixels, sizeof(first)) == 0);
}

static void text_clips_on_every_edge(void)
{
    start_screen();
    canvas_text(&screen, &large, -20, -8, "Wide words", WHITE);
    canvas_text(&screen, &large, 230, 185, "Wide words", WHITE);
    canvas_text(&screen, &large, 0, 400, "Wide words", WHITE);
    guards_hold();
}

static void long_titles_end_in_an_ellipsis(void)
{
    char word[201];
    memset(word, 'm', 200);
    word[200] = 0;
    start_screen();
    CHECK(canvas_text_box(&screen, &large, 8, 40, 240, 2, word, WHITE) == 2);
    int bottom = 40 + 2 * font_height(&large);
    CHECK(inked(8, 40, 248, bottom));
    CHECK(!inked(0, 0, 8, 192) && !inked(248, 0, 256, 192));
    CHECK(!inked(0, 0, 256, 40) && !inked(0, bottom, 256, 192));

    static uint16_t cut[SCREEN_W * SCREEN_H];
    memcpy(cut, screen.pixels, sizeof(cut));
    start_screen();
    word[2 * (240 / text_width(&large, "m"))] = 0;
    CHECK(canvas_text_box(&screen, &large, 8, 40, 240, 2, word, WHITE) == 2);
    CHECK(memcmp(cut, screen.pixels, sizeof(cut)) != 0);
}

static void boxes_wrap_between_words(void)
{
    start_screen();
    CHECK(canvas_text_box(&screen, &large, 0, 0, 256, 2, "Tetris", WHITE) == 1);
    CHECK(canvas_text_box(&screen, &large, 0, 0, 100, 3, "The Legend of Zelda", WHITE) == 2);
    CHECK(canvas_text_box(&screen, &large, 0, 0, 100, 3, "", WHITE) == 0);
    CHECK(canvas_text_box(&screen, &large, 0, 0, 1, 2, "ab", WHITE) <= 2);
}

static void make_rom(const char *root, uint32_t banner_at, bool with_banner)
{
    static uint8_t rom[0x2000];
    memset(rom, 0, sizeof(rom));
    memcpy(rom, "HEADERNAME", 10);
    memcpy(rom + 0x68, &banner_at, 4);
    if (with_banner)
    {
        uint8_t *banner = rom + 0x1000;
        banner[0x20] = 0x21;
        uint16_t palette[16] = { 31, 31 << 5, 31 << 10 };
        memcpy(banner + 0x220, palette, sizeof(palette));
        const char *title = "Caf\xe9 Game\nMaker";
        for (int i = 0; title[i]; i++)
            banner[0x340 + i * 2] = title[i];
    }
    put_bytes(root, "rom.nds", rom, sizeof(rom));
}

static void banner_reads_icon_and_title(void)
{
    const char *root = temp_root();
    banner_t banner;
    make_rom(root, 0x1000, true);
    banner_read(in_root(root, "rom.nds"), &banner);
    CHECK(banner.valid);
    CHECK(strcmp(banner.title, "Caf\xc3\xa9 Game") == 0);
    CHECK(banner.icon[0] == (OPAQUE | 31 << 5));
    CHECK(banner.icon[1] == (OPAQUE | 31 << 10));
    CHECK(!(banner.icon[2] & OPAQUE));
    make_rom(root, 0x90000000, false);
    banner_read(in_root(root, "rom.nds"), &banner);
    CHECK(!banner.valid);
    make_rom(root, 0x1f00, false);
    banner_read(in_root(root, "rom.nds"), &banner);
    CHECK(!banner.valid);
    make_rom(root, 0, false);
    banner_read(in_root(root, "rom.nds"), &banner);
    CHECK(!banner.valid);
    banner_read(in_root(root, "none.nds"), &banner);
    CHECK(!banner.valid);
    remove_tree(root);
}

static bool differs(const image_t *a, const image_t *b, bool on_label)
{
    for (int y = 0; y < a->h; y++)
        for (int x = 0; x < a->w; x++)
        {
            bool label = x >= a->label_x && x < a->label_x + a->label_w && y >= a->label_y && y < a->label_y + a->label_h;
            if (label == on_label && a->pixels[y * a->w + x] != b->pixels[y * a->w + x])
                return true;
        }
    return false;
}

static void plain_carts_carry_the_title(void)
{
    const char *names[] = { "nds", "gba", "gbc", "gb" };
    game_t game = { .path = "", .stem = "x", .title = "A Very Long Title That Cannot Fit On Any Cart Label At All" };
    banner_t banner = { .valid = true, .title = "Banner" };
    for (int i = 0; i < ICON_SIDE * ICON_SIDE; i++)
        banner.icon[i] = WHITE;
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        char path[64];
        snprintf(path, sizeof(path), "launcher/arm9/data/plain_%s.bin", names[system]);
        size_t size;
        void *data = read_all(path, &size);
        game.system = system;
        for (int which = FACE_SMALL; which <= FACE_LARGE; which++)
        {
            image_t plain;
            image_t made;
            CHECK(face_parse(data, size, which, &plain));
            const font_t *font = which == FACE_LARGE ? &large : &small;
            uint16_t *pixels = face_plain(&plain, font, &game, system == SYSTEM_NDS ? &banner : NULL, &made);
            CHECK(pixels && made.pixels == pixels && made.w == plain.w);
            CHECK(differs(&plain, &made, true));
            CHECK(!differs(&plain, &made, false));
            free(pixels);
        }
        free(data);
    }
}

int main(void)
{
    size_t size;
    void *small_data = read_all("launcher/arm9/data/font_small.bin", &size);
    CHECK(font_open(&small, small_data, size));
    void *large_data = read_all("launcher/arm9/data/font_large.bin", &size);
    CHECK(font_open(&large, large_data, size));
    images_clip_on_every_edge();
    see_through_pixels_are_skipped();
    dimmed_halves_each_channel();
    damaged_faces_are_refused();
    faces_load_from_the_card();
    damaged_fonts_are_refused();
    unknown_letters_get_a_stand_in();
    accents_draw_the_same_either_way();
    text_clips_on_every_edge();
    long_titles_end_in_an_ellipsis();
    boxes_wrap_between_words();
    banner_reads_icon_and_title();
    plain_carts_carry_the_title();
    free(small_data);
    free(large_data);
    return 0;
}
