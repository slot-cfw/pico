#include "statefile.h"

#include <string.h>
#include <unistd.h>

#define PATH_ROOM 320
#define DATE_SIZE 8
#define PICTURE_SIZE sizeof(((state_extra_t *)0)->picture)
#define EXTRA_SIZE (DATE_SIZE + PICTURE_SIZE + 4)

static const char ending[] = "SLX1";

static bool beside(char *out, const char *path, const char *suffix)
{
    return snprintf(out, PATH_ROOM, "%s%s", path, suffix) < PATH_ROOM;
}

FILE *state_begin(const char *path)
{
    char fresh[PATH_ROOM];
    return beside(fresh, path, ".new") ? fopen(fresh, "wb") : NULL;
}

bool state_finish(FILE *file, const char *path, const state_extra_t *extra)
{
    char fresh[PATH_ROOM];
    uint8_t date[DATE_SIZE] = { extra->year, extra->month, extra->day, extra->hour, extra->minute };
    bool written = beside(fresh, path, ".new") && !ferror(file);
    written = written && fwrite(date, 1, DATE_SIZE, file) == DATE_SIZE;
    written = written && fwrite(extra->picture, 1, PICTURE_SIZE, file) == PICTURE_SIZE;
    written = written && fwrite(ending, 1, 4, file) == 4;
    written = fclose(file) == 0 && written;
    if (!written || !state_extra_read(fresh, NULL))
    {
        remove(fresh);
        return false;
    }
    remove(path);
    return rename(fresh, path) == 0;
}

bool state_exists(const char *path)
{
    if (access(path, F_OK) == 0)
        return true;
    char fresh[PATH_ROOM];
    return beside(fresh, path, ".new") && state_extra_read(fresh, NULL) && rename(fresh, path) == 0;
}

bool state_extra_read(const char *path, state_extra_t *extra)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return false;
    char mark[4];
    bool found = fseek(file, -4, SEEK_END) == 0 && fread(mark, 1, 4, file) == 4 && memcmp(mark, ending, 4) == 0;
    found = found && fseek(file, -(long)EXTRA_SIZE, SEEK_END) == 0;
    if (found && extra)
    {
        uint8_t date[DATE_SIZE];
        found = fread(date, 1, DATE_SIZE, file) == DATE_SIZE && fread(extra->picture, 1, PICTURE_SIZE, file) == PICTURE_SIZE;
        extra->year = date[0];
        extra->month = date[1];
        extra->day = date[2];
        extra->hour = date[3];
        extra->minute = date[4];
    }
    fclose(file);
    return found;
}

bool state_set_aside(const char *path)
{
    char bad[PATH_ROOM];
    if (!beside(bad, path, ".bad"))
        return false;
    remove(bad);
    return rename(path, bad) == 0;
}
