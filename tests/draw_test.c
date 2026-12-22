#include "skin.h"

#define GUARD 512
#define WHITE COLOR(255, 255, 255)
#define BLACK COLOR(0, 0, 0)

static uint16_t memory[GUARD * 2 + SCREEN_W * SCREEN_H];
static canvas_t screen = { memory + GUARD, SCREEN_W, SCREEN_H };
static font_t small;
static font_t large;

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
    canvas_image(&screen, &image, -50, -20);
    CHECK(screen.pixels[36 * SCREEN_W + 45] == WHITE);
    CHECK(!inked(46, 0, 256, 192) && !inked(0, 37, 256, 192));
    canvas_image(&screen, &image, 220, 170);
    CHECK(screen.pixels[191 * SCREEN_W + 255] == WHITE);
    CHECK(!inked(46, 0, 256, 170));
    canvas_image(&screen, &image, 300, 300);
    canvas_image(&screen, &image, -300, -300);
    canvas_rect(&screen, -5, -5, 10, 10, WHITE);
    canvas_rect(&screen, 250, 190, 100, 100, WHITE);
    guards_hold();
}

static void see_through_pixels_are_skipped(void)
{
    uint16_t pixels[] = { 0x7fff, WHITE };
    image_t image = { .w = 2, .h = 1, .pixels = pixels };
    start_screen();
    canvas_image(&screen, &image, 10, 10);
    CHECK(screen.pixels[10 * SCREEN_W + 10] == BLACK);
    CHECK(screen.pixels[10 * SCREEN_W + 11] == WHITE);
}

static void scaled_images_fill_their_place(void)
{
    static uint16_t pixels[20 * 10];
    for (int i = 0; i < 200; i++)
        pixels[i] = i % 20 < 10 ? WHITE : COLOR(255, 0, 0);
    image_t image = { .w = 20, .h = 10, .pixels = pixels };
    start_screen();
    canvas_image_scaled(&screen, &image, 50, 60, 31, 7, LEVEL_FULL);
    CHECK(!inked(0, 0, 50, 192) && !inked(81, 0, 256, 192) && !inked(0, 0, 256, 60) && !inked(0, 67, 256, 192));
    CHECK(screen.pixels[60 * SCREEN_W + 50] == WHITE && screen.pixels[66 * SCREEN_W + 80] == COLOR(255, 0, 0));
    canvas_image_scaled(&screen, &image, -10, -5, 300, 300, LEVEL_FULL);
    CHECK(screen.pixels[0] == WHITE && screen.pixels[SCREEN_W * SCREEN_H - 1] == COLOR(255, 0, 0));
    canvas_image_scaled(&screen, &image, -400, 0, 300, 300, LEVEL_FULL);
    canvas_image_scaled(&screen, &image, 0, 0, 0, 5, LEVEL_FULL);
    guards_hold();
}

static void levels_fade_an_image(void)
{
    uint16_t pixels[] = { WHITE };
    image_t image = { .w = 1, .h = 1, .pixels = pixels };
    start_screen();
    canvas_image_scaled(&screen, &image, 0, 0, 4, 4, 0);
    CHECK(!inked(0, 0, 256, 192));
    canvas_image_scaled(&screen, &image, 0, 0, 4, 4, LEVEL_FULL / 2);
    int half = screen.pixels[0] & 31;
    CHECK(half >= 14 && half <= 17 && screen.pixels[0] & OPAQUE);
}

static void shading_darkens_everything(void)
{
    start_screen();
    canvas_clear(&screen, WHITE);
    canvas_shade(&screen);
    CHECK(screen.pixels[0] == (OPAQUE | 8 | 8 << 5 | 8 << 10));
    CHECK(screen.pixels[SCREEN_W * SCREEN_H - 1] == screen.pixels[0]);
    guards_hold();
}

static void spaced_text_is_wider(void)
{
    CHECK(spaced_width(&small, "MENU", 0) == text_width(&small, "MENU"));
    CHECK(spaced_width(&small, "MENU", 2) == text_width(&small, "MENU") + 6);
    CHECK(spaced_width(&small, "", 2) == 0);
    start_screen();
    canvas_text_spaced(&screen, &small, 10, 10, "MENU", WHITE, 2);
    CHECK(inked(10 + text_width(&small, "MENU"), 0, 256, 192));
    CHECK(!inked(11 + spaced_width(&small, "MENU", 2), 0, 256, 192));
}

