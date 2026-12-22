#include "carousel.h"

#include <string.h>

#include "motion.h"

#define FOOTER_MIDDLE 128
#define VALUE_X 140
#define SLIDE_LIMIT (CART_UNIT * 3 / 2)

static bool path_matches(const char *path, const char *last)
{
    size_t length = strlen(path);
    size_t tail = strlen(last);
    return tail > 0 && length > tail && path[length - tail - 1] == '/' && strcmp(path + length - tail, last) == 0;
}

void carousel_init(carousel_t *carousel, const library_t *library, const char *last_path)
{
    memset(carousel, 0, sizeof(*carousel));
    carousel->library = library;
    while (carousel->system < SYSTEM_COUNT - 1 && library->size[carousel->system] == 0)
        carousel->system++;
    for (int i = 0; last_path && i < library->count; i++)
    {
        const game_t *game = &library->games[i];
        if (path_matches(game->path, last_path))
        {
            carousel->system = game->system;
            carousel->at[game->system] = i - library->first[game->system];
            break;
        }
    }
    carousel->noted = carousel_game(carousel, 0);
}

static int wrapped(const carousel_t *carousel, int offset)
{
    int size = carousel->library->size[carousel->system];
    return ((carousel->at[carousel->system] + offset) % size + size) % size;
}

const game_t *carousel_game(const carousel_t *carousel, int offset)
{
    int size = carousel->library->size[carousel->system];
    if (size == 0 || (size == 1 && offset != 0))
        return NULL;
    int at = wrapped(carousel, offset);
    return &carousel->library->games[carousel->library->first[carousel->system] + at];
}

const game_t *carousel_rested(carousel_t *carousel, int frames)
{
    const game_t *game = carousel_game(carousel, 0);
    if (carousel->slide != 0 || game == carousel->noted)
    {
        carousel->rest = 0;
        return NULL;
    }
    carousel->rest += frames;
    if (carousel->rest < REST_FRAMES)
        return NULL;
    carousel->rest = 0;
    carousel->noted = game;
    return game;
}

static void move(carousel_t *carousel, int step)
{
    if (!carousel_game(carousel, step))
        return;
    carousel->at[carousel->system] = wrapped(carousel, step);
    int from = carousel->slide + step * CART_UNIT;
    if (from > SLIDE_LIMIT)
        from = SLIDE_LIMIT;
    if (from < -SLIDE_LIMIT)
        from = -SLIDE_LIMIT;
    carousel->slide = from;
    carousel->slide_from = from;
    carousel->slide_frame = 0;
}

static void change_system(carousel_t *carousel, int step)
{
    int system = carousel->system;
    for (int i = 0; i < SYSTEM_COUNT; i++)
    {
        system = (system + step + SYSTEM_COUNT) % SYSTEM_COUNT;
        if (carousel->library->size[system] > 0)
            break;
    }
    carousel->system = system;
    carousel->slide = 0;
    carousel->slide_from = 0;
}

char footer_key(const input_t *input)
{
    if (!input->touched || input->touch_y < FOOTER_Y)
        return 0;
    return input->touch_x < FOOTER_MIDDLE ? 'B' : 'A';
}

static bool touches(const carousel_t *carousel, int offset, const input_t *input)
{
    place_t place = motion_bottom(carousel, offset);
    return place.shown && input->touch_x >= place.x && input->touch_x < place.x + place.w
        && input->touch_y >= place.y && input->touch_y < place.y + place.h;
}

static action_t touch_action(carousel_t *carousel, const input_t *input)
{
    if (carousel->library->count == 0)
        return footer_key(input) ? ACTION_OPEN_SETTINGS : ACTION_NONE;
    if (touches(carousel, 0, input))
        return ACTION_PLAY;
    if (touches(carousel, -1, input))
        move(carousel, -1);
    else if (touches(carousel, 1, input))
        move(carousel, 1);
    return ACTION_NONE;
}

action_t carousel_input(carousel_t *carousel, const input_t *input)
{
    if (carousel->motion != MOTION_NONE)
        return ACTION_NONE;
    action_t action = input->touched ? touch_action(carousel, input) : ACTION_NONE;
    if (input->start)
        action = ACTION_OPEN_SETTINGS;
    else if (input->a)
        action = ACTION_PLAY;
    if (action == ACTION_OPEN_SETTINGS || carousel->library->count == 0)
        return action == ACTION_OPEN_SETTINGS ? action : ACTION_NONE;
    if (action == ACTION_PLAY)
        return action;
    if (input->l != input->r)
        change_system(carousel, input->r ? 1 : -1);
    else if (input->left || input->repeat_left)
        move(carousel, -1);
    else if (input->right || input->repeat_right)
        move(carousel, 1);
    return ACTION_NONE;
}

void carousel_start_motion(carousel_t *carousel, motion_t motion)
{
    carousel->motion = motion;
    carousel->frame = 0;
    carousel->slide = 0;
    carousel->slide_from = 0;
}

