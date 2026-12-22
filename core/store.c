#include "store.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FILE_LIMIT (256 * 1024)
#define STORE_PATH 320
#define SETTINGS_ROOM 256

typedef struct
{
    const char *start;
    size_t length;
} line_t;

static const char *const volumes[VOLUME_COUNT] = { "off", "low", "medium", "high" };

static const struct
{
    const char *key;
    size_t offset;
    bool normally;
} switches[] = {
    { "confirm_load", offsetof(settings_t, confirm_load), true },
    { "save_on_eject_nds", offsetof(settings_t, save_on_eject) + SYSTEM_NDS * sizeof(bool), false },
    { "save_on_eject_gbc", offsetof(settings_t, save_on_eject) + SYSTEM_GBC * sizeof(bool), true },
    { "save_on_eject_gb", offsetof(settings_t, save_on_eject) + SYSTEM_GB * sizeof(bool), true },
};
#define SWITCH_COUNT (sizeof(switches) / sizeof(switches[0]))

static bool *switch_of(settings_t *settings, size_t index)
{
    return (bool *)((char *)settings + switches[index].offset);
}

static void store_path(char *out, const char *root, const char *name)
{
    snprintf(out, STORE_PATH, "%s/_slot/%s", root, name);
}

static bool make_store(const char *root)
{
    char path[STORE_PATH];
    snprintf(path, sizeof(path), "%s/_slot", root);
    mkdir(path, 0777);
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

static bool file_holds(const char *path, const void *data, size_t size)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return false;
    const char *expected = data;
    char piece[256];
    size_t got;
    bool same = true;
    while (same && (got = fread(piece, 1, sizeof(piece), file)) > 0)
    {
        same = got <= size && memcmp(piece, expected, got) == 0;
        expected += got;
        size -= same ? got : 0;
    }
    same = same && size == 0 && !ferror(file);
    fclose(file);
    return same;
}

bool write_file_safely(const char *path, const void *data, size_t size)
{
    char fresh[STORE_PATH + 8];
    if (snprintf(fresh, sizeof(fresh), "%s.new", path) >= (int)sizeof(fresh))
        return false;
    FILE *file = fopen(fresh, "wb");
    if (!file)
        return false;
    bool written = fwrite(data, 1, size, file) == size;
    written = fclose(file) == 0 && written;
    if (!written || !file_holds(fresh, data, size))
    {
        remove(fresh);
        return false;
    }
    remove(path);
    return rename(fresh, path) == 0;
}

char *read_file_safely(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        char fresh[STORE_PATH + 8];
        if (snprintf(fresh, sizeof(fresh), "%s.new", path) >= (int)sizeof(fresh))
            return NULL;
        file = fopen(fresh, "rb");
    }
    if (!file)
        return NULL;
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *data = length >= 0 && length <= FILE_LIMIT ? malloc(length + 1) : NULL;
    if (data && fread(data, 1, length, file) != (size_t)length)
    {
        free(data);
        data = NULL;
    }
    fclose(file);
    if (data)
    {
        data[length] = 0;
        *size = length;
    }
    return data;
}

static bool next_line(const char **at, line_t *line)
{
    if (!*at || !**at)
        return false;
    const char *end = strchr(*at, '\n');
    line->start = *at;
    line->length = end ? (size_t)(end - *at) : strlen(*at);
    *at = end ? end + 1 : NULL;
    if (line->length && line->start[line->length - 1] == '\r')
        line->length--;
    return true;
}

static bool line_value(const line_t *line, const char *key, line_t *value)
{
    size_t length = strlen(key);
    if (line->length <= length || memcmp(line->start, key, length) != 0 || line->start[length] != '=')
        return false;
    value->start = line->start + length + 1;
    value->length = line->length - length - 1;
    return true;
}

static bool line_is(const line_t *line, const char *text)
{
    return line->length == strlen(text) && memcmp(line->start, text, line->length) == 0;
}

