#include "strip.h"

#include <stdio.h>

static FILE *open_strip(const char *root, const char *mode)
{
    char path[320];
    snprintf(path, sizeof(path), "%s/%s", root, STRIP_FILE);
    FILE *file = fopen(path, mode);
    if (!file)
        return NULL;
    if (fseek(file, 0, SEEK_END) == 0 && ftell(file) == STRIP_AT + STRIP_SIZE && fseek(file, STRIP_AT, SEEK_SET) == 0)
        return file;
    fclose(file);
    return NULL;
}

bool strip_write(const char *root, const uint16_t *pixels)
{
    FILE *file = open_strip(root, "r+b");
    if (!file)
        return false;
    bool written = fwrite(pixels, 1, STRIP_SIZE, file) == STRIP_SIZE;
    return fclose(file) == 0 && written;
}

bool strip_read(const char *root, uint16_t *pixels)
{
    FILE *file = open_strip(root, "rb");
    if (!file)
        return false;
    bool whole = fread(pixels, 1, STRIP_SIZE, file) == STRIP_SIZE;
    fclose(file);
    return whole;
}
