#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SCREEN_W 256
#define SCREEN_H 192
#define OPAQUE 0x8000
#define COLOR(r, g, b) (uint16_t)(OPAQUE | (r) >> 3 | (g) >> 3 << 5 | (b) >> 3 << 10)

typedef struct
{
    uint16_t *pixels;
    int w, h;
} canvas_t;

typedef struct
{
    int w, h;
    int label_x, label_y, label_w, label_h;
    const uint16_t *pixels;
} image_t;

typedef struct
{
    const uint8_t *data;
    size_t size;
} font_t;

void canvas_clear(canvas_t *canvas, uint16_t color);
void canvas_rect(canvas_t *canvas, int x, int y, int w, int h, uint16_t color);
void canvas_image(canvas_t *canvas, const image_t *image, int x, int y, bool dimmed);
bool font_open(font_t *font, const void *data, size_t size);
int font_height(const font_t *font);
int text_width(const font_t *font, const char *text);
void canvas_text(canvas_t *canvas, const font_t *font, int x, int y, const char *text, uint16_t color);
int canvas_text_box(canvas_t *canvas, const font_t *font, int x, int y, int w, int max_lines, const char *text, uint16_t color);