void settings_read(const char *root, settings_t *settings)
{
    memset(settings, 0, sizeof(*settings));
    settings->volume = VOLUME_HIGH;
    for (size_t i = 0; i < SWITCH_COUNT; i++)
        *switch_of(settings, i) = switches[i].normally;
    char path[STORE_PATH];
    store_path(path, root, "settings.txt");
    size_t size;
    char *data = read_file_safely(path, &size);
    const char *at = data;
    line_t line;
    line_t value;
    while (next_line(&at, &line))
    {
        if (line_value(&line, "volume", &value))
            for (int i = 0; i < VOLUME_COUNT; i++)
                if (line_is(&value, volumes[i]))
                    settings->volume = i;
        for (size_t i = 0; i < SWITCH_COUNT; i++)
            if (line_value(&line, switches[i].key, &value) && (line_is(&value, "on") || line_is(&value, "off")))
                *switch_of(settings, i) = line_is(&value, "on");
    }
    free(data);
}

static bool is_setting(const line_t *line)
{
    line_t value;
    bool known = line_value(line, "volume", &value);
    for (size_t i = 0; i < SWITCH_COUNT; i++)
        known = known || line_value(line, switches[i].key, &value);
    return known;
}

bool settings_write(const char *root, const settings_t *settings)
{
    if (!make_store(root))
        return false;
    char path[STORE_PATH];
    store_path(path, root, "settings.txt");
    size_t size = 0;
    char *old = read_file_safely(path, &size);
    char *fresh = malloc(size + SETTINGS_ROOM);
    if (!fresh)
    {
        free(old);
        return false;
    }
    size_t length = 0;
    const char *at = old;
    line_t line;
    while (next_line(&at, &line))
    {
        if (is_setting(&line))
            continue;
        memcpy(fresh + length, line.start, line.length);
        length += line.length;
        fresh[length++] = '\n';
    }
    const char *end = fresh + size + SETTINGS_ROOM;
    length += snprintf(fresh + length, end - fresh - length, "volume=%s\n", volumes[settings->volume]);
    settings_t copy = *settings;
    for (size_t i = 0; i < SWITCH_COUNT; i++)
        length += snprintf(fresh + length, end - fresh - length, "%s=%s\n", switches[i].key, *switch_of(&copy, i) ? "on" : "off");
    bool written = write_file_safely(path, fresh, length);
    free(fresh);
    free(old);
    return written;
}

bool last_game_read(const char *root, last_game_t *last)
{
    memset(last, 0, sizeof(*last));
    char path[STORE_PATH];
    store_path(path, root, "last.txt");
    size_t size;
    char *data = read_file_safely(path, &size);
    const char *at = data;
    bool has_system = false;
    line_t line;
    line_t value;
    while (next_line(&at, &line))
    {
        if (line_value(&line, "seated", &value))
            last->seated = line_is(&value, "1");
        else if (line_value(&line, "system", &value))
        {
            for (int i = 0; i < SYSTEM_COUNT; i++)
            {
                if (line_is(&value, system_folder(i)))
                {
                    last->system = i;
                    has_system = true;
                }
            }
        }
        else if (line_value(&line, "path", &value) && value.length < sizeof(last->path))
        {
            memcpy(last->path, value.start, value.length);
            last->path[value.length] = 0;
        }
    }
    free(data);
    return has_system && last->path[0];
}

bool last_game_write(const char *root, const last_game_t *last)
{
    if (!make_store(root))
        return false;
    char path[STORE_PATH];
    char text[sizeof(last->path) + 64];
    store_path(path, root, "last.txt");
    int length = snprintf(text, sizeof(text), "seated=%d\nsystem=%s\npath=%s\n",
        last->seated, system_folder(last->system), last->path);
    return write_file_safely(path, text, length);
}

bool was_told(const char *root, const char *game_path)
{
    char path[STORE_PATH];
    store_path(path, root, "told.txt");
    size_t size;
    char *data = read_file_safely(path, &size);
    const char *at = data;
    bool told = false;
    line_t line;
    while (!told && next_line(&at, &line))
        told = line_is(&line, game_path);
    free(data);
    return told;
}

bool mark_told(const char *root, const char *game_path)
{
    if (!make_store(root))
        return false;
    char path[STORE_PATH];
    store_path(path, root, "told.txt");
    size_t size = 0;
    char *old = read_file_safely(path, &size);
    char *fresh = malloc(size + strlen(game_path) + 2);
    if (!fresh)
    {
        free(old);
        return false;
    }
    if (old)
        memcpy(fresh, old, size);
    int added = snprintf(fresh + size, strlen(game_path) + 2, "%s\n", game_path);
    bool written = write_file_safely(path, fresh, size + added);
    free(fresh);
    free(old);
    return written;
}
