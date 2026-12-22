#pragma once

#include "art.h"
#include "carousel.h"
#include "face.h"

#define HELD_FACES 7

typedef struct
{
    const game_t *game;
    face_t face;
    unsigned used;
} held_face_t;

typedef struct
{
    const char *root;
    const font_t *fonts[FACE_SIZES];
    face_t plain[SYSTEM_COUNT];
    held_face_t held[HELD_FACES];
    unsigned clock;
    const game_t *art_game;
    bool art_found;
    art_t art;
} face_cache_t;

const face_t *face_cache_get(void *cache, const game_t *game);
const art_t *face_cache_art(void *cache, const game_t *game);
bool face_cache_load_next(face_cache_t *cache, const carousel_t *carousel);
bool art_cache_load(face_cache_t *cache, const carousel_t *carousel);
void face_cache_clear(face_cache_t *cache);
