#include <stdio.h>
#include <string.h>
#include <time.h>

#include <fat.h>
#include <nds.h>

#include "facecache.h"
#include "font_large_bin.h"
#include "font_small_bin.h"
#include "launch.h"
#include "plain_gb_bin.h"
#include "plain_gba_bin.h"
#include "plain_gbc_bin.h"
#include "plain_nds_bin.h"
#include "prelaunch.h"
#include "screens.h"
#include "sound.h"
#include "video.h"

#define ROOT "fat:"
#define ROOT_LENGTH (sizeof(ROOT) - 1)
#define PICO_LAUNCHER "pico-launcher.nds"
#define DEFAULT_LAUNCHER "fat:/_picoboot.nds"
#define STATUS_FRAMES 60
#define FOOTER_TOUCH_W 90

static const char *const emulators[SYSTEM_COUNT] = {
    [SYSTEM_GBA] = "fat:/_slot/GBARunner3.nds",
    [SYSTEM_GBC] = "fat:/_slot/gameyob.nds",
    [SYSTEM_GB] = "fat:/_slot/gameyob.nds",
};

static const volatile char marker[] = "ds-carousel-launcher";
static font_t small;
static font_t large;
static face_cache_t cache;
static const theme_t theme = { &small, &large, face_cache_get, &cache };
static library_t library;
static carousel_t carousel;
static settings_t settings;
static status_t status;
static const char *launcher = DEFAULT_LAUNCHER;

static void read_input(input_t *input)
{
    scanKeys();
    u32 down = keysDown();
    u32 repeat = keysDownRepeat();
    *input = (input_t){
        .left = down & KEY_LEFT,
        .right = down & KEY_RIGHT,
        .up = down & KEY_UP,
        .down = down & KEY_DOWN,
        .l = down & KEY_L,
        .r = down & KEY_R,
        .a = down & KEY_A,
        .b = down & KEY_B,
        .start = down & KEY_START,
        .repeat_left = repeat & KEY_LEFT,
        .repeat_right = repeat & KEY_RIGHT,
        .touched = down & KEY_TOUCH,
    };
    if (input->touched)
    {
        touchPosition touch;
        touchRead(&touch);
        input->touch_x = touch.px;
        input->touch_y = touch.py;
    }
}

static bool read_status(void)
{
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    u32 battery = getBatteryLevel();
    status_t fresh = {
        .hour = local->tm_hour,
        .minute = local->tm_min,
        .battery = battery & BATTERY_LEVEL_MASK,
        .charging = battery & BATTERY_CHARGER_CONNECTED,
    };
    bool changed = fresh.hour != status.hour || fresh.minute != status.minute
        || fresh.battery != status.battery || fresh.charging != status.charging;
    status = fresh;
    return changed;
}

static void draw_carousel(void)
{
    draw_carousel_top(video_canvas(true), &theme, &carousel, &status);
    draw_carousel_bottom(video_canvas(false), &theme, &carousel);
    video_show(true, true);
}

static bool ask(const char *title, const char *body, const char *yes)
{
    draw_message(video_canvas(false), &theme, title, body, "B Back", yes);
    video_show(false, true);
    while (true)
    {
        input_t input;
        swiWaitForVBlank();
        read_input(&input);
        bool footer = input.touched && input.touch_y >= FOOTER_Y - 4;
        if (input.b || (footer && input.touch_x < FOOTER_TOUCH_W))
            return false;
        if (yes && (input.a || (footer && input.touch_x >= SCREEN_W - FOOTER_TOUCH_W)))
            return true;
    }
}

static void stop(const char *title, const char *body)
{
    draw_message(video_canvas(false), &theme, title, body, NULL, NULL);
    video_show(true, true);
    while (true)
        swiWaitForVBlank();
}

static void run_motion(motion_t motion, system_id_t system)
{
    carousel_start_motion(&carousel, motion);
    int frames = sound_play(system, motion == MOTION_INSERT, settings.volume);
    bool moving = true;
    while (moving || frames > 0)
    {
        if (moving)
        {
            moving = carousel_step(&carousel);
            draw_carousel();
        }
        else
            swiWaitForVBlank();
        frames--;
    }
}

static void load_faces(void)
{
    while (face_cache_load_next(&cache, &carousel))
        ;
}

static void set_seated(const game_t *game, bool seated)
{
    last_game_t last = { .seated = seated, .system = game->system };
    snprintf(last.path, sizeof(last.path), "%s", game->path + ROOT_LENGTH + 1);
    last_game_write(ROOT, &last);
}

