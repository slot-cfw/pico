#pragma once

#include "carousel.h"
#include "face.h"

#define HELD_SMALL 9
#define HELD_LARGE 2

typedef struct
{
    const game_t *game;
    uint16_t *pixels;
    image_t image;
    unsigned used;
} held_face_t;

typedef struct
{
    const char *root;
    const font_t *fonts[2];
    image_t plain[SYSTEM_COUNT][2];
    held_face_t held[HELD_SMALL + HELD_LARGE];
    unsigned clock;
} face_cache_t;

const image_t *face_cache_get(void *cache, const game_t *game, face_size_t size);
bool face_cache_load_next(face_cache_t *cache, const carousel_t *carousel);
void face_cache_clear(face_cache_t *cache);
