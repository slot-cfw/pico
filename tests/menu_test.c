#include "check.h"
#include "menu.h"

#define GUARD 512
#define PIXELS (SCREEN_W * SCREEN_H)

static uint16_t memory[GUARD * 2 + PIXELS];
static uint16_t other[PIXELS];
static canvas_t screen = { memory + GUARD, SCREEN_W, SCREEN_H };
static canvas_t whole = { other, SCREEN_W, SCREEN_H };
static uint16_t picture[MENU_PICTURE_W * MENU_PICTURE_H];
static uint16_t strip[STRIP_SIZE / 2];
static font_t tiny, small;
static menu_skin_t skin = { &tiny, &small, strip };

static menu_t opened(bool states, bool leave)
{
    menu_t menu;
    memset(&menu, 0xff, sizeof(menu));
    menu_open(&menu, states, leave);
    CHECK(menu_keys(&menu, 0, 0) == MENU_NOTHING);
    return menu;
}

static menu_action_t press(menu_t *menu, unsigned key)
{
    menu_action_t action = menu_keys(menu, key, key);
    menu_keys(menu, 0, 0);
    return action;
}

static void go_to(menu_t *menu, menu_action_t wanted)
{
    menu_action_t rows[8];
    int count = menu_rows(menu, rows);
    for (int i = 0; i < count; i++)
    {
        if (rows[menu->row] == wanted)
            return;
        CHECK(press(menu, MENU_KEY_DOWN) == MENU_REDRAW);
    }
    CHECK(false);
}

static void rows_follow_what_is_possible(void)
{
    static const struct
    {
        bool states, leave;
        int count;
        menu_action_t rows[5];
    } cases[] = {
        { true, true, 5, { MENU_RESUME, MENU_SAVE, MENU_LOAD, MENU_RESET, MENU_QUIT } },
        { false, true, 3, { MENU_RESUME, MENU_RESET, MENU_QUIT } },
        { true, false, 3, { MENU_RESUME, MENU_SAVE, MENU_LOAD } },
        { false, false, 1, { MENU_RESUME } },
    };
    for (int i = 0; i < 4; i++)
    {
        menu_t menu = opened(cases[i].states, cases[i].leave);
        menu_action_t rows[8];
        CHECK(menu_rows(&menu, rows) == cases[i].count);
        for (int row = 0; row < cases[i].count; row++)
            CHECK(rows[row] == cases[i].rows[row]);
    }
}

static void nothing_happens_until_the_keys_are_released(void)
{
    menu_t menu;
    menu_open(&menu, true, true);
    CHECK(menu_keys(&menu, MENU_KEY_OTHER | MENU_KEY_A, MENU_KEY_A) == MENU_NOTHING);
    CHECK(menu_keys(&menu, MENU_KEY_OTHER, 0) == MENU_NOTHING);
    CHECK(menu_keys(&menu, 0, 0) == MENU_NOTHING);
    CHECK(menu_keys(&menu, MENU_KEY_A, MENU_KEY_A) == MENU_RESUME);
}

static void b_goes_back_one_step(void)
{
    menu_t menu = opened(true, true);
    menu.slots[1].used = true;
    go_to(&menu, MENU_SAVE);
    int row = menu.row;
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_SAVE);
    CHECK(press(&menu, MENU_KEY_RIGHT) == MENU_REDRAW);
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_ASK);
    CHECK(press(&menu, MENU_KEY_B) == MENU_REDRAW && menu.page == PAGE_SAVE && menu.slot == 1);
    CHECK(press(&menu, MENU_KEY_B) == MENU_REDRAW && menu.page == PAGE_ROWS && menu.row == row);
    CHECK(press(&menu, MENU_KEY_B) == MENU_RESUME);
}

static void rows_wrap_and_the_grid_does_not(void)
{
    menu_t menu = opened(true, true);
    CHECK(press(&menu, MENU_KEY_UP) == MENU_REDRAW && menu.row == 4);
    CHECK(press(&menu, MENU_KEY_DOWN) == MENU_REDRAW && menu.row == 0);
    CHECK(press(&menu, MENU_KEY_LEFT) == MENU_NOTHING);
    go_to(&menu, MENU_SAVE);
    press(&menu, MENU_KEY_A);
    CHECK(menu.slot == 0);
    CHECK(press(&menu, MENU_KEY_LEFT) == MENU_NOTHING && menu.slot == 0);
    CHECK(press(&menu, MENU_KEY_UP) == MENU_NOTHING && menu.slot == 0);
    CHECK(press(&menu, MENU_KEY_RIGHT) == MENU_REDRAW && menu.slot == 1);
    CHECK(press(&menu, MENU_KEY_RIGHT) == MENU_NOTHING && menu.slot == 1);
    CHECK(press(&menu, MENU_KEY_DOWN) == MENU_REDRAW && menu.slot == 3);
    CHECK(press(&menu, MENU_KEY_DOWN) == MENU_NOTHING && menu.slot == 3);
    CHECK(press(&menu, MENU_KEY_LEFT) == MENU_REDRAW && menu.slot == 2);
}

