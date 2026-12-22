#include "menu.h"
#include "strip.h"
#include "motion.h"
#include "shelf.h"
#include "skin.h"

static uint16_t strip[STRIP_PIXELS];
static uint16_t back[STRIP_PIXELS];
static uint16_t shown[SCREEN_W * SCREEN_H];

static void the_strip_is_the_end_of_the_insertion(void)
{
    theme_t theme = skin_open();
    canvas_t screen = { shown, SCREEN_W, SCREEN_H };
    status_t status = { 14, 5, 15, false };
    set_library(1, 1, 1, 1);
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        carousel.system = system;
        carousel.motion = MOTION_NONE;
        draw_strip(strip, &theme, carousel_game(&carousel, 0));
        carousel_start_motion(&carousel, MOTION_INSERT);
        carousel.frame = motion_frames(MOTION_INSERT, system);
        if (system == SYSTEM_NDS)
            draw_carousel_top(&screen, &theme, &carousel, &status);
        else
            draw_carousel_bottom(&screen, &theme, &carousel, &status);
        for (int y = 0; y < STRIP_H; y++)
            for (int x = 40; x < SCREEN_W - 40; x++)
                CHECK(strip[y * SCREEN_W + x] == shown[(BAND_Y + y) * SCREEN_W + x]);
        draw_strip(back, &theme, NULL);
        CHECK(memcmp(back, strip, sizeof(strip)) != 0);
    }
    skin_close();
}

static void bottom_screens_end_in_the_empty_slot(void)
{
    theme_t theme = skin_open();
    canvas_t screen = { shown, SCREEN_W, SCREEN_H };
    settings_t settings = { 0 };
    draw_strip(strip, &theme, NULL);
    for (int i = 0; i < 2; i++)
    {
        if (i)
            draw_message(&screen, &theme, "TITLE", "Some words.", "B BACK", "A PLAY");
        else
            draw_settings(&screen, &theme, &settings, ROW_PICO_LAUNCHER);
        bool left = false, right = false;
        for (int y = 0; y < STRIP_H; y++)
            for (int x = 0; x < SCREEN_W; x++)
            {
                bool same = shown[(BAND_Y + y) * SCREEN_W + x] == strip[y * SCREEN_W + x];
                CHECK(same || x < 78 || x >= 178);
                left |= !same && x < 78;
                right |= !same && x >= 178;
            }
        CHECK(left && right);
    }
    skin_close();
}

static void a_strip_comes_back_from_the_card(void)
{
    const char *root = temp_root();
    for (int i = 0; i < STRIP_PIXELS; i++)
        strip[i] = i * 7;
    CHECK(!strip_write(root, strip) && !strip_read(root, back));
    static uint8_t screens[STRIP_AT + STRIP_SIZE];
    memset(screens, 0x5a, sizeof(screens));
    put_bytes(root, STRIP_FILE, screens, STRIP_AT);
    CHECK(!strip_write(root, strip) && !strip_read(root, back));
    put_bytes(root, STRIP_FILE, screens, sizeof(screens));
    CHECK(strip_write(root, strip) && strip_read(root, back));
    CHECK(memcmp(strip, back, sizeof(strip)) == 0);
    size_t size;
    uint8_t *after = file_read(in_root(root, STRIP_FILE), &size);
    CHECK(size == sizeof(screens) && memcmp(after, screens, STRIP_AT) == 0);
    free(after);
    remove_tree(root);
}

static void loading_shows_an_empty_bar_and_the_seated_cart(void)
{
    static uint16_t shown[SCREEN_W * SCREEN_H], strip[STRIP_PIXELS];
    canvas_t screen = { shown, SCREEN_W, SCREEN_H };
    theme_t theme = skin_open();
    game_t game = { .system = SYSTEM_NDS, .title = "Game", .path = "Games/NDS/Game.nds" };
    draw_strip(strip, &theme, &game);
    draw_loading(&screen, &theme, &game);
    CHECK(memcmp(shown + BAND_Y * SCREEN_W, strip, sizeof(strip)) == 0);
    int middle = MENU_BAR_Y + MENU_BAR_H / 2;
    CHECK(shown[middle * SCREEN_W + MENU_BAR_X - 2] == shown[middle * SCREEN_W + MENU_BAR_X + MENU_BAR_W + 1]);
    CHECK(shown[middle * SCREEN_W + MENU_BAR_X - 2] != shown[middle * SCREEN_W + MENU_BAR_X - 1]);
    for (int x = MENU_BAR_X; x < MENU_BAR_X + MENU_BAR_W; x++)
        CHECK((shown[middle * SCREEN_W + x] & 0x7fff) != 0x7fff);
    bool written = false;
    for (int i = 60 * SCREEN_W; i < MENU_BAR_Y * SCREEN_W - SCREEN_W * 4; i++)
        written |= (shown[i] & 0x7fff) == 0x7fff;
    CHECK(written);
    skin_close();
}

int main(void)
{
    loading_shows_an_empty_bar_and_the_seated_cart();
    the_strip_is_the_end_of_the_insertion();
    bottom_screens_end_in_the_empty_slot();
    a_strip_comes_back_from_the_card();
    return 0;
}
