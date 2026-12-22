#include "prelaunch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PIECE (32 * 1024)
#define PATH_ROOM 512

static const char *const common_parts[] = { "_pico/picoLoader9.bin", "_pico/picoLoader7.bin" };
static const char *const system_parts[SYSTEM_COUNT][2] = {
    [SYSTEM_NDS] = { "_slot/menu/picoLoader9.bin", "_slot/menu/picoLoader7.bin" },
    [SYSTEM_GBA] = { "_slot/GBARunner3.nds", "_gba/bios.bin" },
    [SYSTEM_GBC] = { "_slot/gameyob.nds", NULL },
    [SYSTEM_GB] = { "_slot/gameyob.nds", NULL },
};
static const char no_eject_codes[][5] = {
    "UORE", "UORP", "UORJ", "UXBP", "USKV", "UGDA", "BO5E", "BO5P", "BO5J",
};

static bool exists(const char *path)
{
    return access(path, F_OK) == 0;
}

const char *missing_part(const char *root, system_id_t system)
{
    const char *parts[] = { common_parts[0], common_parts[1], system_parts[system][0], system_parts[system][1] };
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++)
    {
        char path[PATH_ROOM];
        if (!parts[i])
            continue;
        snprintf(path, sizeof(path), "%s/%s", root, parts[i]);
        if (!exists(path))
            return parts[i];
    }
    return NULL;
}

bool ds_can_eject(const char *rom_path)
{
    FILE *file = fopen(rom_path, "rb");
    if (!file)
        return false;
    char header[0x13];
    bool whole = fread(header, 1, sizeof(header), file) == sizeof(header);
    fclose(file);
    if (!whole || header[0x12] != 0)
        return false;
    for (size_t i = 0; i < sizeof(no_eject_codes) / sizeof(no_eject_codes[0]); i++)
        if (memcmp(header + 0x0c, no_eject_codes[i], 4) == 0)
            return false;
    return true;
}

static bool same_file(const char *a, const char *b, char *buffer)
{
    FILE *left = fopen(a, "rb");
    FILE *right = fopen(b, "rb");
    bool same = left && right;
    while (same)
    {
        size_t got = fread(buffer, 1, PIECE, left);
        size_t other = fread(buffer + PIECE, 1, PIECE, right);
        same = got == other && memcmp(buffer, buffer + PIECE, got) == 0 && !ferror(left) && !ferror(right);
        if (got < PIECE)
            break;
    }
    if (left)
        fclose(left);
    if (right)
        fclose(right);
    return same;
}

static bool copy_file(const char *from, const char *to, char *buffer)
{
    FILE *source = fopen(from, "rb");
    if (!source)
        return false;
    FILE *target = fopen(to, "wb");
    if (!target)
    {
        fclose(source);
        return false;
    }
    bool copied = true;
    size_t got;
    while (copied && (got = fread(buffer, 1, PIECE, source)) > 0)
        copied = fwrite(buffer, 1, got, target) == got;
    copied = copied && !ferror(source);
    fclose(source);
    copied = fclose(target) == 0 && copied;
    return copied && same_file(from, to, buffer);
}

static bool replace(const char *from, const char *to)
{
    remove(to);
    return rename(from, to) == 0;
}

static backup_result_t back_up(const char *save, const char *newest, const char *previous, char *buffer)
{
    if (exists(newest) && same_file(save, newest, buffer))
        return BACKUP_NONE_NEEDED;
    char fresh[PATH_ROOM + 8];
    snprintf(fresh, sizeof(fresh), "%s.new", newest);
    if (!copy_file(save, fresh, buffer))
    {
        remove(fresh);
        return BACKUP_FAILED;
    }
    if (exists(newest) && !replace(newest, previous))
        return BACKUP_FAILED;
    return replace(fresh, newest) ? BACKUP_DONE : BACKUP_FAILED;
}

backup_result_t backup_save(const char *root, const game_t *game)
{
    char save[PATH_ROOM];
    char folder[PATH_ROOM];
    char newest[PATH_ROOM];
    char previous[PATH_ROOM];
    const char *slash = strrchr(game->path, '/');
    int length = slash ? (int)(slash - game->path) : 0;
    if (snprintf(save, sizeof(save), "%.*s/%s.sav", length, game->path, game->stem) >= (int)sizeof(save))
        return BACKUP_FAILED;
    if (!exists(save))
        return BACKUP_NONE_NEEDED;

    snprintf(folder, sizeof(folder), "%s/_slot", root);
    mkdir(folder, 0777);
    snprintf(folder, sizeof(folder), "%s/_slot/backups", root);
    mkdir(folder, 0777);
    snprintf(folder, sizeof(folder), "%s/_slot/backups/%s", root, system_folder(game->system));
    mkdir(folder, 0777);
    if (snprintf(newest, sizeof(newest), "%s/_slot/backups/%s/%s.sav", root, system_folder(game->system), game->stem) >= (int)sizeof(newest)
        || snprintf(previous, sizeof(previous), "%s/_slot/backups/%s/%s.previous.sav", root, system_folder(game->system), game->stem) >= (int)sizeof(previous))
        return BACKUP_FAILED;

    char *buffer = malloc(2 * PIECE);
    if (!buffer)
        return BACKUP_FAILED;
    backup_result_t result = back_up(save, newest, previous, buffer);
    free(buffer);
    return result;
}
