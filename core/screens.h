#pragma once

#include "art.h"
#include "canvas.h"
#include "carousel.h"
#include "face.h"
#include "status.h"

typedef const face_t *(*face_source_t)(void *context, const game_t *game);
typedef const art_t *(*art_source_t)(void *context, const game_t *game);

typedef enum
{
    SLOT_CART,
    SLOT_CARD,
    SLOT_COUNT,
} slot_t;

typedef enum
{
    SLOT_BACK,
    SLOT_FRONT,
    SLOT_LAYERS,
} slot_layer_t;

typedef struct
{
    const font_t *tiny, *small, *large;
    const image_t *table;
    const image_t *slot[SLOT_COUNT][SLOT_LAYERS];
    face_source_t face;
    art_source_t art;
    void *context;
} theme_t;

void draw_table(canvas_t *canvas, const theme_t *theme);
void draw_strip(uint16_t *pixels, const theme_t *theme, const game_t *game);
void draw_carousel_top(canvas_t *canvas, const theme_t *theme, const carousel_t *carousel, const status_t *status);
void draw_carousel_bottom(canvas_t *canvas, const theme_t *theme, const carousel_t *carousel, const status_t *status);
void draw_settings(canvas_t *canvas, const theme_t *theme, const settings_t *settings, int row);
void draw_loading(canvas_t *canvas, const theme_t *theme, const game_t *game);
void draw_message(canvas_t *canvas, const theme_t *theme, const char *title, const char *body, const char *left, const char *right);
