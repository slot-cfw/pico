#include "facecache.h"
#include "menu.h"
#include "motion.h"
#include "skin.h"

#define DARKEST 16
#define LARGE_W 214
#define FRAME_PIXELS (SCREEN_W * SCREEN_H * 2)

typedef enum
{
    ON_SHELF,
    IN_GAME,
    IN_MENU,
    IN_SETTINGS,
} place_in_t;

static FILE *out;
static uint16_t frame[FRAME_PIXELS];
static uint16_t playing[FRAME_PIXELS];
static uint16_t strip[SCREEN_W * STRIP_H];
static uint16_t picture[MENU_PICTURE_W * MENU_PICTURE_H];
static canvas_t top = { frame, SCREEN_W, SCREEN_H };
static canvas_t bottom = { frame + SCREEN_W * SCREEN_H, SCREEN_W, SCREEN_H };
static face_cache_t cache;
static theme_t theme;
static library_t library;
static carousel_t carousel;
static settings_t settings = { .save_on_eject = { [SYSTEM_GBC] = true, [SYSTEM_GB] = true }, .screen_size = SCREEN_LARGE };
static status_t status = { 14, 5, 15, false };
static menu_skin_t skin;
static menu_t menu;
static place_in_t place;
static int settings_row;
static int darkness;

static uint16_t darkened(uint16_t color)
{
    int light = DARKEST - darkness;
    int r = (color & 31) * light / DARKEST;
    int g = (color >> 5 & 31) * light / DARKEST;
    int b = (color >> 10 & 31) * light / DARKEST;
    return OPAQUE | r | g << 5 | b << 10;
}

static void show(int frames)
{
    static uint16_t shown[FRAME_PIXELS];
    for (int i = 0; i < FRAME_PIXELS; i++)
        shown[i] = darkened(frame[i]);
    while (frames-- > 0)
        CHECK(fwrite(shown, 2, FRAME_PIXELS, out) == FRAME_PIXELS);
}

static void darken(void)
{
    while (darkness < DARKEST)
    {
        darkness += 2;
        show(1);
    }
}

static void draw_shelf(void)
{
    while (face_cache_load_next(&cache, &carousel) || art_cache_load(&cache, &carousel))
        ;
    draw_carousel_top(&top, &theme, &carousel, &status);
    draw_carousel_bottom(&bottom, &theme, &carousel, &status);
}

static uint16_t enlarged(int x, int y)
{
    int left = (SCREEN_W - LARGE_W) / 2;
    if (x < left || x >= left + LARGE_W)
        return 0;
    int sum[3] = { 0 };
    for (int i = 0; i < 4; i++)
    {
        int from_x = 48 + ((x - left) * 160 * 4 / LARGE_W + (i & 1)) / 4;
        int from_y = 24 + (y * 3 + (i >> 1)) / 4;
        uint16_t pixel = playing[from_y * SCREEN_W + (from_x > 207 ? 207 : from_x)];
        for (int part = 0; part < 3; part++)
            sum[part] += pixel >> part * 5 & 31;
    }
    return sum[0] / 4 | sum[1] / 4 << 5 | sum[2] / 4 << 10;
}

static void draw_game(bool dim)
{
    bool large = carousel.system == SYSTEM_GB || carousel.system == SYSTEM_GBC;
    for (int i = 0; i < FRAME_PIXELS; i++)
    {
        uint16_t pixel = !large ? playing[i] : i < SCREEN_W * SCREEN_H ? enlarged(i % SCREEN_W, i / SCREEN_W) : 0;
        frame[i] = OPAQUE | (dim ? pixel >> 1 & 0x3def : pixel);
    }
}

static void run_shelf(int frames)
{
    while (frames-- > 0)
    {
        draw_shelf();
        show(1);
        darkness -= darkness > 0;
        carousel_step(&carousel, 1);
    }
}

static void run_motion(motion_t motion)
{
    carousel_start_motion(&carousel, motion);
    run_shelf(motion_frames(motion, carousel.system));
    if (motion == MOTION_EJECT)
        carousel.motion = MOTION_NONE;
}

static void load(void)
{
    draw_loading(&top, &theme, carousel_game(&carousel, 0));
    memset(bottom.pixels, 0, sizeof(frame) / 2);
    for (int percent = 0; percent <= 97; percent++)
    {
        canvas_rect(&top, MENU_BAR_X, MENU_BAR_Y, MENU_BAR_W * percent / 100, MENU_BAR_H, OPAQUE | 0x7fff);
        show(1);
    }
}

static void enter_game(void)
{
    draw_game(false);
    draw_strip(strip, &theme, carousel_game(&carousel, 0));
    place = IN_GAME;
}

static void insert(void)
{
    run_motion(MOTION_INSERT);
    if (carousel.system == SYSTEM_NDS)
        load();
    else
    {
        darken();
        show(20);
        darkness = 0;
    }
    enter_game();
}

static void eject(void)
{
    darken();
    show(20);
    place = ON_SHELF;
    run_motion(MOTION_EJECT);
}

