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
    FACE_SMALL,
    FACE_LARGE,
} face_size_t;

bool face_parse(const void *data, size_t size, face_size_t which, image_t *image);
uint16_t *face_load(const char *root, const game_t *game, face_size_t which, image_t *image);
void banner_read(const char *rom_path, banner_t *banner);
uint16_t *face_plain(const image_t *plain, const font_t *font, const game_t *game, const banner_t *banner, image_t *image);
