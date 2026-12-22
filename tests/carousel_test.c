#include "motion.h"
#include "shelf.h"
#include "skin.h"

static uint16_t top_pixels[SCREEN_W * SCREEN_H];
static uint16_t bottom_pixels[SCREEN_W * SCREEN_H];
static canvas_t top = { top_pixels, SCREEN_W, SCREEN_H };
static canvas_t bottom = { bottom_pixels, SCREEN_W, SCREEN_H };
static const status_t status = { 14, 5, 15, false };
static theme_t theme;

static action_t press(input_t input)
{
    action_t action = carousel_input(&carousel, &input);
    while (carousel.motion == MOTION_NONE && carousel_step(&carousel, 1))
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
    draw_carousel_bottom(&bottom, &theme, &carousel, &status);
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

static void loops_at_both_ends(void)
{
    set_library(1, 3, 0, 1);
    press((input_t){ .r = true });
    press((input_t){ .left = true });
    CHECK(selected() == 3);
    press((input_t){ .right = true });
    CHECK(selected() == 1);
    for (int i = 0; i < 5; i++)
        press((input_t){ .repeat_right = true });
    CHECK(selected() == 3);
    CHECK(carousel_game(&carousel, 1) == &games[1] && carousel_game(&carousel, -2) == &games[1]);
}

static void two_games_flank_each_other(void)
{
    set_library(0, 2, 0, 0);
    CHECK(carousel_game(&carousel, -1) == &games[1] && carousel_game(&carousel, 1) == &games[1]);
    CHECK(carousel_game(&carousel, -2) == &games[0]);
    draw_both();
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
    CHECK(touch(10, 100) == ACTION_NONE && touch(245, 100) == ACTION_NONE);
    press((input_t){ .right = true });
    CHECK(selected() == 0 && carousel.slide == 0);
    draw_both();
}

static void touch_matches_the_layout(void)
{
    set_library(0, 3, 0, 0);
    CHECK(touch(128, 100) == ACTION_PLAY);
    CHECK(touch(245, 100) == ACTION_NONE && selected() == 1);
    CHECK(touch(10, 100) == ACTION_NONE && selected() == 0);
    CHECK(touch(128, 20) == ACTION_NONE && touch(128, 180) == ACTION_NONE && selected() == 0);
}

static void an_empty_card_opens_settings_by_touch(void)
{
    set_library(0, 0, 0, 0);
    CHECK(touch(60, FOOTER_Y + 4) == ACTION_OPEN_SETTINGS);
    CHECK(touch(60, 60) == ACTION_NONE);
}

static void input_is_ignored_during_a_motion(void)
{
    set_library(0, 3, 0, 0);
    CHECK(press((input_t){ .a = true }) == ACTION_PLAY);
    carousel_start_motion(&carousel, MOTION_INSERT);
    CHECK(press((input_t){ .a = true }) == ACTION_NONE);
    CHECK(press((input_t){ .right = true }) == ACTION_NONE && selected() == 0);
    while (carousel_step(&carousel, 1))
        ;
    CHECK(press((input_t){ .a = true }) == ACTION_NONE);
    carousel_start_motion(&carousel, MOTION_EJECT);
    CHECK(press((input_t){ .a = true }) == ACTION_NONE);
    while (carousel_step(&carousel, 1))
        ;
    CHECK(press((input_t){ .a = true }) == ACTION_PLAY);
}

static bool differs(const uint16_t *before, const canvas_t *canvas)
{
    return memcmp(before, canvas->pixels, sizeof(top_pixels)) != 0;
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
        carousel_start_motion(&carousel, MOTION_INSERT);
        while (carousel_step(&carousel, 1))
        {
            draw_both();
            CHECK(system == SYSTEM_NDS || !differs(top_before, &top));
        }
        CHECK(differs(top_before, &top) == (system == SYSTEM_NDS));
        CHECK(differs(bottom_before, &bottom));
        carousel_start_motion(&carousel, MOTION_EJECT);
        while (carousel_step(&carousel, 1))
            draw_both();
        draw_both();
        CHECK(!differs(top_before, &top) && !differs(bottom_before, &bottom));
        press((input_t){ .r = true });
    }
}

