#include "art.h"

#define MANY 3

static game_t games[MANY * 2 + 1];
static library_t library;
static carousel_t carousel;
static uint16_t top_pixels[SCREEN_W * SCREEN_H];
static uint16_t bottom_pixels[SCREEN_W * SCREEN_H];
static canvas_t top = { top_pixels, SCREEN_W, SCREEN_H };
static canvas_t bottom = { bottom_pixels, SCREEN_W, SCREEN_H };
static const status_t status = { 14, 5, 15, false };

static const image_t *plain_face(void *context, const game_t *game, face_size_t size)
{
    static image_t images[2];
    (void)context;
    CHECK(face_parse(art_data[game->system], art_size[game->system], size, &images[size]));
    return &images[size];
}

static const theme_t theme = { &art_small, &art_large, plain_face, NULL };

static void set_library(int nds, int gba, int gbc, int gb)
{
    static const char *paths[] = {
        "fat:/Games/x/0", "fat:/Games/x/1", "fat:/Games/x/2", "fat:/Games/x/3",
        "fat:/Games/x/4", "fat:/Games/x/5", "fat:/Games/x/6",
    };
    int sizes[] = { nds, gba, gbc, gb };
    memset(&library, 0, sizeof(library));
    library.games = games;
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        library.first[system] = library.count;
        library.size[system] = sizes[system];
        for (int i = 0; i < sizes[system]; i++, library.count++)
            games[library.count] = (game_t){ system, paths[library.count], paths[library.count] + 13, "Title" };
    }
    carousel_init(&carousel, &library, NULL);
}

static action_t press(input_t input)
{
    action_t action = carousel_input(&carousel, &input);
    while (carousel.motion == MOTION_NONE && carousel_step(&carousel))
        ;
    return action;
}

static action_t touch(int x, int y)
{
    return press((input_t){ .touched = true, .touch_x = x, .touch_y = y });
}

static int selected(void)
{
    const game_t *game = carousel_game(&carousel, 0);
    return game ? (int)(game - games) : -1;
}

static void draw_both(void)
{
    draw_carousel_top(&top, &theme, &carousel, &status);
    draw_carousel_bottom(&bottom, &theme, &carousel);
}

static void opens_on_the_last_game(void)
{
    set_library(0, 2, 0, 3);
    CHECK(selected() == 0);
    carousel_init(&carousel, &library, "Games/x/3");
    CHECK(selected() == 3 && carousel.system == SYSTEM_GB);
    carousel_init(&carousel, &library, "ames/x/3");
    CHECK(selected() == 0);
    carousel_init(&carousel, &library, "");
    CHECK(selected() == 0);
}

static void stops_at_both_ends(void)
{
    set_library(0, 3, 0, 1);
    press((input_t){ .left = true });
    CHECK(selected() == 0 && carousel.slide == 0);
    for (int i = 0; i < 5; i++)
        press((input_t){ .repeat_right = true });
    CHECK(selected() == 2);
    press((input_t){ .left = true });
    CHECK(selected() == 1);
}

static void l_and_r_skip_empty_systems(void)
{
    set_library(1, 0, 0, 2);
    press((input_t){ .r = true });
    CHECK(carousel.system == SYSTEM_GB);
    press((input_t){ .r = true });
    CHECK(carousel.system == SYSTEM_NDS);
    press((input_t){ .l = true });
    CHECK(carousel.system == SYSTEM_GB);
}

static void each_system_remembers_its_cart(void)
{
    set_library(3, 0, 0, 3);
    press((input_t){ .right = true });
    press((input_t){ .r = true });
    press((input_t){ .right = true });
    press((input_t){ .right = true });
    press((input_t){ .r = true });
    CHECK(selected() == 1);
    press((input_t){ .r = true });
    CHECK(selected() == 5);
}

static void no_games_is_safe(void)
{
    set_library(0, 0, 0, 0);
    CHECK(selected() == -1);
    input_t all = { true, true, true, true, true, true, false, true, true, true, true, true, 128, 84 };
    CHECK(press(all) == ACTION_NONE);
    draw_both();
    CHECK(press((input_t){ .start = true }) == ACTION_OPEN_SETTINGS);
}

