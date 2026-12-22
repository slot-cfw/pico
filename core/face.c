#include "face.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FACE_HEADER 28
#define ROM_BANNER_AT 0x68
#define BANNER_ICON 0x20
#define BANNER_PALETTE 0x220
#define BANNER_ENGLISH 0x340
#define BANNER_END 0x440
#define INK COLOR(0x20, 0x1e, 0x1c)

static uint32_t half(const uint8_t *data)
{
    return data[0] | data[1] << 8;
}

static bool read_header(const uint8_t *data, size_t size, face_size_t which, image_t *image, size_t *start)
{
    if (size < FACE_HEADER || memcmp(data, "SLF1", 4) != 0)
        return false;
    uint32_t value[12];
    for (int i = 0; i < 12; i++)
        value[i] = half(data + 4 + i * 2);
    for (int i = 0; i < 4; i++)
        if (value[i] == 0 || value[i] > (i % 2 ? SCREEN_H : SCREEN_W))
            return false;
    size_t small = value[0] * value[1] * 2;
    size_t large = value[2] * value[3] * 2;
    if (size != FACE_HEADER + small + large)
        return false;
    const uint32_t *shape = value + which * 2;
    const uint32_t *label = value + 4 + which * 4;
    if (label[0] + label[2] > shape[0] || label[1] + label[3] > shape[1])
        return false;
    *image = (image_t){ shape[0], shape[1], label[0], label[1], label[2], label[3], NULL };
    *start = FACE_HEADER + (which == FACE_LARGE ? small : 0);
    return true;
}

bool face_parse(const void *data, size_t size, face_size_t which, image_t *image)
{
    size_t start;
    if (!read_header(data, size, which, image, &start))
        return false;
    image->pixels = (const uint16_t *)((const uint8_t *)data + start);
    return true;
}

uint16_t *face_load(const char *root, const game_t *game, face_size_t which, image_t *image)
{
    char path[512];
    if (snprintf(path, sizeof(path), "%s/_slot/labels/%s/%s.slf", root, system_folder(game->system), game->stem) >= (int)sizeof(path))
        return NULL;
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;
    uint8_t header[FACE_HEADER];
    uint16_t *pixels = NULL;
    size_t start;
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (size > 0 && fread(header, 1, sizeof(header), file) == sizeof(header)
        && read_header(header, size, which, image, &start))
    {
        size_t bytes = image->w * image->h * 2;
        pixels = malloc(bytes);
        if (pixels && (fseek(file, start, SEEK_SET) != 0 || fread(pixels, 1, bytes, file) != bytes))
        {
            free(pixels);
            pixels = NULL;
        }
        image->pixels = pixels;
    }
    fclose(file);
    return pixels;
}

static void read_icon(const uint8_t *data, uint16_t *icon)
{
    const uint8_t *tiles = data + BANNER_ICON;
    const uint8_t *palette = data + BANNER_PALETTE;
    for (int y = 0; y < ICON_SIDE; y++)
        for (int x = 0; x < ICON_SIDE; x++)
        {
            int tile = y / 8 * 4 + x / 8;
            int pair = tiles[tile * 32 + y % 8 * 4 + x % 8 / 2];
            int index = x % 2 ? pair >> 4 : pair & 15;
            icon[y * ICON_SIDE + x] = index ? OPAQUE | half(palette + index * 2) : 0;
        }
}

static void read_title(const uint8_t *data, char *title, size_t size)
{
    size_t length = 0;
    for (int i = BANNER_ENGLISH; i < BANNER_END && length + 4 <= size; i += 2)
    {
        uint32_t code = half(data + i);
        if (code == 0 || code == '\n')
            break;
        if (code < 0x80)
            title[length++] = code;
        else if (code < 0x800)
        {
            title[length++] = 0xc0 | code >> 6;
            title[length++] = 0x80 | (code & 0x3f);
        }
        else
        {
            title[length++] = 0xe0 | code >> 12;
            title[length++] = 0x80 | (code >> 6 & 0x3f);
            title[length++] = 0x80 | (code & 0x3f);
        }
    }
    title[length] = 0;
}

void banner_read(const char *rom_path, banner_t *banner)
{
    memset(banner, 0, sizeof(*banner));
    FILE *file = fopen(rom_path, "rb");
    if (!file)
        return;
    uint8_t place[4];
    uint8_t *data = malloc(BANNER_END);
    if (data && fseek(file, ROM_BANNER_AT, SEEK_SET) == 0 && fread(place, 1, 4, file) == 4)
    {
        uint32_t at = half(place) | half(place + 2) << 16;
        if (at > 0 && at < 0x40000000 && fseek(file, at, SEEK_SET) == 0
            && fread(data, 1, BANNER_END, file) == BANNER_END)
        {
            banner->valid = true;
            read_icon(data, banner->icon);
            read_title(data, banner->title, sizeof(banner->title));
        }
    }
    free(data);
    fclose(file);
}

static void draw_icon(canvas_t *canvas, const banner_t *banner, int x, int y, int scale)
{
    for (int row = 0; row < ICON_SIDE; row++)
        for (int column = 0; column < ICON_SIDE; column++)
            if (banner->icon[row * ICON_SIDE + column] & OPAQUE)
                canvas_rect(canvas, x + column * scale, y + row * scale, scale, scale, banner->icon[row * ICON_SIDE + column]);
}

uint16_t *face_plain(const image_t *plain, const font_t *font, const game_t *game, const banner_t *banner, image_t *image)
{
    size_t bytes = plain->w * plain->h * 2;
    uint16_t *pixels = malloc(bytes);
    if (!pixels)
        return NULL;
    memcpy(pixels, plain->pixels, bytes);
    *image = *plain;
    image->pixels = pixels;

    canvas_t canvas = { pixels, plain->w, plain->h };
    const char *title = game->title;
    int top = plain->label_y + 2;
    int room = plain->label_h - 4;
    if (banner && banner->valid)
    {
        int scale = plain->label_h >= 100 ? 2 : 1;
        int side = ICON_SIDE * scale;
        if (banner->title[0])
            title = banner->title;
        draw_icon(&canvas, banner, plain->label_x + (plain->label_w - side) / 2, top, scale);
        top += side + 2;
        room -= side + 2;
    }
    int lines = room / font_height(font);
    if (lines > 0)
        canvas_text_box(&canvas, font, plain->label_x + 3, top, plain->label_w - 6, lines, title, INK);
    return pixels;
}