static uint8_t *make_face(int sw, int sh, int lw, int lh, size_t *size)
{
    *size = 28 + 2 * (sw * sh + lw * lh);
    uint8_t *data = malloc(*size);
    uint16_t header[12] = { sw, sh, lw, lh, 1, 1, 2, 2, 1, 2, 3, 4 };
    memcpy(data, "SLF2", 4);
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
    face_t face;
    uint8_t *data = make_face(8, 6, 10, 12, &size);
    CHECK(face_parse(data, size, &face));
    const image_t *side = &face.image[FACE_SIDE];
    const image_t *middle = &face.image[FACE_MIDDLE];
    CHECK(side->w == 8 && side->h == 6 && side->label_h == 2 && side->pixels[0] == 0x8001);
    CHECK(middle->w == 10 && middle->h == 12 && middle->label_h == 4 && middle->pixels[0] == 0x8002);
    CHECK(!face_parse(data, 0, &face));
    CHECK(!face_parse(data, size - 1, &face));
    CHECK(!face_parse(data, size + 1, &face));
    patch(data, 0, 0);
    CHECK(!face_parse(data, size, &face));
    patch(data, 0, 65535);
    CHECK(!face_parse(data, size, &face));
    patch(data, 0, 8);
    patch(data, 10, 65535);
    CHECK(!face_parse(data, size, &face));
    patch(data, 10, 3);
    data[3] = '1';
    CHECK(!face_parse(data, size, &face));
    free(data);
}

static void faces_load_from_the_card(void)
{
    const char *root = temp_root();
    game_t game = { .system = SYSTEM_GB, .path = "", .stem = "Red (USA)", .title = "Red" };
    face_t face;
    CHECK(!face_load(root, &game, &face));
    size_t size;
    uint8_t *data = make_face(8, 6, 10, 12, &size);
    put_bytes(root, "_slot/labels/GB/Red (USA).slf", data, size);
    CHECK(face_load(root, &game, &face));
    CHECK(face.image[FACE_MIDDLE].w == 10 && face.image[FACE_MIDDLE].pixels[119] == 0x8002);
    face_free(&face);
    put_bytes(root, "_slot/labels/GB/Red (USA).slf", data, size - 2);
    CHECK(!face_load(root, &game, &face));
    put_bytes(root, "_slot/labels/GB/Red (USA).slf", data, 20);
    CHECK(!face_load(root, &game, &face));
    free(data);
    remove_tree(root);
}

static void damaged_fonts_are_refused(void)
{
    size_t size;
    uint8_t *data = file_read("launcher/arm9/data/font_small.bin", &size);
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
    game_t game = { .path = "", .stem = "x", .title = "A Very Long Title That Cannot Fit On Any Cart Label At All" };
    banner_t banner = { .valid = true, .title = "Banner" };
    for (int i = 0; i < ICON_SIDE * ICON_SIDE; i++)
        banner.icon[i] = WHITE;
    const font_t *fonts[] = { &skin_tiny, &small };
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        game.system = system;
        face_t made;
        CHECK(face_plain(&skin_plain[system], fonts, &game, system == SYSTEM_NDS ? &banner : NULL, &made));
        for (int which = FACE_SIDE; which <= FACE_MIDDLE; which++)
        {
            CHECK(made.image[which].w == skin_plain[system].image[which].w);
            CHECK(differs(&skin_plain[system].image[which], &made.image[which], true));
            CHECK(!differs(&skin_plain[system].image[which], &made.image[which], false));
        }
        face_free(&made);
    }
}

int main(void)
{
    skin_open();
    small = skin_small;
    large = skin_large;
    images_clip_on_every_edge();
    see_through_pixels_are_skipped();
    scaled_images_fill_their_place();
    levels_fade_an_image();
    shading_darkens_everything();
    spaced_text_is_wider();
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
    skin_close();
    return 0;
}