static void one_game_has_no_neighbors(void)
{
    set_library(0, 1, 0, 0);
    CHECK(!carousel_game(&carousel, -1) && !carousel_game(&carousel, 1));
    CHECK(touch(20, 84) == ACTION_NONE && touch(236, 84) == ACTION_NONE);
    CHECK(selected() == 0);
    draw_both();
}

static void touch_matches_the_layout(void)
{
    set_library(0, 3, 0, 0);
    CHECK(touch(128, 84) == ACTION_PLAY);
    CHECK(touch(236, 84) == ACTION_NONE && selected() == 1);
    CHECK(touch(20, 84) == ACTION_NONE && selected() == 0);
    CHECK(touch(20, 180) == ACTION_OPEN_SETTINGS);
    CHECK(touch(236, 180) == ACTION_PLAY);
    CHECK(touch(128, 150) == ACTION_NONE && selected() == 0);
}

static void input_is_ignored_during_a_motion(void)
{
    set_library(0, 3, 0, 0);
    CHECK(press((input_t){ .a = true }) == ACTION_PLAY);
    carousel_start_motion(&carousel, MOTION_INSERT);
    CHECK(press((input_t){ .a = true }) == ACTION_NONE);
    CHECK(press((input_t){ .right = true }) == ACTION_NONE && selected() == 0);
    while (carousel_step(&carousel))
        ;
    CHECK(press((input_t){ .a = true }) == ACTION_NONE);
    carousel_start_motion(&carousel, MOTION_EJECT);
    CHECK(press((input_t){ .a = true }) == ACTION_NONE);
    while (carousel_step(&carousel))
        ;
    CHECK(press((input_t){ .a = true }) == ACTION_PLAY);
}

static void motion_ends(void)
{
    set_library(1, 1, 0, 0);
    int steps = 1;
    carousel_start_motion(&carousel, MOTION_INSERT);
    CHECK(carousel_travel(&carousel, 200) == 0);
    while (carousel_step(&carousel))
        steps++;
    CHECK(steps == 24);
    CHECK(carousel_travel(&carousel, 200) == 200);
    carousel_start_motion(&carousel, MOTION_EJECT);
    CHECK(carousel_travel(&carousel, 200) == 200);
    while (carousel_step(&carousel))
        ;
    CHECK(carousel_travel(&carousel, 200) == 0);
}

static bool has_cart(const canvas_t *canvas, int y0, int y1)
{
    for (int y = y0; y < y1; y++)
        if (canvas->pixels[y * SCREEN_W + MIDDLE_X] != BACKGROUND)
            return true;
    return false;
}

static void carts_leave_by_their_own_slot(void)
{
    static uint16_t top_before[SCREEN_W * SCREEN_H];
    static uint16_t bottom_before[SCREEN_W * SCREEN_H];
    set_library(1, 1, 0, 0);
    for (int system = SYSTEM_NDS; system <= SYSTEM_GBA; system++)
    {
        draw_both();
        memcpy(top_before, top_pixels, sizeof(top_pixels));
        memcpy(bottom_before, bottom_pixels, sizeof(bottom_pixels));
        CHECK(has_cart(&top, 60, 120) && has_cart(&bottom, 60, 110));
        carousel_start_motion(&carousel, MOTION_INSERT);
        while (carousel_step(&carousel))
        {
            draw_both();
            CHECK((memcmp(top_before, top_pixels, sizeof(top_pixels)) != 0) == (system == SYSTEM_NDS));
            CHECK((memcmp(bottom_before, bottom_pixels, sizeof(bottom_pixels)) != 0) == (system == SYSTEM_GBA));
        }
        draw_both();
        CHECK(has_cart(&top, 24, 150) == (system == SYSTEM_GBA));
        CHECK(has_cart(&bottom, 0, 192) == (system == SYSTEM_NDS));
        carousel_start_motion(&carousel, MOTION_EJECT);
        while (carousel_step(&carousel))
            ;
        draw_both();
        CHECK(memcmp(top_before, top_pixels, sizeof(top_pixels)) == 0);
        CHECK(memcmp(bottom_before, bottom_pixels, sizeof(bottom_pixels)) == 0);
        press((input_t){ .r = true });
    }
}

