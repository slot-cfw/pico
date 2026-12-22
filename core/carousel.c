#include "carousel.h"

#include <string.h>

#define CART_BOX_W 96
#define CART_BOX_H 72
#define FOOTER_TOUCH 90
#define SCREEN_RIGHT 256
#define VALUE_X 130
#define VALUE_MIDDLE 190
#define SLIDE_LIMIT (CART_SPACING * 3 / 2)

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
}

const game_t *carousel_game(const carousel_t *carousel, int offset)
{
    int at = carousel->at[carousel->system] + offset;
    if (at < 0 || at >= carousel->library->size[carousel->system])
        return NULL;
    return &carousel->library->games[carousel->library->first[carousel->system] + at];
}

static void move(carousel_t *carousel, int step)
{
    if (!carousel_game(carousel, step))
        return;
    carousel->at[carousel->system] += step;
    int from = carousel->slide + step * CART_SPACING;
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

static bool in_box(const input_t *input, int middle)
{
    return input->touch_x >= middle - CART_BOX_W / 2 && input->touch_x < middle + CART_BOX_W / 2
        && input->touch_y >= SMALL_CART_Y - CART_BOX_H / 2 && input->touch_y < SMALL_CART_Y + CART_BOX_H / 2;
}

static action_t touch_action(carousel_t *carousel, const input_t *input)
{
    if (input->touch_y >= FOOTER_Y - 4)
    {
        if (input->touch_x < FOOTER_TOUCH)
            return ACTION_OPEN_SETTINGS;
        return input->touch_x >= SCREEN_RIGHT - FOOTER_TOUCH ? ACTION_PLAY : ACTION_NONE;
    }
    if (in_box(input, MIDDLE_X))
        return ACTION_PLAY;
    if (in_box(input, MIDDLE_X - CART_SPACING))
        move(carousel, -1);
    else if (in_box(input, MIDDLE_X + CART_SPACING))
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

bool carousel_step(carousel_t *carousel)
{
    bool moving = false;
    if (carousel->slide_from != 0)
    {
        int left = SLIDE_FRAMES - ++carousel->slide_frame;
        carousel->slide = carousel->slide_from * left * left / (SLIDE_FRAMES * SLIDE_FRAMES);
        moving = left > 0;
        if (!moving)
            carousel->slide_from = 0;
    }
    if (carousel->motion != MOTION_NONE && carousel->frame < MOTION_FRAMES)
    {
        carousel->frame++;
        moving |= carousel->frame < MOTION_FRAMES;
        if (carousel->motion == MOTION_EJECT && carousel->frame == MOTION_FRAMES)
            carousel->motion = MOTION_NONE;
    }
    return moving;
}

int carousel_travel(const carousel_t *carousel, int distance)
{
    int left = MOTION_FRAMES - carousel->frame;
    int remaining = distance * left * left / (MOTION_FRAMES * MOTION_FRAMES);
    if (carousel->motion == MOTION_INSERT)
        return distance - remaining;
    return carousel->motion == MOTION_EJECT ? remaining : 0;
}

static settings_action_t change_volume(settings_t *settings, int step)
{
    int volume = (int)settings->volume + step;
    if (volume < 0 || volume >= VOLUME_COUNT)
        return SETTINGS_STAY;
    settings->volume = volume;
    return SETTINGS_CHANGED;
}

static settings_action_t touch_settings(int *row, settings_t *settings, const input_t *input)
{
    if (input->touch_y >= FOOTER_Y - 4)
        return input->touch_x < FOOTER_TOUCH ? SETTINGS_CLOSE : SETTINGS_STAY;
    int touched = input->touch_y < ROW_Y ? -1 : (input->touch_y - ROW_Y) / ROW_STEP;
    if (touched < 0 || touched >= ROW_COUNT)
        return SETTINGS_STAY;
    *row = touched;
    if (touched == ROW_PICO_LAUNCHER)
        return SETTINGS_PICO_LAUNCHER;
    if (input->touch_x < VALUE_X)
        return SETTINGS_STAY;
    return change_volume(settings, input->touch_x < VALUE_MIDDLE ? -1 : 1);
}

settings_action_t settings_input(int *row, settings_t *settings, const input_t *input)
{
    if (input->b || input->start)
        return SETTINGS_CLOSE;
    if (input->touched)
        return touch_settings(row, settings, input);
    if (input->up && *row > 0)
        (*row)--;
    else if (input->down && *row < ROW_COUNT - 1)
        (*row)++;
    else if (*row == ROW_VOLUME && input->left != input->right)
        return change_volume(settings, input->right ? 1 : -1);
    else if (*row == ROW_PICO_LAUNCHER && input->a)
        return SETTINGS_PICO_LAUNCHER;
    return SETTINGS_STAY;
}