static void slides_settle_in_place(void)
{
    set_library(0, 3, 0, 0);
    input_t right = { .right = true };
    carousel_input(&carousel, &right);
    CHECK(carousel.slide > 0 && carousel.slide <= CART_UNIT);
    int steps = 1;
    int before = carousel.slide;
    while (carousel_step(&carousel, 1))
    {
        CHECK(carousel.slide <= before);
        before = carousel.slide;
        steps++;
    }
    CHECK(steps == SLIDE_FRAMES && carousel.slide == 0);
}

static uint16_t box_pixels[30 * 40];
static art_t box_only = { .box = { .w = 30, .h = 40, .pixels = box_pixels }, .box_x = 15, .box_y = 60, .column_x = 60, .column_w = 180 };

static const art_t *some_art(void *context, const game_t *game)
{
    (void)context;
    (void)game;
    return &box_only;
}

static bool changed_in(const uint16_t *before, int x0, int x1)
{
    for (int y = 0; y < BAND_Y; y++)
        for (int x = x0; x < x1; x++)
            if (before[y * SCREEN_W + x] != top_pixels[y * SCREEN_W + x])
                return true;
    return false;
}

static void the_title_stands_in_for_a_missing_logo(void)
{
    set_library(0, 1, 0, 0);
    theme_t with = theme;
    with.art = some_art;
    for (int i = 0; i < 30 * 40; i++)
        box_pixels[i] = COLOR(255, 0, 255);
    draw_carousel_top(&top, &with, &carousel, &status);
    CHECK(top_pixels[60 * SCREEN_W + 15] == COLOR(255, 0, 255));
    CHECK(changed_in(skin_table.pixels, 60, 240));
    box_only.logo = (image_t){ .w = 10, .h = 10, .pixels = box_pixels };
    box_only.logo_x = 100;
    box_only.logo_y = 80;
    draw_carousel_top(&top, &with, &carousel, &status);
    CHECK(changed_in(skin_table.pixels, 100, 110));
    CHECK(!changed_in(skin_table.pixels, 110, 256) && !changed_in(skin_table.pixels, 45, 100));
}

static settings_action_t set(int *row, settings_t *settings, input_t input)
{
    return settings_input(row, settings, &input);
}

static void settings_change_and_close(void)
{
    int row = 0;
    settings_t settings = { 0 };
    CHECK(set(&row, &settings, (input_t){ .up = true }) == SETTINGS_STAY && row == 0);
    for (int i = 1; i < ROW_COUNT; i++)
        CHECK(set(&row, &settings, (input_t){ .down = true }) == SETTINGS_STAY && row == i);
    CHECK(set(&row, &settings, (input_t){ .down = true }) == SETTINGS_STAY && row == ROW_COUNT - 1);
    CHECK(set(&row, &settings, (input_t){ .right = true }) == SETTINGS_STAY);
    CHECK(set(&row, &settings, (input_t){ .a = true }) == SETTINGS_PICO_LAUNCHER);
    CHECK(set(&row, &settings, (input_t){ .b = true }) == SETTINGS_CLOSE);
    CHECK(set(&row, &settings, (input_t){ .start = true }) == SETTINGS_CLOSE);
}

static settings_action_t tap(int *row, settings_t *settings, int x, int y)
{
    return set(row, settings, (input_t){ .touched = true, .touch_x = x, .touch_y = y });
}

