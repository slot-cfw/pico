#include "face.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "art.h"

#define FACE_HEADER 28
#define MOST_BYTES (FACE_HEADER + FACE_SIZES * SCREEN_W * SCREEN_H * 2)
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

bool face_parse(const void *data, size_t size, face_t *face)
{
    const uint8_t *bytes = data;
    if (size < FACE_HEADER || memcmp(bytes, "SLF2", 4) != 0)
        return false;
    uint32_t value[12];
    for (int i = 0; i < 12; i++)
        value[i] = half(bytes + 4 + i * 2);
    size_t start = FACE_HEADER;
    for (int which = 0; which < FACE_SIZES; which++)
    {
        const uint32_t *shape = value + which * 2;
        const uint32_t *label = value + 4 + which * 4;
        if (shape[0] == 0 || shape[0] > SCREEN_W || shape[1] == 0 || shape[1] > SCREEN_H)
            return false;
        if (label[0] + label[2] > shape[0] || label[1] + label[3] > shape[1])
            return false;
        const uint16_t *pixels = (const uint16_t *)(bytes + start);
        face->image[which] = (image_t){ shape[0], shape[1], label[0], label[1], label[2], label[3], pixels };
        start += shape[0] * shape[1] * 2;
    }
    face->memory = NULL;
    return size == start;
}

bool face_load(const char *root, const game_t *game, face_t *face)
{
    size_t size;
    void *data = card_file(root, "labels", "slf", game, MOST_BYTES, &size);
    if (data && face_parse(data, size, face))
    {
        face->memory = data;
        return true;
    }
    free(data);
    return false;
}

void face_free(face_t *face)
{
    free(face->memory);
    memset(face, 0, sizeof(*face));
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

static void write_label(canvas_t *canvas, const image_t *plain, const font_t *font, const game_t *game, const banner_t *banner)
{
    const char *title = game->title;
    int top = plain->label_y + 1;
    int room = plain->label_h - 2;
    if (banner && banner->valid)
    {
        image_t icon = { .w = ICON_SIDE, .h = ICON_SIDE, .pixels = banner->icon };
        if (banner->title[0])
            title = banner->title;
        canvas_image(canvas, &icon, plain->label_x + (plain->label_w - ICON_SIDE) / 2, top);
        top += ICON_SIDE + 1;
        room -= ICON_SIDE + 1;
    }
    int lines = room / font_height(font);
    if (lines > 0)
        canvas_text_box(canvas, font, plain->label_x + 2, top, plain->label_w - 4, lines, title, INK);
}

bool face_plain(const face_t *plain, const font_t *const fonts[FACE_SIZES], const game_t *game, const banner_t *banner, face_t *face)
{
    size_t bytes[FACE_SIZES];
    for (int i = 0; i < FACE_SIZES; i++)
        bytes[i] = plain->image[i].w * plain->image[i].h * 2;
    uint8_t *memory = malloc(bytes[FACE_SIDE] + bytes[FACE_MIDDLE]);
    if (!memory)
        return false;
    face->memory = memory;
    for (int i = 0; i < FACE_SIZES; i++)
    {
        const image_t *image = &plain->image[i];
        uint16_t *pixels = (uint16_t *)(memory + (i == FACE_MIDDLE ? bytes[FACE_SIDE] : 0));
        memcpy(pixels, image->pixels, bytes[i]);
        face->image[i] = *image;
        face->image[i].pixels = pixels;
        canvas_t canvas = { pixels, image->w, image->h };
        write_label(&canvas, image, fonts[i], game, banner);
    }
    return true;
}
