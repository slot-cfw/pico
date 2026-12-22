#pragma once

#include <stdbool.h>
#include <stddef.h>

typedef enum
{
    SYSTEM_NDS,
    SYSTEM_GBA,
    SYSTEM_GBC,
    SYSTEM_GB,
    SYSTEM_COUNT,
} system_id_t;

typedef struct
{
    system_id_t system;
    const char *path;
    const char *stem;
    const char *title;
} game_t;

typedef struct
{
    game_t *games;
    int count;
    int first[SYSTEM_COUNT];
    int size[SYSTEM_COUNT];
    char *text;
    size_t text_size;
} library_t;

const char *system_name(system_id_t system);
const char *system_folder(system_id_t system);
bool library_scan(library_t *library, const char *root);
size_t library_bytes(const library_t *library);
void library_free(library_t *library);
void clean_title(const char *stem, char *out, size_t size);
