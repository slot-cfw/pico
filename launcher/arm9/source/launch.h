#pragma once

#include <stdbool.h>

typedef struct
{
    const char *rom;
    const char *argument;
    const char *launcher;
    bool menu;
} launch_t;

const char *launch(const launch_t *request);
