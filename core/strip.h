#pragma once

#include "canvas.h"

#define STRIP_PIXELS (SCREEN_W * STRIP_H)
#define STRIP_FILE "_slot/menu/screens/screens.bin"
#define STRIP_AT (512 + 10 * SCREEN_W * SCREEN_H * 2)

bool strip_write(const char *root, const uint16_t *pixels);
bool strip_read(const char *root, uint16_t *pixels);
