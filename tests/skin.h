#pragma once

#include "check.h"
#include "art.h"
#include "screens.h"

static const char *const skin_names[] = {
    "font_tiny", "font_small", "font_large", "table", "slot_gba_back", "slot_gba_front",
    "slot_ds_back", "slot_ds_front", "plain_nds", "plain_gba", "plain_gbc", "plain_gb",
};
#define SKIN_COUNT (sizeof(skin_names) / sizeof(skin_names[0]))

static void *skin_data[SKIN_COUNT];
static size_t skin_size[SKIN_COUNT];
static font_t skin_tiny, skin_small, skin_large;
static image_t skin_table, skin_slots[4];
static face_t skin_plain[SYSTEM_COUNT];

static inline void *file_read(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    CHECK(file);
    fseek(file, 0, SEEK_END);
    *size = ftell(file);
    rewind(file);
    void *data = malloc(*size);
    CHECK(fread(data, 1, *size, file) == *size);
    fclose(file);
    return data;
}

static inline const face_t *plain_face(void *context, const game_t *game)
{
    (void)context;
    return &skin_plain[game->system];
}

static inline const art_t *no_art(void *context, const game_t *game)
{
    (void)context;
    (void)game;
    return NULL;
}

static inline theme_t skin_open(void)
{
    for (size_t i = 0; i < SKIN_COUNT; i++)
    {
        char path[128];
        snprintf(path, sizeof(path), "launcher/arm9/data/%s.bin", skin_names[i]);
        skin_data[i] = file_read(path, &skin_size[i]);
    }
    CHECK(font_open(&skin_tiny, skin_data[0], skin_size[0]));
    CHECK(font_open(&skin_small, skin_data[1], skin_size[1]));
    CHECK(font_open(&skin_large, skin_data[2], skin_size[2]));
    CHECK(image_parse(skin_data[3], skin_size[3], &skin_table));
    for (int i = 0; i < 4; i++)
        CHECK(image_parse(skin_data[4 + i], skin_size[4 + i], &skin_slots[i]));
    for (int i = 0; i < SYSTEM_COUNT; i++)
        CHECK(face_parse(skin_data[8 + i], skin_size[8 + i], &skin_plain[i]));
    return (theme_t){
        .tiny = &skin_tiny,
        .small = &skin_small,
        .large = &skin_large,
        .table = &skin_table,
        .slot = { { &skin_slots[0], &skin_slots[1] }, { &skin_slots[2], &skin_slots[3] } },
        .face = plain_face,
        .art = no_art,
    };
}

static inline void skin_close(void)
{
    for (size_t i = 0; i < SKIN_COUNT; i++)
        free(skin_data[i]);
}
