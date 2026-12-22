#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct
{
    uint8_t year, month, day, hour, minute;
    uint16_t picture[64 * 48];
} state_extra_t;

FILE *state_begin(const char *path);
bool state_finish(FILE *file, const char *path, const state_extra_t *extra);
bool state_exists(const char *path);
bool state_extra_read(const char *path, state_extra_t *extra);
bool state_set_aside(const char *path);
