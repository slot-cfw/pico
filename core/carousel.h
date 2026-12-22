#pragma once

#include <stdbool.h>

#include "library.h"
#include "store.h"

#define SLIDE_FRAMES 14
#define REST_FRAMES 30
#define CART_UNIT 256
#define MIDDLE_X 128
#define ROW_Y 27
#define ROW_STEP 23
#define FOOTER_Y 160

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
    const game_t *noted;
    int rest;
} carousel_t;

typedef enum
{
    ROW_EJECT_GBC,
    ROW_EJECT_GB,
    ROW_SCREEN_SIZE,
    ROW_EXPERIMENTAL,
    ROW_PICO_LAUNCHER,
    ROW_COUNT,
    ROW_NDS_STATES = ROW_COUNT,
    ROW_TOTAL,
} settings_row_t;

typedef enum
{
    SETTINGS_STAY,
    SETTINGS_CHANGED,
    SETTINGS_CLOSE,
    SETTINGS_PICO_LAUNCHER,
} settings_action_t;

void carousel_init(carousel_t *carousel, const library_t *library, const char *last_path);
const game_t *carousel_rested(carousel_t *carousel, int frames);
const game_t *carousel_game(const carousel_t *carousel, int offset);
action_t carousel_input(carousel_t *carousel, const input_t *input);
void carousel_start_motion(carousel_t *carousel, motion_t motion);
bool carousel_step(carousel_t *carousel, int frames);
int settings_row_y(int row);
const char *settings_value(const settings_t *settings, int row);
char footer_key(const input_t *input);
settings_action_t settings_input(int *row, settings_t *settings, const input_t *input);
