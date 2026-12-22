#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "canvas.h"
#include "library.h"

typedef struct
{
    image_t box, logo;
    int box_x, box_y, logo_x, logo_y;
    int column_x, column_w;
    void *memory;
} art_t;

void *card_file(const char *root, const char *folder, const char *ending, const game_t *game, size_t most, size_t *size);
bool image_parse(const void *data, size_t size, image_t *image);
bool art_load(const char *root, const game_t *game, art_t *art);
void art_free(art_t *art);
