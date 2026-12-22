#pragma once

#include "canvas.h"
#include "carousel.h"
#include "face.h"

#define BACKGROUND COLOR(0x1a, 0x1a, 0x1d)

typedef struct
{
    int hour, minute;
    int battery;
    bool charging;
} status_t;

typedef const image_t *(*face_source_t)(void *context, const game_t *game, face_size_t size);

typedef struct
{
    const font_t *small, *large;
    face_source_t face;
    void *context;
} theme_t;

void draw_carousel_top(canvas_t *canvas, const theme_t *theme, const carousel_t *carousel, const status_t *status);
void draw_carousel_bottom(canvas_t *canvas, const theme_t *theme, const carousel_t *carousel);
void draw_settings(canvas_t *canvas, const theme_t *theme, const settings_t *settings, int row);
void draw_message(canvas_t *canvas, const theme_t *theme, const char *title, const char *body, const char *left, const char *right);