static void switches_turn_on_and_off(void)
{
    settings_t settings = { 0 };
    static const int rows[] = { ROW_EJECT_GBC, ROW_EJECT_GB };
    bool *const switches[] = { &settings.save_on_eject[SYSTEM_GBC], &settings.save_on_eject[SYSTEM_GB] };
    CHECK(ROW_COUNT == 5);
    for (int i = 0; i < 2; i++)
    {
        int row = rows[i];
        CHECK(set(&row, &settings, (input_t){ .right = true }) == SETTINGS_CHANGED && *switches[i]);
        CHECK(set(&row, &settings, (input_t){ .left = true }) == SETTINGS_CHANGED && !*switches[i]);
        CHECK(set(&row, &settings, (input_t){ .a = true }) == SETTINGS_CHANGED && *switches[i]);
        CHECK(tap(&row, &settings, 210, ROW_Y + rows[i] * ROW_STEP + 8) == SETTINGS_CHANGED && !*switches[i]);
        CHECK(tap(&row, &settings, 60, ROW_Y + rows[i] * ROW_STEP + 8) == SETTINGS_STAY && row == rows[i]);
    }
    CHECK(ROW_Y + ROW_COUNT * ROW_STEP <= FOOTER_Y);
    int off = ROW_Y * 2 + ROW_COUNT * ROW_STEP - BAND_Y;
    CHECK(off >= -1 && off <= 1);
    CHECK(footer_key(&(input_t){ .touched = true, .touch_x = 110, .touch_y = FOOTER_Y }) == 'B');
}

static void screen_size_steps_through_three(void)
{
    int row = ROW_SCREEN_SIZE;
    settings_t settings = { .screen_size = SCREEN_ORIGINAL };
    CHECK(strcmp(settings_value(&settings, row), "ORIGINAL") == 0);
    CHECK(set(&row, &settings, (input_t){ .left = true }) == SETTINGS_STAY);
    CHECK(set(&row, &settings, (input_t){ .right = true }) == SETTINGS_CHANGED && settings.screen_size == SCREEN_LARGE);
    CHECK(strcmp(settings_value(&settings, row), "LARGE") == 0);
    CHECK(set(&row, &settings, (input_t){ .right = true }) == SETTINGS_CHANGED && settings.screen_size == SCREEN_STRETCHED);
    CHECK(strcmp(settings_value(&settings, row), "STRETCHED") == 0);
    CHECK(set(&row, &settings, (input_t){ .right = true }) == SETTINGS_STAY && settings.screen_size == SCREEN_STRETCHED);
    CHECK(set(&row, &settings, (input_t){ .a = true }) == SETTINGS_CHANGED && settings.screen_size == SCREEN_ORIGINAL);
    CHECK(tap(&row, &settings, 210, ROW_Y + row * ROW_STEP + 8) == SETTINGS_CHANGED && settings.screen_size == SCREEN_LARGE);
    CHECK(set(&row, &settings, (input_t){ .left = true }) == SETTINGS_CHANGED && settings.screen_size == SCREEN_ORIGINAL);
}

static void experimental_has_its_own_page(void)
{
    settings_t settings = { 0 };
    int row = ROW_EXPERIMENTAL;
    CHECK(strcmp(settings_value(&settings, row), "") == 0);
    CHECK(set(&row, &settings, (input_t){ .right = true }) == SETTINGS_STAY && row == ROW_EXPERIMENTAL);
    CHECK(set(&row, &settings, (input_t){ .a = true }) == SETTINGS_STAY && row == ROW_NDS_STATES);
    CHECK(strcmp(settings_value(&settings, row), "OFF") == 0);
    CHECK(set(&row, &settings, (input_t){ .up = true }) == SETTINGS_STAY && row == ROW_NDS_STATES);
    CHECK(set(&row, &settings, (input_t){ .down = true }) == SETTINGS_STAY && row == ROW_NDS_STATES);
    CHECK(set(&row, &settings, (input_t){ .a = true }) == SETTINGS_CHANGED && settings.nds_states);
    CHECK(strcmp(settings_value(&settings, row), "ON") == 0);
    CHECK(set(&row, &settings, (input_t){ .left = true }) == SETTINGS_CHANGED && !settings.nds_states);
    CHECK(tap(&row, &settings, 210, settings_row_y(ROW_NDS_STATES) + 8) == SETTINGS_CHANGED && settings.nds_states);
    CHECK(tap(&row, &settings, 210, ROW_Y + 8) == SETTINGS_STAY && row == ROW_NDS_STATES);
    CHECK(tap(&row, &settings, 210, FOOTER_Y - 4) == SETTINGS_STAY && row == ROW_NDS_STATES);
    CHECK(set(&row, &settings, (input_t){ .b = true }) == SETTINGS_STAY && row == ROW_EXPERIMENTAL);
    CHECK(tap(&row, &settings, 100, settings_row_y(ROW_EXPERIMENTAL) + 8) == SETTINGS_STAY && row == ROW_NDS_STATES);
    CHECK(tap(&row, &settings, 50, FOOTER_Y + 4) == SETTINGS_STAY && row == ROW_EXPERIMENTAL);
    CHECK(tap(&row, &settings, 200, FOOTER_Y + 4) == SETTINGS_STAY && row == ROW_NDS_STATES);
    CHECK(set(&row, &settings, (input_t){ .start = true }) == SETTINGS_CLOSE);
}