static void open_menu(void)
{
    menu_slot_t slots[MENU_SLOTS];
    memcpy(slots, menu.slots, sizeof(slots));
    menu_open(&menu, true, true);
    memcpy(menu.slots, slots, sizeof(slots));
    menu.status = status;
    menu.released = true;
    draw_game(true);
    draw_menu(&bottom, &skin, &menu, NULL);
    place = IN_MENU;
}

static unsigned menu_key(const char *name)
{
    static const char *const names[] = { "A", "B", "Up", "Down", "Left", "Right", "X" };
    for (int i = 0; i < 7; i++)
        if (strcmp(names[i], name) == 0)
            return 1u << i;
    CHECK(false);
    return 0;
}

static void notice(const char *title)
{
    draw_notice(&bottom, &skin, title, "Do not turn the console off.");
    show(24);
}

static void press_menu(const char *name)
{
    menu_action_t action = menu_keys(&menu, 0, menu_key(name));
    if (action == MENU_SAVE)
    {
        notice("SAVING");
        menu.slots[menu.slot] = (menu_slot_t){ true, true, 26, 12, 22, 14, 5, picture };
    }
    if (action == MENU_SAVE || action == MENU_LOAD || action == MENU_RESUME)
    {
        draw_game(false);
        place = IN_GAME;
    }
    else if (action == MENU_QUIT)
        eject();
    else
        draw_menu(&bottom, &skin, &menu, NULL);
}

static void press_settings(input_t *input)
{
    if (settings_input(&settings_row, &settings, input) == SETTINGS_CLOSE)
        place = ON_SHELF;
    else
        draw_settings(&bottom, &theme, &settings, settings_row);
}

static void press(const char *name)
{
    if (place == IN_MENU)
    {
        press_menu(name);
        return;
    }
    input_t input = {
        .left = !strcmp(name, "Left"),
        .right = !strcmp(name, "Right"),
        .up = !strcmp(name, "Up"),
        .down = !strcmp(name, "Down"),
        .l = !strcmp(name, "L"),
        .r = !strcmp(name, "R"),
        .a = !strcmp(name, "A"),
        .b = !strcmp(name, "B"),
        .start = !strcmp(name, "Start"),
    };
    if (place == IN_SETTINGS)
    {
        press_settings(&input);
        return;
    }
    action_t action = carousel_input(&carousel, &input);
    if (action == ACTION_PLAY)
        insert();
    if (action == ACTION_OPEN_SETTINGS)
    {
        draw_shelf();
        draw_settings(&bottom, &theme, &settings, settings_row);
        place = IN_SETTINGS;
    }
}

static void start_at(const char *where)
{
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        size_t length = strlen(system_folder(system));
        if (strncmp(where, system_folder(system), length) == 0 && where[length] == '/')
        {
            carousel.system = system;
            for (int i = 0; i < library.size[system]; i++)
                if (strstr(library.games[library.first[system] + i].stem, where + length + 1) == library.games[library.first[system] + i].stem)
                {
                    carousel.at[system] = i;
                    return;
                }
        }
    }
    CHECK(false);
}

static void step(const char *word)
{
    if (strncmp(word, "at:", 3) == 0)
        start_at(word + 3);
    else if (strncmp(word, "wait:", 5) == 0)
    {
        if (place == ON_SHELF)
            run_shelf(atoi(word + 5));
        else
            show(atoi(word + 5));
    }
    else if (strcmp(word, "menu") == 0)
        open_menu();
    else if (strcmp(word, "game") == 0)
        enter_game();
    else if (strcmp(word, "eject") == 0)
        eject();
    else
        press(word);
}

int main(int argc, char **argv)
{
    CHECK(argc > 4);
    size_t size;
    font_t tiny, small;
    void *held[] = {
        file_read("build/menu/menu_tiny.bin", &size), NULL, NULL,
    };
    CHECK(font_open(&tiny, held[0], size));
    held[1] = file_read("build/menu/menu_small.bin", &size);
    CHECK(font_open(&small, held[1], size));
    skin = (menu_skin_t){ &tiny, &small, strip };
    held[2] = file_read(argv[2], &size);
    CHECK(size == sizeof(playing));
    memcpy(playing, held[2], size);
    for (int y = 0; y < MENU_PICTURE_H; y++)
        for (int x = 0; x < MENU_PICTURE_W; x++)
            picture[y * MENU_PICTURE_W + x] = playing[y * 4 * SCREEN_W + x * 4];
    theme = skin_open();
    theme.face = face_cache_get;
    theme.art = face_cache_art;
    theme.context = &cache;
    cache.root = argv[1];
    cache.fonts[FACE_SIDE] = &skin_tiny;
    cache.fonts[FACE_MIDDLE] = &skin_small;
    memcpy(cache.plain, skin_plain, sizeof(cache.plain));
    CHECK(library_scan(&library, argv[1]));
    carousel_init(&carousel, &library, NULL);
    out = fopen(argv[3], "wb");
    CHECK(out);
    for (int i = 4; i < argc; i++)
        step(argv[i]);
    CHECK(fclose(out) == 0);
    face_cache_clear(&cache);
    library_free(&library);
    skin_close();
    for (int i = 0; i < 3; i++)
        free(held[i]);
    return 0;
}
