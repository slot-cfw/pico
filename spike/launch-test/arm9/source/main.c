#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include <fat.h>
#include <nds.h>
#include <nds/arm9/dldi.h>

#include "ds_eject_bin.h"
#include "ds_insert_bin.h"
#include "eject_bin.h"
#include "insert_bin.h"
#include "launch.h"
#include "picoLoader7.h"

#define MAX_GAMES 128
#define ROWS 16
#define SOUND_HZ 48000
#define STATE_DIR "fat:/_slot"
#define SEATED_PATH "fat:/_slot/seated.txt"
#define GBA_APP "fat:/_slot/GBARunner3.nds"
#define GB_APP "fat:/_slot/gameyob.nds"
#define DEFAULT_LAUNCHER "fat:/_picoboot.nds"

typedef enum
{
    SYSTEM_NDS,
    SYSTEM_GBA,
    SYSTEM_GBC,
    SYSTEM_GB,
    SYSTEM_COUNT,
} system_id_t;

typedef struct
{
    const char *name;
    const char *extensions[2];
    const char *app;
} system_info_t;

typedef struct
{
    system_id_t system;
    char path[240];
} game_t;

static const system_info_t systems[SYSTEM_COUNT] = {
    [SYSTEM_NDS] = { "NDS", { ".nds", NULL }, NULL },
    [SYSTEM_GBA] = { "GBA", { ".gba", NULL }, GBA_APP },
    [SYSTEM_GBC] = { "GBC", { ".gbc", ".gb" }, GB_APP },
    [SYSTEM_GB] = { "GB", { ".gb", ".gbc" }, GB_APP },
};

static game_t games[MAX_GAMES];
static int game_count = 0;
static PrintConsole top;
static PrintConsole bottom;

static void play(system_id_t system, bool insert)
{
    const void *data = insert ? insert_bin : eject_bin;
    u32 size = insert ? insert_bin_size : eject_bin_size;
    if (system == SYSTEM_NDS)
    {
        data = insert ? ds_insert_bin : ds_eject_bin;
        size = insert ? ds_insert_bin_size : ds_eject_bin_size;
    }
    soundPlaySample(data, SoundFormat_16Bit, size, SOUND_HZ, 127, 0, false, 0);
    soundPlaySample(data, SoundFormat_16Bit, size, SOUND_HZ, 127, 127, false, 0);
    int frames = size / 2 * 60 / SOUND_HZ + 4;
    while (frames--)
        swiWaitForVBlank();
}

static bool has_extension(const char *name, const char *extension)
{
    size_t length = strlen(name);
    size_t tail = strlen(extension);
    return length > tail && strcasecmp(name + length - tail, extension) == 0;
}

static void scan(system_id_t system)
{
    char folder[32];
    snprintf(folder, sizeof(folder), "fat:/Games/%s", systems[system].name);
    DIR *dir = opendir(folder);
    if (!dir)
        return;
    struct dirent *entry;
    while (game_count < MAX_GAMES && (entry = readdir(dir)))
    {
        if (entry->d_name[0] == '.')
            continue;
        bool wanted = false;
        for (int i = 0; i < 2; i++)
        {
            const char *extension = systems[system].extensions[i];
            wanted |= extension && has_extension(entry->d_name, extension);
        }
        if (!wanted || strlen(folder) + strlen(entry->d_name) + 2 > sizeof(games[0].path))
            continue;
        game_t *game = &games[game_count++];
        game->system = system;
        strcpy(game->path, folder);
        strcat(game->path, "/");
        strcat(game->path, entry->d_name);
    }
    closedir(dir);
}

static bool take_seated(game_t *game)
{
    FILE *file = fopen(SEATED_PATH, "r");
    if (!file)
        return false;
    int system = -1;
    bool valid = fscanf(file, "%d %239[^\n]", &system, game->path) == 2
        && system >= 0 && system < SYSTEM_COUNT;
    fclose(file);
    remove(SEATED_PATH);
    game->system = system;
    return valid;
}