bool carousel_step(carousel_t *carousel, int frames)
{
    bool moving = false;
    if (carousel->slide_from != 0)
    {
        carousel->slide_frame += frames;
        int left = carousel->slide_frame < SLIDE_FRAMES ? SLIDE_FRAMES - carousel->slide_frame : 0;
        carousel->slide = carousel->slide_from * left * left / (SLIDE_FRAMES * SLIDE_FRAMES);
        moving = left > 0;
        if (!moving)
            carousel->slide_from = 0;
    }
    int end = motion_frames(carousel->motion, carousel->system);
    if (carousel->motion != MOTION_NONE && carousel->frame < end)
    {
        carousel->frame += frames;
        moving |= carousel->frame < end;
        if (carousel->motion == MOTION_EJECT && carousel->frame >= end)
            carousel->motion = MOTION_NONE;
    }
    return moving;
}

int settings_row_y(int row)
{
    return ROW_Y + (row < ROW_COUNT ? row : row - ROW_COUNT + 2) * ROW_STEP;
}

static bool *settings_switch(settings_t *settings, int row)
{
    switch (row)
    {
    case ROW_EJECT_GBC:
        return &settings->save_on_eject[SYSTEM_GBC];
    case ROW_EJECT_GB:
        return &settings->save_on_eject[SYSTEM_GB];
    case ROW_NDS_STATES:
        return &settings->nds_states;
    default:
        return NULL;
    }
}

const char *settings_value(const settings_t *settings, int row)
{
    static const char *const sizes[SCREEN_SIZE_COUNT] = { "ORIGINAL", "LARGE", "STRETCHED" };
    if (row == ROW_SCREEN_SIZE)
        return sizes[settings->screen_size];
    settings_t copy = *settings;
    const bool *at = settings_switch(&copy, row);
    return !at ? "" : *at ? "ON" : "OFF";
}

static settings_action_t resize(settings_t *settings, int size)
{
    if (size < 0 || size >= SCREEN_SIZE_COUNT)
        return SETTINGS_STAY;
    settings->screen_size = size;
    return SETTINGS_CHANGED;
}

static settings_action_t turn(bool *at, bool on)
{
    if (*at == on)
        return SETTINGS_STAY;
    *at = on;
    return SETTINGS_CHANGED;
}

static settings_action_t leave_page(int *row)
{
    if (*row < ROW_COUNT)
        return SETTINGS_CLOSE;
    *row = ROW_EXPERIMENTAL;
    return SETTINGS_STAY;
}

static settings_action_t open_row(int *row)
{
    if (*row == ROW_PICO_LAUNCHER)
        return SETTINGS_PICO_LAUNCHER;
    if (*row == ROW_EXPERIMENTAL)
        *row = ROW_NDS_STATES;
    return SETTINGS_STAY;
}

static int row_at(int row, int y)
{
    int end = row < ROW_COUNT ? ROW_COUNT : ROW_TOTAL;
    for (int i = row < ROW_COUNT ? 0 : ROW_COUNT; i < end; i++)
        if (y >= settings_row_y(i) && y < settings_row_y(i) + ROW_STEP)
            return i;
    return -1;
}

static settings_action_t touch_settings(int *row, settings_t *settings, const input_t *input)
{
    char key = footer_key(input);
    if (key)
        return key == 'B' ? leave_page(row) : open_row(row);
    int touched = row_at(*row, input->touch_y);
    if (touched < 0)
        return SETTINGS_STAY;
    *row = touched;
    bool *at = settings_switch(settings, touched);
    if (!at && touched != ROW_SCREEN_SIZE)
        return open_row(row);
    if (input->touch_x < VALUE_X)
        return SETTINGS_STAY;
    if (touched == ROW_SCREEN_SIZE)
        return resize(settings, (settings->screen_size + 1) % SCREEN_SIZE_COUNT);
    return turn(at, !*at);
}

settings_action_t settings_input(int *row, settings_t *settings, const input_t *input)
{
    if (input->start)
        return SETTINGS_CLOSE;
    if (input->b)
        return leave_page(row);
    if (input->touched)
        return touch_settings(row, settings, input);
    bool *at = settings_switch(settings, *row);
    if (input->up && *row != 0 && *row != ROW_COUNT)
        (*row)--;
    else if (input->down && *row != ROW_COUNT - 1 && *row != ROW_TOTAL - 1)
        (*row)++;
    else if (at && (input->a || input->left != input->right))
        return turn(at, input->a ? !*at : input->right);
    else if (*row == ROW_SCREEN_SIZE && input->a)
        return resize(settings, (settings->screen_size + 1) % SCREEN_SIZE_COUNT);
    else if (*row == ROW_SCREEN_SIZE && input->left != input->right)
        return resize(settings, (int)settings->screen_size + (input->right ? 1 : -1));
    else if (input->a)
        return open_row(row);
    return SETTINGS_STAY;
}
