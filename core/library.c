#include "library.h"

#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define PATH_LIMIT 256
#define TEXT_STEP (32 * 1024)
#define GAME_STEP 256

typedef struct
{
    const char *name;
    const char *folder;
    const char *extensions[2];
} system_info_t;

typedef struct
{
    library_t *library;
    size_t text_room;
    int game_room;
} builder_t;

static const system_info_t systems[SYSTEM_COUNT] = {
    [SYSTEM_NDS] = { "Nintendo DS", "NDS", { ".nds", NULL } },
    [SYSTEM_GBA] = { "Game Boy Advance", "GBA", { ".gba", NULL } },
    [SYSTEM_GBC] = { "Game Boy Color", "GBC", { ".gbc", ".gb" } },
    [SYSTEM_GB] = { "Game Boy", "GB", { ".gb", ".gbc" } },
};

static const char *sort_text;

const char *system_name(system_id_t system)
{
    return systems[system].name;
}

const char *system_folder(system_id_t system)
{
    return systems[system].folder;
}

static bool is_space(char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

void clean_title(const char *stem, char *out, size_t size)
{
    size_t length = 0;
    size_t word = 0;
    int depth = 0;
    for (const char *at = stem;; at++)
    {
        char c = *at;
        if (c == '(' || c == '[')
            depth++;
        else if (c == ')' || c == ']')
            depth -= depth > 0;
        else if (c == 0 || (depth == 0 && is_space(c)))
        {
            if (length - word == 1 && out[word] == '-')
                length = word;
            if (length > word && length + 1 < size)
            {
                out[length++] = ' ';
                word = length;
            }
            if (c == 0)
                break;
        }
        else if (depth == 0 && length + 1 < size)
            out[length++] = c;
    }
    while (length > 0 && out[length - 1] == ' ')
        length--;
    out[length] = 0;
    if (length == 0)
        snprintf(out, size, "%s", stem);
}

static int group_of(const char *stem)
{
    while (is_space(*stem))
        stem++;
    unsigned char c = *stem;
    if (c >= '0' && c <= '9')
        return 0;
    if (c >= 0x80 || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))
        return 1;
    return 2;
}

static int upper(unsigned char c)
{
    return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;
}

static int compare_text(const char *a, const char *b)
{
    while (*a && upper(*a) == upper(*b))
    {
        a++;
        b++;
    }
    return upper(*a) - upper(*b);
}

static const char *resolve(const char *offset)
{
    return sort_text + (uintptr_t)offset;
}

static int by_title(const void *a, const void *b)
{
    const game_t *left = a;
    const game_t *right = b;
    if (left->system != right->system)
        return (int)left->system - (int)right->system;
    return compare_text(resolve(left->title), resolve(right->title));
}

static int by_stem(const void *a, const void *b)
{
    const game_t *left = a;
    const game_t *right = b;
    if (left->system != right->system)
        return (int)left->system - (int)right->system;
    const char *left_stem = resolve(left->stem);
    const char *right_stem = resolve(right->stem);
    int order = group_of(left_stem) - group_of(right_stem);
    if (order == 0)
        order = compare_text(left_stem, right_stem);
    if (order == 0)
        order = strcmp(left_stem, right_stem);
    return order;
}

static bool add_text(builder_t *builder, const char *text, size_t length, const char **offset)
{
    library_t *library = builder->library;
    if (library->text_size + length + 1 > builder->text_room)
    {
        size_t room = builder->text_room + TEXT_STEP;
        char *grown = realloc(library->text, room);
        if (!grown)
            return false;
        library->text = grown;
        builder->text_room = room;
    }
    memcpy(library->text + library->text_size, text, length);
    library->text[library->text_size + length] = 0;
    *offset = (const char *)(uintptr_t)library->text_size;
    library->text_size += length + 1;
    return true;
}

static size_t stem_length(const char *name, system_id_t system)
{
    size_t length = strlen(name);
    for (int i = 0; i < 2; i++)
    {
        const char *extension = systems[system].extensions[i];
        size_t tail = extension ? strlen(extension) : 0;
        if (tail && length > tail && strcasecmp(name + length - tail, extension) == 0)
            return length - tail;
    }
    return 0;
}

