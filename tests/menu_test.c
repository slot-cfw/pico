#include "check.h"
#include "menu.h"

#define GUARD 512
#define PIXELS (SCREEN_W * SCREEN_H)

static uint16_t memory[GUARD * 2 + PIXELS];
static uint16_t other[PIXELS];
static canvas_t screen = { memory + GUARD, SCREEN_W, SCREEN_H };
static canvas_t whole = { other, SCREEN_W, SCREEN_H };
static uint8_t wood[MENU_WOOD_SIZE];
static uint16_t picture[MENU_PICTURE_W * MENU_PICTURE_H];
static font_t tiny, small;
static menu_skin_t skin = { &tiny, &small, wood };

static menu_t opened(bool states, bool leave)
{
    menu_t menu;
    memset(&menu, 0xff, sizeof(menu));
    menu_open(&menu, states, leave, true);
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
    menu_open(&menu, true, true, true);
    CHECK(menu_keys(&menu, MENU_KEY_OTHER | MENU_KEY_A, MENU_KEY_A) == MENU_NOTHING);
    CHECK(menu_keys(&menu, MENU_KEY_OTHER, 0) == MENU_NOTHING);
    CHECK(menu_keys(&menu, 0, 0) == MENU_NOTHING);
    CHECK(menu_keys(&menu, MENU_KEY_A, MENU_KEY_A) == MENU_RESUME);
}

static void b_goes_back_one_step(void)
{
    menu_t menu = opened(true, true);
    menu.slots[1].used = true;
    go_to(&menu, MENU_LOAD);
    int row = menu.row;
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_LOAD);
    CHECK(press(&menu, MENU_KEY_RIGHT) == MENU_REDRAW);
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_ASK);
    CHECK(press(&menu, MENU_KEY_B) == MENU_REDRAW && menu.page == PAGE_LOAD && menu.slot == 1);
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
    CHECK(press(&menu, MENU_KEY_A) == MENU_NOTHING && menu.page == PAGE_LOAD);
}

static void loading_and_resetting_ask_first(void)
{
    menu_t menu = opened(true, true);
    menu.slots[0].used = true;
    go_to(&menu, MENU_LOAD);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_ASK);
    CHECK(press(&menu, MENU_KEY_A) == MENU_LOAD);
    menu = opened(true, true);
    go_to(&menu, MENU_RESET);
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_ASK);
    CHECK(press(&menu, MENU_KEY_B) == MENU_REDRAW && menu.page == PAGE_ROWS);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_A) == MENU_RESET);
}

static void loading_does_not_ask_when_turned_off(void)
{
    menu_t menu;
    menu_open(&menu, true, true, false);
    menu_keys(&menu, 0, 0);
    menu.slots[0].used = true;
    go_to(&menu, MENU_LOAD);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_A) == MENU_LOAD);
    press(&menu, MENU_KEY_B);
    go_to(&menu, MENU_SAVE);
    press(&menu, MENU_KEY_A);
    CHECK(press(&menu, MENU_KEY_A) == MENU_REDRAW && menu.page == PAGE_ASK);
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
    static const menu_action_t questions[] = { MENU_SAVE, MENU_LOAD, MENU_RESET };
    for (int page = PAGE_ROWS; page <= PAGE_ASK; page++)
        for (int i = 0; i < 4; i++)
        {
            menu.page = page;
            menu.row = menu.slot = i;
            menu.asking = questions[i % 3];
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
    for (size_t i = 0; i < sizeof(wood); i++)
        wood[i] = i * 37 + i / 251;
    for (int i = 0; i < GUARD; i++)
        memory[i] = memory[GUARD + PIXELS + i] = 0x1234;
    rows_follow_what_is_possible();
    nothing_happens_until_the_keys_are_released();
    b_goes_back_one_step();
    rows_wrap_and_the_grid_does_not();
    a_single_row_stays_put();
    saving_asks_only_over_a_used_slot();
    an_empty_slot_does_not_load();
    loading_and_resetting_ask_first();
    loading_does_not_ask_when_turned_off();
    quitting_does_not_ask();
    every_page_stays_on_the_canvas();
    moving_repaints_the_same_as_drawing_it_all();
    free(tiny_data);
    free(small_data);
    return 0;
}
