#pragma once

#include "check.h"
#include "screens.h"

static font_t art_small;
static font_t art_large;
static void *art_data[SYSTEM_COUNT + 2];
static size_t art_size[SYSTEM_COUNT];

static void *art_read(const char *name, size_t *size)
{
    char path[128];
    snprintf(path, sizeof(path), "launcher/arm9/data/%s.bin", name);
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

static inline void art_open(void)
{
    const char *plain[] = { "plain_nds", "plain_gba", "plain_gbc", "plain_gb" };
    size_t size;
    for (int i = 0; i < SYSTEM_COUNT; i++)
        art_data[i] = art_read(plain[i], &art_size[i]);
    art_data[SYSTEM_COUNT] = art_read("font_small", &size);
    CHECK(font_open(&art_small, art_data[SYSTEM_COUNT], size));
    art_data[SYSTEM_COUNT + 1] = art_read("font_large", &size);
    CHECK(font_open(&art_large, art_data[SYSTEM_COUNT + 1], size));
}

static inline void art_close(void)
{
    for (int i = 0; i < SYSTEM_COUNT + 2; i++)
        free(art_data[i]);
}