static void settings_answer_to_touch(void)
{
    int row = 1;
    settings_t settings = { 0 };
    CHECK(tap(&row, &settings, 210, ROW_Y + 8) == SETTINGS_CHANGED);
    CHECK(settings.save_on_eject[SYSTEM_GBC] && row == 0);
    CHECK(tap(&row, &settings, 100, ROW_Y + ROW_PICO_LAUNCHER * ROW_STEP + 8) == SETTINGS_PICO_LAUNCHER);
    CHECK(tap(&row, &settings, 50, FOOTER_Y + 4) == SETTINGS_CLOSE);
    CHECK(tap(&row, &settings, 100, ROW_Y - 4) == SETTINGS_STAY);
}

static void footers_answer_to_touch(void)
{
    CHECK(footer_key(&(input_t){ .touched = true, .touch_x = 50, .touch_y = FOOTER_Y }) == 'B');
    CHECK(footer_key(&(input_t){ .touched = true, .touch_x = 200, .touch_y = FOOTER_Y }) == 'A');
    CHECK(footer_key(&(input_t){ .touched = true, .touch_x = 110, .touch_y = 60 }) == 0);
    CHECK(footer_key(&(input_t){ .touch_x = 50, .touch_y = FOOTER_Y }) == 0);
}

static void a_resting_cart_is_noted_once(void)
{
    static game_t games[3] = { { .path = "sd:/Games/GB/a.gb", .system = SYSTEM_GB }, { .path = "sd:/Games/GB/b.gb", .system = SYSTEM_GB }, { .path = "sd:/Games/GB/c.gb", .system = SYSTEM_GB } };
    library_t library = { .games = games, .count = 3 };
    library.size[SYSTEM_GB] = 3;
    carousel_t carousel;
    carousel_init(&carousel, &library, "Games/GB/b.gb");
    CHECK(!carousel_rested(&carousel, REST_FRAMES * 2));
    carousel_input(&carousel, &(input_t){ .right = true, .repeat_right = true });
    CHECK(!carousel_rested(&carousel, REST_FRAMES));
    while (carousel_step(&carousel, 1))
        CHECK(!carousel_rested(&carousel, 1));
    CHECK(!carousel_rested(&carousel, REST_FRAMES - 1));
    CHECK(carousel_rested(&carousel, 1) == &games[2]);
    CHECK(!carousel_rested(&carousel, REST_FRAMES * 2));
    library_t empty = { 0 };
    carousel_init(&carousel, &empty, NULL);
    CHECK(!carousel_rested(&carousel, REST_FRAMES));
}

int main(void)
{
    theme = skin_open();
    opens_on_the_last_game();
    loops_at_both_ends();
    two_games_flank_each_other();
    l_and_r_skip_empty_systems();
    each_system_remembers_its_cart();
    no_games_is_safe();
    one_game_has_no_neighbors();
    touch_matches_the_layout();
    an_empty_card_opens_settings_by_touch();
    input_is_ignored_during_a_motion();
    carts_leave_by_their_own_slot();
    slides_settle_in_place();
    the_title_stands_in_for_a_missing_logo();
    settings_change_and_close();
    screen_size_steps_through_three();
    experimental_has_its_own_page();
    settings_answer_to_touch();
    switches_turn_on_and_off();
    footers_answer_to_touch();
    a_resting_cart_is_noted_once();
    skin_close();
    return 0;
}
