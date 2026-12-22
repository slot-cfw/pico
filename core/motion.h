#pragma once

#include "canvas.h"
#include "carousel.h"

typedef struct
{
    bool shown;
    int x, y, w, h;
    int level;
} place_t;

int motion_frames(motion_t motion, system_id_t system);
int motion_sound_frame(motion_t motion, system_id_t system);
place_t motion_bottom(const carousel_t *carousel, int offset);
place_t motion_top(const carousel_t *carousel);
place_t motion_seated(system_id_t system);
