#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "menu.h"

#define MAGIC 0x4e524353
#define VERSION 3
#define SECTOR 512

static const char *const screens[][2] = {
    { "SAVING", NULL },
    { "LOADING", NULL },
    { "STATE SAVED", "" },
    { "STATE SAVED", "Without its sound." },
    { "STATE LOADED", "" },
    { "STATE LOADED", "Without its sound." },
    { "STATE NOT SAVED", "The game was busy. Try again." },
    { "CAN'T WRITE TO SD CARD", "The state was not saved." },
    { "CAN'T LOAD STATE", "This state cannot be used." },
    { "CAN'T LOAD STATE", "Turn the console off." },
};
#define COUNT (sizeof(screens) / sizeof(screens[0]))

static void *read_part(const char *folder, const char *name, size_t *size)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    FILE *file = fopen(path, "rb");
    void *data = malloc(1 << 16);
    *size = file && data ? fread(data, 1, 1 << 16, file) : 0;
    if (*size == 0)
    {
        fprintf(stderr, "menuscreens: %s cannot be read\n", path);
        exit(1);
    }
    fclose(file);
    return data;
}

int main(int argc, char **argv)
{
    static uint16_t pixels[SCREEN_W * SCREEN_H];
    canvas_t canvas = { pixels, SCREEN_W, SCREEN_H };
    if (argc != 3)
    {
        fprintf(stderr, "usage: menuscreens FOLDER OUTPUT\n");
        return 2;
    }
    font_t tiny, small;
    size_t size;
    void *data = read_part(argv[1], "menu_tiny.bin", &size);
    bool ready = font_open(&tiny, data, size);
    data = read_part(argv[1], "menu_small.bin", &size);
    ready = font_open(&small, data, size) && ready;
    menu_skin_t skin = { &tiny, &small, read_part(argv[1], "menu_wood.bin", &size) };
    ready = size == MENU_WOOD_SIZE && ready;
    FILE *out = ready ? fopen(argv[2], "wb") : NULL;
    if (!out)
        return 1;
    uint32_t header[SECTOR / 4] = { MAGIC, VERSION, COUNT };
    fwrite(header, 1, SECTOR, out);
    for (size_t i = 0; i < COUNT; i++)
    {
        if (screens[i][1])
            draw_notice(&canvas, &skin, screens[i][0], screens[i][1]);
        else
            draw_progress(&canvas, &skin, screens[i][0], 0);
        fwrite(pixels, 1, sizeof(pixels), out);
    }
    bool failed = ferror(out);
    return fclose(out) != 0 || failed;
}
