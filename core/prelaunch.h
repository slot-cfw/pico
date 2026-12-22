#pragma once

#include <stdbool.h>

#include "library.h"

typedef enum
{
    BACKUP_NONE_NEEDED,
    BACKUP_DONE,
    BACKUP_FAILED,
} backup_result_t;

backup_result_t backup_save(const char *root, const game_t *game);
const char *missing_part(const char *root, system_id_t system);
bool ds_can_eject(const char *rom_path);
