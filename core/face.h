#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "canvas.h"
#include "library.h"

#define ICON_SIDE 32

typedef struct
{
    bool valid;
    uint16_t icon[ICON_SIDE * ICON_SIDE];
    char title[128];
} banner_t;

typedef enum
{
    FACE_SIDE,
    FACE_MIDDLE,
    FACE_SIZES,
} face_size_t;

typedef struct
{
    image_t image[FACE_SIZES];
    void *memory;
} face_t;

bool face_parse(const void *data, size_t size, face_t *face);
bool face_load(const char *root, const game_t *game, face_t *face);
bool face_plain(const face_t *plain, const font_t *const fonts[FACE_SIZES], const game_t *game, const banner_t *banner, face_t *face);
void face_free(face_t *face);
void banner_read(const char *rom_path, banner_t *banner);
