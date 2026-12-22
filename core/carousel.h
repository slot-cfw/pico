#pragma once

#include <stdbool.h>

#include "library.h"
#include "store.h"

#define SLIDE_FRAMES 8
#define MOTION_FRAMES 24
#define CART_SPACING 108
#define MIDDLE_X 128
#define SMALL_CART_Y 84
#define FOOTER_Y 172
#define ROW_Y 44
#define ROW_STEP 36

typedef struct
{
    bool left, right, l, r, a, b, start, up, down;
    bool repeat_left, repeat_right;
    bool touched;
    int touch_x, touch_y;
} input_t;

typedef enum
{
    ACTION_NONE,
    ACTION_PLAY,
    ACTION_OPEN_SETTINGS,
} action_t;

typedef enum
{
    MOTION_NONE,
    MOTION_INSERT,
    MOTION_EJECT,
} motion_t;

typedef struct
{
    const library_t *library;
    system_id_t system;
    int at[SYSTEM_COUNT];
    int slide;
    int slide_from;
    int slide_frame;
    motion_t motion;
    int frame;
} carousel_t;

typedef enum
{
    ROW_VOLUME,
    ROW_PICO_LAUNCHER,
    ROW_COUNT,
} settings_row_t;

typedef enum
{
    SETTINGS_STAY,
    SETTINGS_CHANGED,
    SETTINGS_CLOSE,
    SETTINGS_PICO_LAUNCHER,
} settings_action_t;

void carousel_init(carousel_t *carousel, const library_t *library, const char *last_path);
const game_t *carousel_game(const carousel_t *carousel, int offset);
action_t carousel_input(carousel_t *carousel, const input_t *input);
void carousel_start_motion(carousel_t *carousel, motion_t motion);
bool carousel_step(carousel_t *carousel);
int carousel_travel(const carousel_t *carousel, int distance);
settings_action_t settings_input(int *row, settings_t *settings, const input_t *input);
