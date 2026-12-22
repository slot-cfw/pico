#include "screens.h"

#include <stdio.h>
#include <string.h>

#define TEXT COLOR(0xf0, 0xee, 0xea)
#define FAINT COLOR(0x98, 0x96, 0x94)
#define RAISED COLOR(0x30, 0x30, 0x36)
#define LOW COLOR(0xe0, 0x50, 0x48)
#define CHARGED COLOR(0x68, 0xc0, 0x70)
#define EDGE 8
#define HEADER_Y 4
#define LARGE_CART_Y 88
#define TITLE_Y 156
#define LINE_W (SCREEN_W - 2 * EDGE)
#define VALUE_LEFT 136

static const char *const volume_names[VOLUME_COUNT] = { "Off", "Low", "Medium", "High" };

static void draw_right(canvas_t *canvas, const font_t *font, int right, int y, const char *text, uint16_t color)
{
    canvas_text(canvas, font, right - text_width(font, text), y, text, color);
}

static void draw_footer(canvas_t *canvas, const theme_t *theme, const char *left, const char *right)
{
    if (left)
        canvas_text(canvas, theme->small, EDGE, FOOTER_Y, left, FAINT);
    if (right)
        draw_right(canvas, theme->small, SCREEN_W - EDGE, FOOTER_Y, right, FAINT);
}

static void draw_battery(canvas_t *canvas, int x, int y, const status_t *status)
{
    int bars = status->battery >= 11 ? 3 : status->battery >= 6 ? 2 : 1;
    uint16_t color = status->charging ? CHARGED : bars == 1 ? LOW : TEXT;
    canvas_rect(canvas, x, y, 17, 9, FAINT);
    canvas_rect(canvas, x + 1, y + 1, 15, 7, BACKGROUND);
    canvas_rect(canvas, x + 17, y + 3, 2, 3, FAINT);
    for (int i = 0; i < bars; i++)
        canvas_rect(canvas, x + 2 + i * 4 + i / 2, y + 2, 4, 5, color);
}

static void draw_status(canvas_t *canvas, const theme_t *theme, const status_t *status)
{
    char time[16];
    snprintf(time, sizeof(time), "%d:%02d", status->hour, status->minute);
    int y = HEADER_Y + (font_height(theme->small) - 9) / 2;
    draw_battery(canvas, SCREEN_W - EDGE - 19, y, status);
    draw_right(canvas, theme->small, SCREEN_W - EDGE - 25, HEADER_Y, time, TEXT);
}

static void draw_cart(canvas_t *canvas, const theme_t *theme, const game_t *game, face_size_t size, int x, int y, bool dimmed)
{
    const image_t *image = theme->face(theme->context, game, size);
    if (image)
        canvas_image(canvas, image, x - image->w / 2, y - image->h / 2, dimmed);
}

void draw_carousel_top(canvas_t *canvas, const theme_t *theme, const carousel_t *carousel, const status_t *status)
{
    canvas_clear(canvas, BACKGROUND);
    draw_status(canvas, theme, status);
    const game_t *game = carousel_game(carousel, 0);
    if (!game)
        return;
    canvas_text(canvas, theme->small, EDGE, HEADER_Y, system_name(game->system), TEXT);
    const font_t *font = text_width(theme->large, game->title) <= LINE_W ? theme->large : theme->small;
    canvas_text_box(canvas, font, EDGE, TITLE_Y, LINE_W, font == theme->large ? 1 : 2, game->title, TEXT);
    int up = game->system == SYSTEM_NDS ? carousel_travel(carousel, LARGE_CART_Y + SCREEN_H / 2) : 0;
    draw_cart(canvas, theme, game, FACE_LARGE, MIDDLE_X, LARGE_CART_Y - up, false);
}

void draw_carousel_bottom(canvas_t *canvas, const theme_t *theme, const carousel_t *carousel)
{
    const game_t *game = carousel_game(carousel, 0);
    if (!game)
    {
        draw_message(canvas, theme, "No games yet", "Put games in Games/NDS, Games/GBA, Games/GBC or Games/GB on the card.", "Settings", NULL);
        return;
    }
    canvas_clear(canvas, BACKGROUND);
    draw_footer(canvas, theme, "Settings", "A Play");
    for (int offset = -2; offset <= 2; offset++)
    {
        const game_t *beside = offset ? carousel_game(carousel, offset) : NULL;
        int x = MIDDLE_X + offset * CART_SPACING + carousel->slide;
        if (beside && x > -CART_SPACING / 2 && x < SCREEN_W + CART_SPACING / 2)
            draw_cart(canvas, theme, beside, FACE_SMALL, x, SMALL_CART_Y, true);
    }
    int down = game->system == SYSTEM_NDS ? 0 : carousel_travel(carousel, SCREEN_H - SMALL_CART_Y + SCREEN_H / 4);
    draw_cart(canvas, theme, game, FACE_SMALL, MIDDLE_X + carousel->slide, SMALL_CART_Y + down, false);
}

static void draw_row(canvas_t *canvas, const theme_t *theme, int row, bool chosen, const char *name)
{
    int y = ROW_Y + row * ROW_STEP;
    if (chosen)
        canvas_rect(canvas, EDGE, y, LINE_W, ROW_STEP - 6, RAISED);
    canvas_text(canvas, theme->small, EDGE * 2, y + (ROW_STEP - 6 - font_height(theme->small)) / 2, name, chosen ? TEXT : FAINT);
}

void draw_settings(canvas_t *canvas, const theme_t *theme, const settings_t *settings, int row)
{
    canvas_clear(canvas, BACKGROUND);
    canvas_text(canvas, theme->large, EDGE * 2, EDGE, "Settings", TEXT);
    draw_row(canvas, theme, ROW_VOLUME, row == ROW_VOLUME, "Sound volume");
    draw_row(canvas, theme, ROW_PICO_LAUNCHER, row == ROW_PICO_LAUNCHER, "Open Pico Launcher");
    int y = ROW_Y + (ROW_STEP - 6 - font_height(theme->small)) / 2;
    int w = SCREEN_W - EDGE * 2 - VALUE_LEFT;
    canvas_text_box(canvas, theme->small, VALUE_LEFT, y, w, 1, volume_names[settings->volume], TEXT);
    if (settings->volume > VOLUME_OFF)
        canvas_text(canvas, theme->small, VALUE_LEFT, y, "<", TEXT);
    if (settings->volume < VOLUME_HIGH)
        draw_right(canvas, theme->small, VALUE_LEFT + w, y, ">", TEXT);
    draw_footer(canvas, theme, "B Back", row == ROW_PICO_LAUNCHER ? "A Open" : NULL);
}

void draw_message(canvas_t *canvas, const theme_t *theme, const char *title, const char *body, const char *left, const char *right)
{
    canvas_clear(canvas, BACKGROUND);
    int y = 40;
    y += canvas_text_box(canvas, theme->large, EDGE * 2, y, SCREEN_W - EDGE * 4, 2, title, TEXT) * font_height(theme->large) + 8;
    canvas_text_box(canvas, theme->small, EDGE * 2, y, SCREEN_W - EDGE * 4, 5, body, FAINT);
    draw_footer(canvas, theme, left, right);
}