static bool write_seated(const game_t *game)
{
    mkdir(STATE_DIR, 0777);
    FILE *file = fopen(SEATED_PATH, "w");
    if (!file)
        return false;
    bool written = fprintf(file, "%d %s\n", game->system, game->path) > 0;
    return fclose(file) == 0 && written;
}

static void draw(int selected)
{
    consoleSelect(&bottom);
    consoleClear();
    int first = selected - ROWS / 2;
    if (first > game_count - ROWS)
        first = game_count - ROWS;
    if (first < 0)
        first = 0;
    for (int i = first; i < game_count && i < first + ROWS; i++)
    {
        const char *name = strrchr(games[i].path, '/') + 1;
        printf("%c%-4s%.26s\n", i == selected ? '>' : ' ', systems[games[i].system].name, name);
    }
    if (game_count == 0)
        printf("No games in Games/NDS, GBA,\nGBC or GB\n");
    printf("\x1b[20;0HA launch, Start no DS menu\nX insert, Y eject sound\nEject L+R+Select Menu L+R+Start");
}

static void start(const game_t *game, const char *launcher, bool menu)
{
    consoleSelect(&top);
    printf("\nLaunching\n%.90s\n", game->path);
    const char *app = systems[game->system].app;
    if (access(app ? app : game->path, F_OK) != 0)
    {
        printf("Missing %s\n", app ? app : game->path);
        return;
    }
    if (!write_seated(game))
        printf("Could not write seated.txt\n");
    play(game->system, true);
    launch_t request = {
        .rom = app ? app : game->path,
        .argument = app ? game->path : NULL,
        .launcher = launcher,
        .menu = menu && game->system == SYSTEM_NDS,
    };
    printf("Failed: %s\n", launch(&request));
}

int main(int argc, char **argv)
{
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    consoleInit(&top, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottom, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    soundEnable();

    consoleSelect(&top);
    printf("slot launch test\n\n");
    if (!fatInitDefault())
    {
        printf("SD card did not mount\n");
        while (true)
            swiWaitForVBlank();
    }

    const char *launcher = argc > 0 && argv[0] && argv[0][0] ? argv[0] : DEFAULT_LAUNCHER;
    const char *frames = NULL;
    for (int i = 1; i < argc; i++)
        if (strncmp(argv[i], PLOAD_PLAY_FRAMES_ARGUMENT, strlen(PLOAD_PLAY_FRAMES_ARGUMENT)) == 0)
            frames = argv[i] + strlen(PLOAD_PLAY_FRAMES_ARGUMENT);

    printf("Launcher: %s\n", launcher);
    printf("Card: %.28s\n", io_dldi_data->friendlyName);
    printf("In-game exit: %s\n", frames ? frames : "no");

    game_t seated;
    if (take_seated(&seated))
    {
        printf("Ejecting %s\n%.90s\n", systems[seated.system].name, seated.path);
        play(seated.system, false);
    }

    for (int i = 0; i < SYSTEM_COUNT; i++)
        scan(i);

    int selected = 0;
    draw(selected);
    keysSetRepeat(20, 5);
    while (true)
    {
        swiWaitForVBlank();
        scanKeys();
        u32 repeat = keysDownRepeat();
        u32 down = keysDown();
        system_id_t system = game_count > 0 ? games[selected].system : SYSTEM_GBA;
        if (down & KEY_X)
            play(system, true);
        if (down & KEY_Y)
            play(system, false);
        if (game_count == 0)
            continue;
        if (repeat & KEY_DOWN)
            draw(selected = (selected + 1) % game_count);
        if (repeat & KEY_UP)
            draw(selected = (selected + game_count - 1) % game_count);
        if (down & (KEY_A | KEY_START))
            start(&games[selected], launcher, down & KEY_A);
    }
}