static bool is_folder(const struct dirent *entry, const char *path)
{
    if (entry->d_type != DT_UNKNOWN)
        return entry->d_type == DT_DIR;
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

static bool add_game(builder_t *builder, system_id_t system, const char *path, const char *name, size_t stem)
{
    library_t *library = builder->library;
    if (library->count == builder->game_room)
    {
        game_t *grown = realloc(library->games, (builder->game_room + GAME_STEP) * sizeof(game_t));
        if (!grown)
            return false;
        library->games = grown;
        builder->game_room += GAME_STEP;
    }
    char stem_text[PATH_LIMIT];
    char title[PATH_LIMIT];
    memcpy(stem_text, name, stem);
    stem_text[stem] = 0;
    clean_title(stem_text, title, sizeof(title));
    game_t *game = &library->games[library->count];
    game->system = system;
    if (!add_text(builder, path, strlen(path), &game->path)
        || !add_text(builder, stem_text, stem, &game->stem)
        || !add_text(builder, title, strlen(title), &game->title))
        return false;
    library->count++;
    return true;
}

static bool scan_system(builder_t *builder, const char *root, system_id_t system)
{
    char path[PATH_LIMIT];
    int folder = snprintf(path, sizeof(path), "%s/Games/%s", root, systems[system].folder);
    if (folder < 0 || folder + 2 > (int)sizeof(path))
        return true;
    DIR *dir = opendir(path);
    if (!dir)
        return true;
    path[folder++] = '/';
    bool enough_memory = true;
    struct dirent *entry;
    while (enough_memory && (entry = readdir(dir)))
    {
        size_t length = strlen(entry->d_name);
        size_t stem = stem_length(entry->d_name, system);
        if (entry->d_name[0] == '.' || stem == 0 || folder + length + 1 > sizeof(path))
            continue;
        memcpy(path + folder, entry->d_name, length + 1);
        if (!is_folder(entry, path))
            enough_memory = add_game(builder, system, path, entry->d_name, stem);
    }
    closedir(dir);
    return enough_memory;
}

static bool title_twin(builder_t *builder, game_t *game)
{
    const char *stem = builder->library->text + (uintptr_t)game->stem;
    const char *tags = strpbrk(stem, "([");
    if (!tags || tags == stem)
        return true;
    char title[PATH_LIMIT * 2];
    snprintf(title, sizeof(title), "%s %s", builder->library->text + (uintptr_t)game->title, tags);
    return add_text(builder, title, strlen(title), &game->title);
}

static bool tell_twins_apart(builder_t *builder)
{
    library_t *library = builder->library;
    sort_text = library->text;
    qsort(library->games, library->count, sizeof(game_t), by_title);
    for (int start = 0; start < library->count;)
    {
        int end = start + 1;
        sort_text = library->text;
        while (end < library->count && by_title(&library->games[start], &library->games[end]) == 0)
            end++;
        for (int i = start; end - start > 1 && i < end; i++)
            if (!title_twin(builder, &library->games[i]))
                return false;
        start = end;
    }
    return true;
}

static void finish(library_t *library)
{
    char *text = realloc(library->text, library->text_size);
    if (text)
        library->text = text;
    game_t *games = realloc(library->games, library->count * sizeof(game_t));
    if (games)
        library->games = games;
    sort_text = library->text;
    qsort(library->games, library->count, sizeof(game_t), by_stem);
    for (int i = 0; i < library->count; i++)
    {
        game_t *game = &library->games[i];
        game->path = resolve(game->path);
        game->stem = resolve(game->stem);
        game->title = resolve(game->title);
        if (library->size[game->system]++ == 0)
            library->first[game->system] = i;
    }
}

bool library_scan(library_t *library, const char *root)
{
    memset(library, 0, sizeof(*library));
    builder_t builder = { .library = library };
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        if (!scan_system(&builder, root, system))
        {
            library_free(library);
            return false;
        }
    }
    if (library->count == 0)
        return true;
    if (!tell_twins_apart(&builder))
    {
        library_free(library);
        return false;
    }
    finish(library);
    return true;
}

size_t library_bytes(const library_t *library)
{
    return library->text_size + library->count * sizeof(game_t);
}

void library_free(library_t *library)
{
    free(library->games);
    free(library->text);
    memset(library, 0, sizeof(*library));
}
