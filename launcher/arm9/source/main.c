#include <stdio.h>
#include <string.h>
#include <time.h>

#include <fat.h>
#include <nds.h>

#include "facecache.h"
#include "font_large_bin.h"
#include "font_small_bin.h"
#include "font_tiny_bin.h"
#include "launch.h"
#include "motion.h"
#include "plain_gb_bin.h"
#include "plain_gba_bin.h"
#include "plain_gbc_bin.h"
#include "plain_nds_bin.h"
#include "prelaunch.h"
#include "request.h"
#include "screens.h"
#include "slot_ds_back_bin.h"
#include "slot_ds_front_bin.h"
#include "slot_gba_back_bin.h"
#include "slot_gba_front_bin.h"
#include "sound.h"
#include "strip.h"
#include "table_bin.h"
#include "video.h"

#define ROOT "fat:"
#define ROOT_LENGTH (sizeof(ROOT) - 1)
#define PICO_LAUNCHER "pico-launcher.nds"
#define LAUNCHER "fat:/_picoboot.nds"
#define STATUS_FRAMES 60

static const char *const emulators[SYSTEM_COUNT] = {
    [SYSTEM_GBA] = "fat:/_slot/GBARunner3.nds",
    [SYSTEM_GBC] = "fat:/_slot/gameyob.nds",
    [SYSTEM_GB] = "fat:/_slot/gameyob.nds",
};

static const volatile char marker[] = "ds-carousel-launcher";
static font_t tiny;
static font_t small;
static font_t large;
static image_t table;
static image_t slots[SLOT_COUNT][SLOT_LAYERS];
static face_cache_t cache;
static const theme_t theme = {
    .tiny = &tiny,
    .small = &small,
    .large = &large,
    .table = &table,
    .slot = {
        [SLOT_CART] = { &slots[SLOT_CART][SLOT_BACK], &slots[SLOT_CART][SLOT_FRONT] },
        [SLOT_CARD] = { &slots[SLOT_CARD][SLOT_BACK], &slots[SLOT_CARD][SLOT_FRONT] },
    },
    .face = face_cache_get,
    .art = face_cache_art,
    .context = &cache,
};
static library_t library;
static carousel_t carousel;
static settings_t settings;
static status_t status;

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

static void draw_carousel(bool top_too, bool bottom_too)
{
    if (top_too)
        draw_carousel_top(video_canvas(true), &theme, &carousel, &status);
    if (bottom_too)
        draw_carousel_bottom(video_canvas(false), &theme, &carousel, &status);
    video_show(top_too, bottom_too);
}

