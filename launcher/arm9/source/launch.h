#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    const char *rom;
    const char *argument;
    const char *launcher;
    bool menu;
    const uint16_t *loading;
} launch_t;

const char *launch(const launch_t *request);
