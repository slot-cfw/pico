#include "screens.h"

#include <stdio.h>
#include <string.h>

#include "motion.h"

#define WHITE COLOR(0xff, 0xff, 0xff)
#define FAINT COLOR(0x98, 0x94, 0x90)
#define KEY_INK COLOR(0x18, 0x10, 0x08)
#define LOW COLOR(0xe8, 0x48, 0x40)
#define CHARGED COLOR(0x70, 0xd0, 0x78)
#define EDGE 10
#define MENU_X 42
#define MENU_RIGHT 226
#define SPACE 1
#define CHIP_Y 166
#define TITLE_LINES 4

static const char *const volume_names[VOLUME_COUNT] = { "OFF", "LOW", "MEDIUM", "HIGH" };

void draw_table(canvas_t *canvas, const theme_t *theme)
{
    memcpy(canvas->pixels, theme->table->pixels, SCREEN_W * SCREEN_H * sizeof(uint16_t));
}

static void draw_battery(canvas_t *canvas, int x, int y, const status_t *status)
{
    int fill = status->battery >= 11 ? 7 : status->battery >= 6 ? 4 : 2;
    uint16_t color = status->charging ? CHARGED : fill == 2 ? LOW : WHITE;
    canvas_rect(canvas, x, y, 11, 1, WHITE);
    canvas_rect(canvas, x, y + 5, 11, 1, WHITE);
    canvas_rect(canvas, x, y, 1, 6, WHITE);
    canvas_rect(canvas, x + 10, y, 1, 6, WHITE);
    canvas_rect(canvas, x + 11, y + 2, 1, 2, WHITE);
    canvas_rect(canvas, x + 2, y + 2, fill, 2, color);
}

static void draw_status(canvas_t *canvas, const theme_t *theme, const status_t *status)
{
    char time[16];
    snprintf(time, sizeof(time), "%d:%02d", status->hour, status->minute);
    int middle = (BAND_Y + SCREEN_H) / 2 + 1;
    draw_battery(canvas, EDGE, middle - 3, status);
    canvas_text_spaced(canvas, theme->tiny, SCREEN_W - EDGE - spaced_width(theme->tiny, time, SPACE), middle - font_height(theme->tiny) / 2, time, WHITE, SPACE);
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
    draw_status(canvas, theme, status);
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
    draw_status(canvas, theme, status);
}

static int draw_chip(canvas_t *canvas, const theme_t *theme, int x, const char *hint)
{
    char key[8];
    const char *name = strchr(hint, ' ');
    snprintf(key, sizeof(key), "%.*s", (int)(name - hint), hint);
    int height = font_height(theme->tiny);
    int w = text_width(theme->tiny, key) + 4;
    canvas_rect(canvas, x, CHIP_Y + 1, w, height - 2, WHITE);
    canvas_text(canvas, theme->tiny, x + 2, CHIP_Y, key, KEY_INK);
    x += w + 3;
    canvas_text_spaced(canvas, theme->tiny, x, CHIP_Y, name + 1, WHITE, SPACE);
    return x + spaced_width(theme->tiny, name + 1, SPACE) + 14;
}

static void draw_chips(canvas_t *canvas, const theme_t *theme, const char *left, const char *right)
{
    int x = MENU_X;
    if (left)
        x = draw_chip(canvas, theme, x, left);
    if (right)
        draw_chip(canvas, theme, x, right);
}

static int row_y(const theme_t *theme, int row)
{
    return ROW_Y + row * ROW_STEP + (ROW_STEP - font_height(theme->small)) / 2;
}

static void draw_row(canvas_t *canvas, const theme_t *theme, int row, bool chosen, const char *name)
{
    int middle = ROW_Y + row * ROW_STEP + ROW_STEP / 2;
    for (int i = 0; chosen && i < 5; i++)
        canvas_rect(canvas, MENU_X - 12 + i, middle - 4 + i, 1, 9 - i * 2, WHITE);
    canvas_text_spaced(canvas, theme->small, MENU_X, row_y(theme, row), name, chosen ? WHITE : FAINT, SPACE);
}

static void draw_dark_table(canvas_t *canvas, const theme_t *theme)
{
    draw_table(canvas, theme);
    canvas_shade(canvas);
}

void draw_settings(canvas_t *canvas, const theme_t *theme, const settings_t *settings, int row)
{
    draw_dark_table(canvas, theme);
    draw_row(canvas, theme, ROW_VOLUME, row == ROW_VOLUME, "SOUND VOLUME");
    draw_row(canvas, theme, ROW_PICO_LAUNCHER, row == ROW_PICO_LAUNCHER, "OPEN PICO LAUNCHER");
    const char *value = volume_names[settings->volume];
    canvas_text_spaced(canvas, theme->small, MENU_RIGHT - spaced_width(theme->small, value, SPACE), row_y(theme, ROW_VOLUME), value, row == ROW_VOLUME ? WHITE : FAINT, SPACE);
    draw_chips(canvas, theme, "B BACK", row == ROW_PICO_LAUNCHER ? "A OPEN" : NULL);
}

void draw_message(canvas_t *canvas, const theme_t *theme, const char *title, const char *body, const char *left, const char *right)
{
    draw_dark_table(canvas, theme);
    canvas_text_spaced(canvas, theme->small, MENU_X, ROW_Y, title, WHITE, SPACE);
    canvas_text_lines(canvas, theme->small, MENU_X, ROW_Y + font_height(theme->small) + 6, MENU_RIGHT - MENU_X, 5, body, FAINT);
    draw_chips(canvas, theme, left, right);
}
