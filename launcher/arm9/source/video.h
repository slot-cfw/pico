#pragma once

#include "canvas.h"

void video_init(void);
canvas_t *video_canvas(bool top);
void video_show(bool top, bool bottom);
void video_settle(void);
void video_darken(void);
int video_elapsed(void);
