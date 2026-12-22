#pragma once

#include "canvas.h"

typedef struct
{
    int hour, minute;
    int battery;
    bool charging;
} status_t;

bool same_status(const status_t *a, const status_t *b);
void draw_status(canvas_t *canvas, const font_t *font, const status_t *status, int middle);