static void a_single_row_stays_put(void)
{
    menu_t menu = opened(false, false);
    CHECK(press(&menu, MENU_KEY_DOWN) == MENU_NOTHING && menu.row == 0);
}

static void saving_asks_only_over_a_used_slot(void)
{
    menu_t menu = opened(true, true);
    go_to(&menu, MENU_SAVE);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_A) == MENU_SAVE && menu.slot == 0);
    menu.slots[0].used = true;
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_ASK);
    CHECK(press(&menu, MENU_KEY_A) == MENU_SAVE && menu.slot == 0);
}

static void an_empty_slot_does_not_load(void)
{
    menu_t menu = opened(true, true);
    go_to(&menu, MENU_LOAD);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_X) == MENU_NOTHING && menu.page == PAGE_LOAD);
}

static void loading_takes_x_and_does_not_ask(void)
{
    menu_t menu = opened(true, true);
    menu.slots[0].used = true;
    go_to(&menu, MENU_LOAD);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_A) == MENU_NOTHING && menu.page == PAGE_LOAD);
    CHECK(press(&menu, MENU_KEY_X) == MENU_LOAD);
}

static void x_only_loads(void)
{
    menu_t menu = opened(true, true);
    menu.slots[0].used = true;
    CHECK(press(&menu, MENU_KEY_X) == MENU_NOTHING && menu.page == PAGE_ROWS);
    go_to(&menu, MENU_SAVE);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_X) == MENU_NOTHING && menu.page == PAGE_SAVE);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_X) == MENU_NOTHING && menu.page == PAGE_ASK);
}

static void resetting_asks_first(void)
{
    menu_t menu = opened(true, true);
    go_to(&menu, MENU_RESET);
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_ASK);
    CHECK(press(&menu, MENU_KEY_B) == MENU_REDRAW && menu.page == PAGE_ROWS);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_A) == MENU_RESET);
}

static void quitting_does_not_ask(void)
{
    menu_t menu = opened(true, true);
    go_to(&menu, MENU_QUIT);
    CHECK(press(&menu, MENU_KEY_A) == MENU_QUIT);
}

static void guards_hold(void)
{
    for (int i = 0; i < GUARD; i++)
        CHECK(memory[i] == 0x1234 && memory[GUARD + PIXELS + i] == 0x1234);
}

static void every_page_stays_on_the_canvas(void)
{
    menu_t menu = opened(true, true);
    menu.slots[0] = (menu_slot_t){ true, true, 26, 12, 21, 14, 5, picture };
    menu.slots[1] = (menu_slot_t){ true, true, 99, 255, 255, 255, 255, NULL };
    menu.slots[2] = (menu_slot_t){ .used = true };
    static const menu_action_t questions[] = { MENU_SAVE, MENU_RESET };
    for (int page = PAGE_ROWS; page <= PAGE_ASK; page++)
        for (int i = 0; i < 4; i++)
        {
            menu.page = page;
            menu.row = menu.slot = i;
            menu.asking = questions[i % 2];
            draw_menu(&screen, &skin, &menu, NULL);
            guards_hold();
            for (int at = 0; at < PIXELS; at++)
                CHECK(screen.pixels[at] & OPAQUE);
        }
    draw_progress(&screen, &skin, "SAVING", -5);
    draw_progress(&screen, &skin, "SAVING", 500);
    draw_notice(&screen, &skin, "NOT SAVED", "The game was busy. Try again.");
    guards_hold();
}

static void moving_repaints_the_same_as_drawing_it_all(void)
{
    static const unsigned keys[] = { MENU_KEY_DOWN, MENU_KEY_A, MENU_KEY_RIGHT, MENU_KEY_DOWN, MENU_KEY_LEFT, MENU_KEY_UP, MENU_KEY_A, MENU_KEY_B, MENU_KEY_B, MENU_KEY_UP, MENU_KEY_UP };
    menu_t menu = opened(true, true);
    menu.slots[0] = (menu_slot_t){ true, true, 26, 12, 21, 14, 5, picture };
    draw_menu(&screen, &skin, &menu, NULL);
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++)
    {
        menu_t before = menu;
        CHECK(press(&menu, keys[i]) == MENU_REDRAW);
        draw_menu(&screen, &skin, &menu, &before);
        draw_menu(&whole, &skin, &menu, NULL);
        CHECK(memcmp(screen.pixels, whole.pixels, PIXELS * 2) == 0);
    }
}

