#pragma once

#include <dirent.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef __linux__
#define st_mtimespec st_mtim
#endif

#define CHECK(condition)                                                      \
    do                                                                        \
    {                                                                         \
        if (!(condition))                                                     \
        {                                                                     \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);   \
            exit(1);                                                          \
        }                                                                     \
    } while (0)

static inline const char *temp_root(void)
{
    static char root[64];
    strcpy(root, "/tmp/launcher-test-XXXXXX");
    CHECK(mkdtemp(root));
    return root;
}

static inline void remove_tree(const char *path)
{
    DIR *dir = opendir(path);
    if (!dir)
    {
        unlink(path);
        return;
    }
    struct dirent *entry;
    while ((entry = readdir(dir)))
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        char child[1024];
        snprintf(child, sizeof(child), "%s/%s", path, entry->d_name);
        remove_tree(child);
    }
    closedir(dir);
    rmdir(path);
}

static inline const char *in_root(const char *root, const char *name)
{
    static char paths[4][1024];
    static int next = 0;
    char *path = paths[next++ % 4];
    snprintf(path, sizeof(paths[0]), "%s/%s", root, name);
    return path;
}

static inline void make_folders(const char *path)
{
    char part[1024];
    snprintf(part, sizeof(part), "%s", path);
    for (char *slash = strchr(part + 1, '/'); slash; slash = strchr(slash + 1, '/'))
    {
        *slash = 0;
        mkdir(part, 0777);
        *slash = '/';
    }
}

static inline void put_bytes(const char *root, const char *name, const void *data, size_t size)
{
    const char *path = in_root(root, name);
    make_folders(path);
    FILE *file = fopen(path, "wb");
    CHECK(file);
    CHECK(fwrite(data, 1, size, file) == size);
    CHECK(fclose(file) == 0);
}

static inline void put_text(const char *root, const char *name, const char *text)
{
    put_bytes(root, name, text, strlen(text));
}

static inline bool has_text(const char *root, const char *name, const char *text)
{
    FILE *file = fopen(in_root(root, name), "rb");
    if (!file)
        return false;
    char data[4096];
    size_t size = fread(data, 1, sizeof(data) - 1, file);
    data[size] = 0;
    fclose(file);
    return strcmp(data, text) == 0;
}
