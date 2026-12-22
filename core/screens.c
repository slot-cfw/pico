#include "screens.h"

#include <string.h>

#include "menu.h"
#include "motion.h"

#define WHITE COLOR(0xff, 0xff, 0xff)
#define FAINT COLOR(0x98, 0x94, 0x90)
#define STATUS_Y ((BAND_Y + SCREEN_H) / 2 + 1)
#define MENU_X 30
#define MENU_RIGHT (SCREEN_W - MENU_X)
#define SPACE 1
#define TITLE_LINES 4
#define MESSAGE_Y 52
#define LOADING_Y 74

static const char *const row_names[ROW_TOTAL] = {
    [ROW_EJECT_GBC] = "SAVE ON EJECT GBC",
    [ROW_EJECT_GB] = "SAVE ON EJECT GB",
    [ROW_SCREEN_SIZE] = "GB/GBC SCREEN",
    [ROW_EXPERIMENTAL] = "EXPERIMENTAL SETTINGS",
    [ROW_PICO_LAUNCHER] = "OPEN PICO LAUNCHER",
    [ROW_NDS_STATES] = "NDS STATES",
};

void draw_table(canvas_t *canvas, const theme_t *theme)
{
    memcpy(canvas->pixels, theme->table->pixels, SCREEN_W * SCREEN_H * sizeof(uint16_t));
}

static void draw_cart(canvas_t *canvas, const theme_t *theme, const game_t *game, const place_t *place)
{
    const face_t *face = theme->face(theme->context, game);
    const image_t *side = &face->image[FACE_SIDE];
    const image_t *image = place->w <= side->w ? side : &face->image[FACE_MIDDLE];
    canvas_image_scaled(canvas, image, place->x, place->y, place->w, place->h, place->level);
}

static void draw_slot(canvas_t *canvas, const theme_t *theme, slot_t slot, slot_layer_t layer)
{
    canvas_image(canvas, theme->slot[slot][layer], 0, BAND_Y);
}

void draw_strip(uint16_t *pixels, const theme_t *theme, const game_t *game)
{
    canvas_t canvas = { pixels, SCREEN_W, STRIP_H };
    slot_t slot = game && game->system == SYSTEM_NDS ? SLOT_CARD : SLOT_CART;
    canvas_image(&canvas, theme->table, 0, -BAND_Y);
    canvas_image(&canvas, theme->slot[slot][SLOT_BACK], 0, 0);
    if (game)
    {
        place_t place = motion_seated(game->system);
        place.y -= BAND_Y;
        draw_cart(&canvas, theme, game, &place);
    }
    canvas_image(&canvas, theme->slot[slot][SLOT_FRONT], 0, 0);
}

static void draw_title(canvas_t *canvas, const theme_t *theme, const char *title, int x, int w)
{
    static uint16_t none[1];
    canvas_t dry = { none, 0, 0 };
    const font_t *font = theme->large;
    int lines = canvas_text_box(&dry, font, x, 0, w, TITLE_LINES + 1, title, WHITE);
    if (lines > TITLE_LINES)
    {
        font = theme->small;
        lines = canvas_text_box(&dry, font, x, 0, w, TITLE_LINES, title, WHITE);
    }
    canvas_text_box(canvas, font, x, (BAND_Y - lines * font_height(font)) / 2, w, lines, title, WHITE);
}

static void draw_art(canvas_t *canvas, const theme_t *theme, const game_t *game)
{
    const art_t *art = theme->art(theme->context, game);
    if (!art)
    {
        draw_title(canvas, theme, game->title, MENU_X, SCREEN_W - 2 * MENU_X);
        return;
    }
    if (art->box.w)
        canvas_image(canvas, &art->box, art->box_x, art->box_y);
    if (art->logo.w)
        canvas_image(canvas, &art->logo, art->logo_x, art->logo_y);
    else
        draw_title(canvas, theme, game->title, art->column_x, art->column_w);
}

void draw_carousel_top(canvas_t *canvas, const theme_t *theme, const carousel_t *carousel, const status_t *status)
{
    draw_table(canvas, theme);
    const game_t *game = carousel_game(carousel, 0);
    place_t card = motion_top(carousel);
    if (game && !card.shown)
        draw_art(canvas, theme, game);
    draw_slot(canvas, theme, SLOT_CARD, SLOT_BACK);
    if (game && card.shown)
        draw_cart(canvas, theme, game, &card);
    draw_slot(canvas, theme, SLOT_CARD, SLOT_FRONT);
    draw_status(canvas, theme->tiny, status, STATUS_Y);
}

