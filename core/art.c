#include "art.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IMAGE_HEADER 8
#define ART_HEADER 24
#define SCREEN_BYTES (SCREEN_W * SCREEN_H * 2)

static int half(const uint8_t *data)
{
    return data[0] | data[1] << 8;
}

void *card_file(const char *root, const char *folder, const char *ending, const game_t *game, size_t most, size_t *size)
{
    char path[512];
    if (snprintf(path, sizeof(path), "%s/_slot/%s/%s/%s.%s", root, folder, system_folder(game->system), game->stem, ending) >= (int)sizeof(path))
        return NULL;
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    void *data = length > 0 && (size_t)length <= most ? malloc(length) : NULL;
    if (data && fread(data, 1, length, file) != (size_t)length)
    {
        free(data);
        data = NULL;
    }
    fclose(file);
    *size = length;
    return data;
}

bool image_parse(const void *data, size_t size, image_t *image)
{
    const uint8_t *bytes = data;
    if (size < IMAGE_HEADER || memcmp(bytes, "SLI1", 4) != 0)
        return false;
    int w = half(bytes + 4);
    int h = half(bytes + 6);
    if (w == 0 || h == 0 || w > SCREEN_W || h > SCREEN_H || size != IMAGE_HEADER + (size_t)w * h * 2)
        return false;
    *image = (image_t){ .w = w, .h = h, .pixels = (const uint16_t *)(bytes + IMAGE_HEADER) };
    return true;
}

static bool parse(const uint8_t *data, size_t size, art_t *art)
{
    if (size < ART_HEADER || memcmp(data, "SLA1", 4) != 0)
        return false;
    int value[10];
    for (int i = 0; i < 10; i++)
        value[i] = half(data + 4 + i * 2);
    for (int i = 0; i < 8; i += 4)
        if (value[i] + value[i + 2] > SCREEN_W || value[i + 1] + value[i + 3] > SCREEN_H)
            return false;
    size_t box = value[2] * value[3];
    size_t logo = value[6] * value[7];
    if (box + logo == 0 || value[8] + value[9] > SCREEN_W || size != ART_HEADER + (box + logo) * 2)
        return false;
    const uint16_t *pixels = (const uint16_t *)(data + ART_HEADER);
    art->box_x = value[0];
    art->box_y = value[1];
    art->box = (image_t){ .w = value[2], .h = value[3], .pixels = pixels };
    art->logo_x = value[4];
    art->logo_y = value[5];
    art->logo = (image_t){ .w = value[6], .h = value[7], .pixels = pixels + box };
    art->column_x = value[8];
    art->column_w = value[9];
    return true;
}

bool art_load(const char *root, const game_t *game, art_t *art)
{
    memset(art, 0, sizeof(*art));
    size_t size;
    art->memory = card_file(root, "art", "sla", game, ART_HEADER + 2 * SCREEN_BYTES, &size);
    if (art->memory && parse(art->memory, size, art))
        return true;
    art_free(art);
    return false;
}

void art_free(art_t *art)
{
    free(art->memory);
    memset(art, 0, sizeof(*art));
}