static bool white(int x, int y)
{
    return whole.pixels[y * SCREEN_W + x] == COLOR(0xff, 0xff, 0xff);
}

static int first_white(int x, int step, int y, int h)
{
    for (; x >= 0 && x < SCREEN_W; x += step)
        for (int row = y; row < y + h; row++)
            if (white(x, row))
                return x;
    return -1;
}

static void background_is_black(void)
{
    menu_t menu = opened(true, true);
    for (int page = PAGE_ROWS; page <= PAGE_ASK; page++)
    {
        menu.page = page;
        draw_menu(&whole, &skin, &menu, NULL);
        for (int x = 0; x < SCREEN_W; x++)
            CHECK(whole.pixels[x] == OPAQUE && whole.pixels[(BAND_Y - 1) * SCREEN_W + x] == OPAQUE);
    }
    draw_notice(&whole, &skin, "SAVING", "");
    for (int x = 0; x < SCREEN_W; x++)
        CHECK(whole.pixels[x] == OPAQUE);
}

static void problems_are_centered_and_say_how_to_go_on(void)
{
    static const char lines[] = "First line of the reason\nand a second one.";
    draw_problem(&screen, &skin, &small, "CAN'T LOAD STATE", lines, true);
    draw_problem(&whole, &skin, &small, "CAN'T LOAD STATE", lines, false);
    guards_hold();
    int changed = 0;
    for (int at = 0; at < PIXELS; at++)
    {
        CHECK(whole.pixels[at] & OPAQUE);
        if (screen.pixels[at] == whole.pixels[at])
            continue;
        changed++;
        CHECK(at / SCREEN_W > 120 && at / SCREEN_W < BAND_Y);
    }
    CHECK(changed > 0);
    for (int y = 20; y < 120; y++)
    {
        int left = 0, right = SCREEN_W - 1;
        while (left < SCREEN_W && whole.pixels[y * SCREEN_W + left] == OPAQUE)
            left++;
        while (right >= 0 && whole.pixels[y * SCREEN_W + right] == OPAQUE)
            right--;
        CHECK(left == SCREEN_W || (left > 8 && right < SCREEN_W - 8));
    }
    CHECK(memcmp(whole.pixels + BAND_Y * SCREEN_W, strip, sizeof(strip)) == 0);
}

static void rows_are_centered(void)
{
    menu_t menu = opened(true, true);
    menu.row = 2;
    draw_menu(&whole, &skin, &menu, NULL);
    int left = -1;
    int right = first_white(SCREEN_W - 1, -1, 20, BAND_Y - 20);
    for (int x = 0; x < SCREEN_W && left < 0; x++)
        for (int y = 20; y < BAND_Y; y++)
            if (whole.pixels[y * SCREEN_W + x] == COLOR(0x98, 0x94, 0x90))
                left = x;
    int widest = 0;
    static const char *const names[] = { "RESUME", "SAVE STATE", "LOAD STATE", "RESET GAME", "EXIT GAME" };
    for (int i = 0; i < 5; i++)
        if (spaced_width(&small, names[i], 1) > widest)
            widest = spaced_width(&small, names[i], 1);
    CHECK(left >= (SCREEN_W - widest) / 2 && left <= (SCREEN_W - widest) / 2 + 2);
    CHECK(right > SCREEN_W / 2 && right <= (SCREEN_W + widest) / 2);
}

static void short_menus_sit_in_the_middle(void)
{
    menu_t menu = opened(false, false);
    draw_menu(&whole, &skin, &menu, NULL);
    int top = -1, bottom = -1;
    for (int y = 0; y < BAND_Y; y++)
        for (int x = 0; x < SCREEN_W; x++)
            if (white(x, y))
            {
                top = top < 0 ? y : top;
                bottom = y;
            }
    int off = top + bottom - BAND_Y;
    CHECK(top > 0 && off >= -4 && off <= 4);
}

static void battery_and_clock_sit_in_the_corners(void)
{
    menu_t menu = opened(true, true);
    for (int page = PAGE_ROWS; page <= PAGE_ASK; page++)
    {
        menu.page = page;
        menu.asking = MENU_RESET;
        menu.status = (status_t){ -1, -1, -1, false };
        draw_menu(&whole, &skin, &menu, NULL);
        CHECK(first_white(0, 1, 2, 14) == -1 || first_white(0, 1, 2, 14) > 60);
        menu.status = (status_t){ 14, 5, 15, false };
        draw_menu(&whole, &skin, &menu, NULL);
        int left = first_white(0, 1, 2, 14);
        int right = first_white(SCREEN_W - 1, -1, 2, 14);
        CHECK(left >= 6 && left <= 12);
        CHECK(right >= SCREEN_W - 13 && right < SCREEN_W - 6);
    }
}