void draw_carousel_bottom(canvas_t *canvas, const theme_t *theme, const carousel_t *carousel, const status_t *status)
{
    const game_t *game = carousel_game(carousel, 0);
    if (!game)
    {
        draw_message(canvas, theme, "NO GAMES YET", "Put games in Games/NDS, Games/GBA, Games/GBC or Games/GB on the card.", "START SETTINGS", NULL);
        return;
    }
    draw_table(canvas, theme);
    static const int order[] = { -2, 2, -1, 1 };
    for (int i = 0; i < 4; i++)
    {
        const game_t *beside = carousel_game(carousel, order[i]);
        place_t place = motion_bottom(carousel, order[i]);
        if (beside && place.shown)
            draw_cart(canvas, theme, beside, &place);
    }
    draw_slot(canvas, theme, SLOT_CART, SLOT_BACK);
    place_t middle = motion_bottom(carousel, 0);
    if (middle.shown)
        draw_cart(canvas, theme, game, &middle);
    draw_slot(canvas, theme, SLOT_CART, SLOT_FRONT);
    draw_status(canvas, theme->tiny, status, STATUS_Y);
}

static int row_y(const theme_t *theme, int row)
{
    return settings_row_y(row) + (ROW_STEP - font_height(theme->small)) / 2;
}

static void draw_row(canvas_t *canvas, const theme_t *theme, int row, bool chosen, const char *name)
{
    int middle = settings_row_y(row) + ROW_STEP / 2;
    for (int i = 0; chosen && i < 5; i++)
        canvas_rect(canvas, MENU_X - 12 + i, middle - 4 + i, 1, 9 - i * 2, WHITE);
    canvas_text_spaced(canvas, theme->small, MENU_X, row_y(theme, row), name, chosen ? WHITE : FAINT, SPACE);
}

static void draw_dark_table(canvas_t *canvas, const theme_t *theme)
{
    draw_table(canvas, theme);
    canvas_shade(canvas);
    draw_strip(canvas->pixels + BAND_Y * SCREEN_W, theme, NULL);
}

void draw_settings(canvas_t *canvas, const theme_t *theme, const settings_t *settings, int row)
{
    draw_dark_table(canvas, theme);
    bool experimental = row >= ROW_COUNT;
    if (experimental)
    {
        const char *title = row_names[ROW_EXPERIMENTAL];
        canvas_text_spaced(canvas, theme->small, (SCREEN_W - spaced_width(theme->small, title, SPACE)) / 2, row_y(theme, 0), title, WHITE, SPACE);
    }
    for (int i = experimental ? ROW_COUNT : 0; i < (experimental ? ROW_TOTAL : ROW_COUNT); i++)
    {
        draw_row(canvas, theme, i, row == i, row_names[i]);
        const char *value = settings_value(settings, i);
        canvas_text_spaced(canvas, theme->small, MENU_RIGHT - spaced_width(theme->small, value, SPACE), row_y(theme, i), value, row == i ? WHITE : FAINT, SPACE);
    }
    canvas_hints(canvas, theme->tiny, "B BACK", row == ROW_PICO_LAUNCHER || row == ROW_EXPERIMENTAL ? "A OPEN" : NULL);
}

void draw_loading(canvas_t *canvas, const theme_t *theme, const game_t *game)
{
    const char *title = "LOADING";
    draw_table(canvas, theme);
    canvas_shade(canvas);
    draw_strip(canvas->pixels + BAND_Y * SCREEN_W, theme, game);
    canvas_text_spaced(canvas, theme->small, (SCREEN_W - spaced_width(theme->small, title, SPACE)) / 2, LOADING_Y, title, WHITE, SPACE);
    canvas_rect(canvas, MENU_BAR_X - 2, MENU_BAR_Y - 2, MENU_BAR_W + 4, 1, FAINT);
    canvas_rect(canvas, MENU_BAR_X - 2, MENU_BAR_Y + MENU_BAR_H + 1, MENU_BAR_W + 4, 1, FAINT);
    canvas_rect(canvas, MENU_BAR_X - 2, MENU_BAR_Y - 2, 1, MENU_BAR_H + 4, FAINT);
    canvas_rect(canvas, MENU_BAR_X + MENU_BAR_W + 1, MENU_BAR_Y - 2, 1, MENU_BAR_H + 4, FAINT);
}

void draw_message(canvas_t *canvas, const theme_t *theme, const char *title, const char *body, const char *left, const char *right)
{
    draw_dark_table(canvas, theme);
    canvas_text_spaced(canvas, theme->small, (SCREEN_W - spaced_width(theme->small, title, SPACE)) / 2, MESSAGE_Y, title, WHITE, SPACE);
    canvas_text_box(canvas, theme->small, MENU_X, MESSAGE_Y + font_height(theme->small) + 6, MENU_RIGHT - MENU_X, 5, body, FAINT);
    canvas_hints(canvas, theme->tiny, left, right);
}
