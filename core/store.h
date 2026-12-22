#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "library.h"

typedef enum
{
    VOLUME_OFF,
    VOLUME_LOW,
    VOLUME_MEDIUM,
    VOLUME_HIGH,
    VOLUME_COUNT,
} volume_t;

typedef struct
{
    volume_t volume;
    bool confirm_load;
    bool save_on_eject[SYSTEM_COUNT];
} settings_t;

typedef struct
{
    bool seated;
    system_id_t system;
    char path[256];
} last_game_t;

void settings_read(const char *root, settings_t *settings);
bool settings_write(const char *root, const settings_t *settings);
bool last_game_read(const char *root, last_game_t *last);
bool last_game_write(const char *root, const last_game_t *last);
bool was_told(const char *root, const char *game_path);
bool mark_told(const char *root, const char *game_path);
bool write_file_safely(const char *path, const void *data, size_t size);
char *read_file_safely(const char *path, size_t *size);