static void the_footer_keeps_the_seated_cart(void)
{
    menu_t menu = opened(true, true);
    static const menu_action_t questions[] = { MENU_SAVE, MENU_RESET };
    for (int page = PAGE_ROWS; page <= PAGE_ASK; page++)
        for (int i = 0; i < 2; i++)
        {
            menu.page = page;
            menu.asking = questions[i];
            draw_menu(&whole, &skin, &menu, NULL);
            bool left = false, right = false;
            for (int y = 0; y < STRIP_H; y++)
                for (int x = 0; x < SCREEN_W; x++)
                {
                    bool same = whole.pixels[(BAND_Y + y) * SCREEN_W + x] == strip[y * SCREEN_W + x];
                    CHECK(same || x < 78 || x >= 178);
                    left |= !same && x < 78;
                    right |= !same && x >= 178;
                }
            CHECK(left && right);
        }
}

static void without_a_strip_the_footer_is_left_alone(void)
{
    menu_t menu = opened(true, true);
    menu_skin_t bare = { &tiny, &small, NULL };
    draw_menu(&whole, &skin, &menu, NULL);
    for (int i = 0; i < PIXELS; i++)
        screen.pixels[i] = i < BAND_Y * SCREEN_W ? 0 : strip[i - BAND_Y * SCREEN_W];
    draw_menu(&screen, &bare, &menu, NULL);
    CHECK(memcmp(screen.pixels, whole.pixels, PIXELS * 2) == 0);
    guards_hold();
}

static void a_new_minute_repaints_the_same_as_drawing_it_all(void)
{
    menu_t menu = opened(true, true);
    for (int page = PAGE_ROWS; page <= PAGE_ASK; page++)
    {
        menu.page = page;
        menu.asking = MENU_RESET;
        menu.status = (status_t){ 23, 59, 15, true };
        draw_menu(&screen, &skin, &menu, NULL);
        menu_t before = menu;
        menu.status = (status_t){ 0, 0, 3, false };
        draw_menu(&screen, &skin, &menu, &before);
        draw_menu(&whole, &skin, &menu, NULL);
        CHECK(memcmp(screen.pixels, whole.pixels, PIXELS * 2) == 0);
    }
}

static void dates_read_like_slot(void)
{
    char text[MENU_WHEN_SIZE];
    menu_slot_t slot = { true, true, 26, 12, 21, 14, 5, NULL };
    menu_when(&slot, text);
    CHECK(strcmp(text, "DEC 21 14:05") == 0);
    slot.day = 3;
    menu_when(&slot, text);
    CHECK(strcmp(text, "DEC 3 14:05") == 0);
    slot.month = 13;
    menu_when(&slot, text);
    CHECK(text[0] == 0);
}

static void *load_font(const char *path, font_t *font)
{
    FILE *file = fopen(path, "rb");
    CHECK(file);
    void *data = malloc(1 << 17);
    CHECK(font_open(font, data, fread(data, 1, 1 << 17, file)));
    fclose(file);
    return data;
}

int main(void)
{
    void *tiny_data = load_font("launcher/arm9/data/font_tiny.bin", &tiny);
    void *small_data = load_font("launcher/arm9/data/font_small.bin", &small);
    for (size_t i = 0; i < sizeof(strip) / 2; i++)
        strip[i] = OPAQUE | (i * 29 & 0x3fff);
    for (int i = 0; i < GUARD; i++)
        memory[i] = memory[GUARD + PIXELS + i] = 0x1234;
    rows_follow_what_is_possible();
    nothing_happens_until_the_keys_are_released();
    b_goes_back_one_step();
    rows_wrap_and_the_grid_does_not();
    a_single_row_stays_put();
    saving_asks_only_over_a_used_slot();
    an_empty_slot_does_not_load();
    loading_takes_x_and_does_not_ask();
    x_only_loads();
    resetting_asks_first();
    quitting_does_not_ask();
    every_page_stays_on_the_canvas();
    moving_repaints_the_same_as_drawing_it_all();
    background_is_black();
    problems_are_centered_and_say_how_to_go_on();
    rows_are_centered();
    dates_read_like_slot();
    short_menus_sit_in_the_middle();
    battery_and_clock_sit_in_the_corners();
    the_footer_keeps_the_seated_cart();
    without_a_strip_the_footer_is_left_alone();
    a_new_minute_repaints_the_same_as_drawing_it_all();
    free(tiny_data);
    free(small_data);
    return 0;
}