static bool ask(const char *title, const char *body, const char *yes)
{
    draw_message(video_canvas(false), &theme, title, body, "B BACK", yes);
    video_show(false, true);
    while (true)
    {
        input_t input;
        swiWaitForVBlank();
        read_input(&input);
        char key = footer_key(&input);
        if (input.b || key == 'B')
            return false;
        if (yes && (input.a || key == 'A'))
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

static void load_pictures(void)
{
    while (face_cache_load_next(&cache, &carousel) || art_cache_load(&cache, &carousel))
        ;
}

static void run_motion(motion_t motion, system_id_t system)
{
    carousel_start_motion(&carousel, motion);
    load_pictures();
    int sound_frame = motion_sound_frame(motion, system);
    bool sounded = false;
    bool moving = true;
    draw_carousel(true, true);
    video_elapsed();
    while (moving)
    {
        moving = carousel_step(&carousel, video_elapsed());
        if (!sounded && carousel.frame >= sound_frame)
        {
            sound_play(system, motion == MOTION_INSERT);
            sounded = true;
        }
        draw_carousel(system == SYSTEM_NDS, true);
    }
}

static void set_seated(const game_t *game, bool seated)
{
    last_game_t last = { .seated = seated, .system = game->system };
    snprintf(last.path, sizeof(last.path), "%s", game->path + ROOT_LENGTH + 1);
    last_game_write(ROOT, &last);
}

static void remember_place(int frames)
{
    const game_t *game = carousel_rested(&carousel, frames);
    if (game)
        set_seated(game, false);
}

static bool may_start(const game_t *game)
{
    const char *missing = missing_part(ROOT, game->system);
    if (missing)
    {
        ask("MISSING FILE", missing, NULL);
        return false;
    }
    const char *path = game->path + ROOT_LENGTH + 1;
    if (game->system == SYSTEM_NDS && !ds_can_eject(game->path) && !was_told(ROOT, path))
    {
        if (!ask("NO EJECT", "This game cannot be ejected. To leave it, turn the console off.", "A PLAY"))
            return false;
        mark_told(ROOT, path);
    }
    if (backup_save(ROOT, game) == BACKUP_FAILED)
        return ask("NO BACKUP", "The save could not be backed up. Play anyway?", "A PLAY");
    return true;
}

static void seat_in_menus(const game_t *game)
{
    static uint16_t strip[STRIP_PIXELS];
    draw_strip(strip, &theme, game);
    strip_write(ROOT, strip);
}

static void play(const game_t *game, bool quietly)
{
    if (!may_start(game))
        return;
    set_seated(game, true);
    request_prepare(ROOT);
    load_pictures();
    seat_in_menus(game);
    if (quietly)
        canvas_rect(video_canvas(false), 0, 0, SCREEN_W, SCREEN_H, OPAQUE);
    else
        run_motion(MOTION_INSERT, game->system);
    const char *emulator = emulators[game->system];
    launch_t request = {
        .rom = emulator ? emulator : game->path,
        .argument = emulator ? game->path : NULL,
        .launcher = LAUNCHER,
        .menu = game->system == SYSTEM_NDS,
    };
    if (request.menu)
    {
        draw_loading(video_canvas(true), &theme, game);
        video_show(true, false);
        request.loading = video_canvas(true)->pixels;
    }
    const char *problem = launch(&request);
    set_seated(game, false);
    run_motion(MOTION_EJECT, game->system);
    ask("COULD NOT START", problem, NULL);
}

static void open_pico_launcher(void)
{
    const char *path = ROOT "/" PICO_LAUNCHER;
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        ask("MISSING FILE", PICO_LAUNCHER, NULL);
        return;
    }
    fclose(file);
    launch_t request = { .rom = path, .launcher = LAUNCHER };
    ask("COULD NOT START", launch(&request), NULL);
}

static void run_settings(void)
{
    int row = 0;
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
        if (action == SETTINGS_CHANGED && !settings_write(ROOT, &settings))
        {
            settings_read(ROOT, &settings);
            ask("CAN'T WRITE TO SD CARD", "The setting was not saved.", NULL);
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
    font_open(&tiny, font_tiny_bin, font_tiny_bin_size);
    font_open(&small, font_small_bin, font_small_bin_size);
    font_open(&large, font_large_bin, font_large_bin_size);
    image_parse(table_bin, table_bin_size, &table);
    image_parse(slot_gba_back_bin, slot_gba_back_bin_size, &slots[SLOT_CART][SLOT_BACK]);
    image_parse(slot_gba_front_bin, slot_gba_front_bin_size, &slots[SLOT_CART][SLOT_FRONT]);
    image_parse(slot_ds_back_bin, slot_ds_back_bin_size, &slots[SLOT_CARD][SLOT_BACK]);
    image_parse(slot_ds_front_bin, slot_ds_front_bin_size, &slots[SLOT_CARD][SLOT_FRONT]);
    cache.root = ROOT;
    cache.fonts[FACE_SIDE] = &tiny;
    cache.fonts[FACE_MIDDLE] = &small;
    for (int system = 0; system < SYSTEM_COUNT; system++)
        face_parse(plain[system].data, plain[system].size, &cache.plain[system]);
}

static void open_library(void)
{
    draw_table(video_canvas(true), &theme);
    draw_table(video_canvas(false), &theme);
    if (!fatInitDefault())
        stop("NO CARD", "The SD card could not be read.");
    settings_read(ROOT, &settings);
    if (!library_scan(&library, ROOT))
        stop("TOO MANY GAMES", "There is not enough memory to list them all.");
    request_t request = request_take(ROOT);
    last_game_t last;
    bool found = last_game_read(ROOT, &last);
    carousel_init(&carousel, &library, found ? last.path : NULL);
    const game_t *game = carousel_game(&carousel, 0);
    if (!found || !last.seated)
        return;
    last.seated = false;
    last_game_write(ROOT, &last);
    if (!game || strcmp(game->path + ROOT_LENGTH + 1, last.path) != 0)
        return;
    if (request == REQUEST_RESTART)
    {
        play(game, true);
        return;
    }
    run_motion(MOTION_EJECT, game->system);
    if (request == REQUEST_STATE_FAILED)
        ask("CAN'T WRITE TO SD CARD", "The state could not be saved. Your game's own save is safe.", NULL);
}

int main(void)
{
    (void)marker[0];
    video_init();
    sound_init();
    open_art();
    read_status();
    open_library();
    load_pictures();
    keysSetRepeat(20, 5);
    bool top_changed = true;
    bool bottom_changed = true;
    int frame = 0;
    while (true)
    {
        input_t input;
        read_input(&input);
        system_id_t system = carousel.system;
        action_t action = carousel_input(&carousel, &input);
        if (action == ACTION_PLAY)
            play(carousel_game(&carousel, 0), false);
        else if (action == ACTION_OPEN_SETTINGS)
        {
            remember_place(REST_FRAMES);
            run_settings();
        }
        int frames = video_elapsed();
        remember_place(frames);
        if (action != ACTION_NONE || (frame += frames) >= STATUS_FRAMES)
        {
            frame = 0;
            if (read_status() || action != ACTION_NONE)
                top_changed = bottom_changed = true;
        }
        bottom_changed |= system != carousel.system || carousel.slide != 0;
        carousel_step(&carousel, frames);
        if (art_cache_load(&cache, &carousel))
            top_changed = true;
        else
            bottom_changed |= face_cache_load_next(&cache, &carousel);
        bool top_ready = top_changed && carousel.slide == 0;
        draw_carousel(top_ready, bottom_changed);
        top_changed &= !top_ready;
        bottom_changed = false;
    }
}