static bool may_start(const game_t *game)
{
    const char *missing = missing_part(ROOT, game->system);
    if (missing)
    {
        ask("Missing file", missing, NULL);
        return false;
    }
    const char *path = game->path + ROOT_LENGTH + 1;
    if (game->system == SYSTEM_NDS && !ds_can_eject(game->path) && !was_told(ROOT, path))
    {
        if (!ask("No eject", "This game cannot be ejected. To leave it, turn the console off.", "A Play"))
            return false;
        mark_told(ROOT, path);
    }
    if (backup_save(ROOT, game) == BACKUP_FAILED)
        return ask("No backup", "The save could not be backed up. Play anyway?", "A Play");
    return true;
}

static void play(const game_t *game)
{
    if (!may_start(game))
        return;
    set_seated(game, true);
    load_faces();
    run_motion(MOTION_INSERT, game->system);
    const char *emulator = emulators[game->system];
    launch_t request = {
        .rom = emulator ? emulator : game->path,
        .argument = emulator ? game->path : NULL,
        .launcher = launcher,
        .menu = game->system == SYSTEM_NDS,
    };
    const char *problem = launch(&request);
    set_seated(game, false);
    run_motion(MOTION_EJECT, game->system);
    ask("Could not start", problem, NULL);
}

static void open_pico_launcher(void)
{
    const char *path = ROOT "/" PICO_LAUNCHER;
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        ask("Missing file", PICO_LAUNCHER, NULL);
        return;
    }
    fclose(file);
    launch_t request = { .rom = path, .launcher = launcher };
    ask("Could not start", launch(&request), NULL);
}

static void run_settings(void)
{
    int row = ROW_VOLUME;
    bool changed = true;
    while (true)
    {
        if (changed)
            draw_settings(video_canvas(false), &theme, &settings, row);
        video_show(false, changed);
        input_t input;
        int before = row;
        read_input(&input);
        settings_action_t action = settings_input(&row, &settings, &input);
        changed = row != before || action != SETTINGS_STAY;
        if (action == SETTINGS_CLOSE)
            return;
        if (action == SETTINGS_PICO_LAUNCHER)
            open_pico_launcher();
        if (action == SETTINGS_CHANGED)
        {
            settings_write(ROOT, &settings);
            sound_play(carousel.system, true, settings.volume);
        }
    }
}

static void open_art(void)
{
    const struct
    {
        const void *data;
        size_t size;
    } plain[SYSTEM_COUNT] = {
        [SYSTEM_NDS] = { plain_nds_bin, plain_nds_bin_size },
        [SYSTEM_GBA] = { plain_gba_bin, plain_gba_bin_size },
        [SYSTEM_GBC] = { plain_gbc_bin, plain_gbc_bin_size },
        [SYSTEM_GB] = { plain_gb_bin, plain_gb_bin_size },
    };
    font_open(&small, font_small_bin, font_small_bin_size);
    font_open(&large, font_large_bin, font_large_bin_size);
    cache.root = ROOT;
    cache.fonts[FACE_SMALL] = &small;
    cache.fonts[FACE_LARGE] = &large;
    for (int system = 0; system < SYSTEM_COUNT; system++)
        for (int size = FACE_SMALL; size <= FACE_LARGE; size++)
            face_parse(plain[system].data, plain[system].size, size, &cache.plain[system][size]);
}

static void open_library(void)
{
    canvas_clear(video_canvas(true), BACKDROP);
    if (!fatInitDefault())
        stop("No card", "The SD card could not be read.");
    settings_read(ROOT, &settings);
    if (!library_scan(&library, ROOT))
        stop("Too many games", "There is not enough memory to list them all.");
    last_game_t last;
    bool found = last_game_read(ROOT, &last);
    carousel_init(&carousel, &library, found ? last.path : NULL);
    const game_t *game = carousel_game(&carousel, 0);
    if (!found || !last.seated)
        return;
    last.seated = false;
    last_game_write(ROOT, &last);
    if (game && strcmp(game->path + ROOT_LENGTH + 1, last.path) == 0)
    {
        load_faces();
        run_motion(MOTION_EJECT, game->system);
    }
}

int main(int argc, char **argv)
{
    if (marker[0] && argc > 0 && argv[0] && argv[0][0])
        launcher = argv[0];
    video_init();
    sound_init();
    open_art();
    read_status();
    open_library();
    keysSetRepeat(20, 5);
    bool changed = true;
    int frame = 0;
    while (true)
    {
        input_t input;
        read_input(&input);
        system_id_t system = carousel.system;
        action_t action = carousel_input(&carousel, &input);
        changed |= system != carousel.system;
        if (action == ACTION_PLAY)
            play(carousel_game(&carousel, 0));
        else if (action == ACTION_OPEN_SETTINGS)
            run_settings();
        changed |= action != ACTION_NONE;
        changed |= carousel.slide != 0;
        carousel_step(&carousel);
        changed |= face_cache_load_next(&cache, &carousel);
        if (++frame % STATUS_FRAMES == 0)
            changed |= read_status();
        if (changed)
            draw_carousel();
        else
            swiWaitForVBlank();
        changed = false;
    }
}
