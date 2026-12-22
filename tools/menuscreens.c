#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "art.h"
#include "menu.h"
#include "screens.h"
#include "strip.h"

#define MAGIC 0x4e524353
#define VERSION 4
#define SECTOR 512

typedef enum
{
    PROGRESS,
    RESULT,
    PROBLEM,
    BROKEN,
} kind_t;

static const struct
{
    kind_t kind;
    const char *title, *detail;
} screens[] = {
    { PROGRESS, "SAVING", NULL },
    { PROGRESS, "LOADING", NULL },
    { RESULT, "STATE SAVED", "" },
    { RESULT, "STATE SAVED", "Without its sound." },
    { RESULT, "STATE LOADED", "" },
    { RESULT, "STATE LOADED", "Without its sound." },
    { PROBLEM, "STATE NOT SAVED", "The game was busy.\nWait a moment and try again." },
    { PROBLEM, "CAN'T WRITE TO SD CARD", "The state was not saved." },
    { PROBLEM, "CAN'T LOAD STATE", "It is damaged, or was made by\nanother version of this menu." },
    { BROKEN, "CAN'T LOAD STATE", "The SD card could not be read.\nTurn the console off and on." },
    { PROBLEM, "CAN'T LOAD STATE", "It was created on another console." },
};
#define COUNT (sizeof(screens) / sizeof(screens[0]))

static void *read_part(const char *folder, const char *name, size_t *size)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    FILE *file = fopen(path, "rb");
    void *data = malloc(1 << 17);
    *size = file && data ? fread(data, 1, 1 << 17, file) : 0;
    if (*size == 0)
    {
        fprintf(stderr, "menuscreens: %s cannot be read\n", path);
        exit(1);
    }
    fclose(file);
    return data;
}

static bool add_empty_slot(const char *folder, uint16_t *strip)
{
    static const char *const names[] = { "table.bin", "slot_gba_back.bin", "slot_gba_front.bin" };
    image_t images[3];
    size_t size;
    for (int i = 0; i < 3; i++)
        if (!image_parse(read_part(folder, names[i], &size), size, &images[i]))
            return false;
    theme_t theme = { .table = &images[0], .slot = { [SLOT_CART] = { &images[1], &images[2] } } };
    draw_strip(strip, &theme, NULL);
    return true;
}

int main(int argc, char **argv)
{
    static uint16_t pixels[SCREEN_W * SCREEN_H];
    static uint16_t strip[STRIP_PIXELS];
    canvas_t canvas = { pixels, SCREEN_W, SCREEN_H };
    if (argc != 4)
    {
        fprintf(stderr, "usage: menuscreens FOLDER SKIN OUTPUT\n");
        return 2;
    }
    font_t tiny, small, body;
    size_t size;
    void *data = read_part(argv[1], "menu_tiny.bin", &size);
    bool ready = font_open(&tiny, data, size);
    data = read_part(argv[1], "menu_small.bin", &size);
    ready = font_open(&small, data, size) && ready;
    data = read_part(argv[1], "menu_body.bin", &size);
    ready = font_open(&body, data, size) && ready;
    menu_skin_t skin = { &tiny, &small, strip };
    ready = ready && add_empty_slot(argv[2], strip);
    FILE *out = ready ? fopen(argv[3], "wb") : NULL;
    if (!out)
        return 1;
    uint32_t header[SECTOR / 4] = { MAGIC, VERSION, COUNT };
    fwrite(header, 1, SECTOR, out);
    for (size_t i = 0; i < COUNT; i++)
    {
        const char *title = screens[i].title;
        if (screens[i].kind == PROGRESS)
            draw_progress(&canvas, &skin, title, 0);
        else if (screens[i].kind == RESULT)
            draw_notice(&canvas, &skin, title, screens[i].detail);
        else
            draw_problem(&canvas, &skin, &body, title, screens[i].detail, screens[i].kind == PROBLEM);
        fwrite(pixels, 1, sizeof(pixels), out);
    }
    fwrite(strip, 1, sizeof(strip), out);
    bool failed = ferror(out);
    return fclose(out) != 0 || failed;
}