static void slides_settle_in_place(void)
{
    set_library(0, 3, 0, 0);
    input_t right = { .right = true };
    carousel_input(&carousel, &right);
    CHECK(carousel.slide > 0 && carousel.slide <= CART_SPACING);
    int steps = 1;
    int before = carousel.slide;
    while (carousel_step(&carousel))
    {
        CHECK(carousel.slide <= before);
        before = carousel.slide;
        steps++;
    }
    CHECK(steps == SLIDE_FRAMES && carousel.slide == 0);
}

static settings_action_t set(int *row, settings_t *settings, input_t input)
{
    return settings_input(row, settings, &input);
}

static void settings_change_and_close(void)
{
    int row = 0;
    settings_t settings = { .volume = VOLUME_HIGH };
    CHECK(set(&row, &settings, (input_t){ .right = true }) == SETTINGS_STAY && settings.volume == VOLUME_HIGH);
    for (int i = 0; i < 3; i++)
        CHECK(set(&row, &settings, (input_t){ .left = true }) == SETTINGS_CHANGED);
    CHECK(settings.volume == VOLUME_OFF);
    CHECK(set(&row, &settings, (input_t){ .left = true }) == SETTINGS_STAY && settings.volume == VOLUME_OFF);
    CHECK(set(&row, &settings, (input_t){ .a = true }) == SETTINGS_STAY);
    CHECK(set(&row, &settings, (input_t){ .up = true }) == SETTINGS_STAY && row == 0);
    CHECK(set(&row, &settings, (input_t){ .down = true }) == SETTINGS_STAY && row == 1);
    CHECK(set(&row, &settings, (input_t){ .down = true }) == SETTINGS_STAY && row == 1);
    CHECK(set(&row, &settings, (input_t){ .right = true }) == SETTINGS_STAY && settings.volume == VOLUME_OFF);
    CHECK(set(&row, &settings, (input_t){ .a = true }) == SETTINGS_PICO_LAUNCHER);
    CHECK(set(&row, &settings, (input_t){ .b = true }) == SETTINGS_CLOSE);
    CHECK(set(&row, &settings, (input_t){ .start = true }) == SETTINGS_CLOSE);
}

static void settings_answer_to_touch(void)
{
    int row = 1;
    settings_t settings = { .volume = VOLUME_MEDIUM };
    CHECK(set(&row, &settings, (input_t){ .touched = true, .touch_x = 250, .touch_y = ROW_Y + 8 }) == SETTINGS_CHANGED);
    CHECK(settings.volume == VOLUME_HIGH && row == 0);
    CHECK(set(&row, &settings, (input_t){ .touched = true, .touch_x = 150, .touch_y = ROW_Y + 8 }) == SETTINGS_CHANGED);
    CHECK(settings.volume == VOLUME_MEDIUM);
    CHECK(set(&row, &settings, (input_t){ .touched = true, .touch_x = 100, .touch_y = ROW_Y + ROW_STEP + 8 }) == SETTINGS_PICO_LAUNCHER);
    CHECK(set(&row, &settings, (input_t){ .touched = true, .touch_x = 20, .touch_y = 180 }) == SETTINGS_CLOSE);
    CHECK(set(&row, &settings, (input_t){ .touched = true, .touch_x = 100, .touch_y = 140 }) == SETTINGS_STAY);
}

int main(void)
{
    art_open();
    opens_on_the_last_game();
    stops_at_both_ends();
    l_and_r_skip_empty_systems();
    each_system_remembers_its_cart();
    no_games_is_safe();
    one_game_has_no_neighbors();
    touch_matches_the_layout();
    input_is_ignored_during_a_motion();
    motion_ends();
    carts_leave_by_their_own_slot();
    slides_settle_in_place();
    settings_change_and_close();
    settings_answer_to_touch();
    art_close();
    return 0;
}
