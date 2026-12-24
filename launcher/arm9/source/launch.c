#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <nds.h>
#include <nds/arm9/dldi.h>

#include "handoff.h"
#include "launch.h"
#include "menu.h"
#include "picoLoader7.h"
#include "video.h"

#define LOADER9_PATH "fat:/_pico/picoLoader9.bin"
#define LOADER7_PATH "fat:/_pico/picoLoader7.bin"
#define MENU9_PATH "fat:/_slot/menu/picoLoader9.bin"
#define MENU7_PATH "fat:/_slot/menu/picoLoader7.bin"
#define LOADER9_VRAM ((u16 *)0x06800000)
#define LOADER7_VRAM ((u16 *)0x06840000)
#define LOADER_MAX (128 * 1024)
#define LOADER7_OFFSET 0x3ffff
#define LOADING_BAR_AT 0x06838000
#define LOADING_BAR_MAGIC 0x5241424c

static u16 *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    u16 *data = NULL;
    if (length > 0 && length <= LOADER_MAX)
        data = calloc(1, (length + 3) & ~3);
    if (data && fread(data, 1, length, file) != (size_t)length)
    {
        free(data);
        data = NULL;
    }
    fclose(file);
    *size = length;
    return data;
}

static void copy_to_vram(volatile u16 *to, const void *from, size_t size)
{
    const u16 *source = from;
    for (size_t i = 0; i < (size + 1) / 2; i++)
        to[i] = source[i];
}

__attribute__((target("arm"), noinline))
static void allow_execution_everywhere(void)
{
    u32 permissions = 0x33333333;
    asm volatile("mcr p15, 0, %0, c5, c0, 3" : : "r"(permissions));
}

static void show_loading(const uint16_t *pixels)
{
    vu32 *bar = (vu32 *)LOADING_BAR_AT;
    vramSetBankB(VRAM_B_LCD);
    copy_to_vram(VRAM_B, pixels, SCREEN_W * SCREEN_H * 2);
    for (int i = 0; i < 16; i++)
        bar[i] = 0;
    bar[1] = MENU_BAR_X;
    bar[2] = MENU_BAR_Y;
    bar[3] = MENU_BAR_W;
    bar[4] = MENU_BAR_H;
    bar[0] = LOADING_BAR_MAGIC;
    swiWaitForVBlank();
    BG_PALETTE_SUB[0] = 0;
    REG_DISPCNT_SUB = 1 << 16;
    lcdMainOnTop();
    REG_DISPCNT = 2 << 16 | 1 << 18;
}

const char *launch(const launch_t *request)
{
    static pload_params_t params;
    static char launcher[256] __attribute__((aligned(4)));

    if (strlen(request->rom) >= sizeof(params.romPath)
        || (request->argument && strlen(request->argument) + strlen(request->launcher) + 2 > sizeof(params.arguments))
        || strlen(request->launcher) >= sizeof(launcher))
        return "path is too long";

    size_t size9 = 0;
    size_t size7 = 0;
    u16 *loader9 = read_file(request->menu ? MENU9_PATH : LOADER9_PATH, &size9);
    u16 *loader7 = read_file(request->menu ? MENU7_PATH : LOADER7_PATH, &size7);
    if (!loader9 || !loader7)
    {
        free(loader9);
        free(loader7);
        return "picoLoader9.bin or picoLoader7.bin could not be read";
    }

    memset(&params, 0, sizeof(params));
    memset(launcher, 0, sizeof(launcher));
    strcpy(params.romPath, request->rom);
    strcpy(launcher, request->launcher);
    if (request->argument)
    {
        size_t first = strlen(request->argument) + 1;
        strcpy(params.arguments, request->argument);
        strcpy(params.arguments + first, request->launcher);
        params.argumentsLength = first + strlen(request->launcher) + 1;
    }

    fifoSendValue32(HANDOFF_FIFO, HANDOFF_REQUEST);
    while (!fifoCheckValue32(HANDOFF_FIFO))
        swiWaitForVBlank();
    fifoGetValue32(HANDOFF_FIFO);

    if (request->loading)
    {
        video_settle();
        show_loading(request->loading);
    }
    else
        video_darken();
    REG_IME = 0;
    for (int i = 0; i < 4; i++)
        DMA_CR(i) = 0;
    if (!request->loading)
    {
        REG_DISPCNT = 0;
        REG_DISPCNT_SUB = 0;
    }

    vramSetBankA(VRAM_A_LCD);
    vramSetBankB(VRAM_B_LCD);
    if (!request->loading)
        *(vu32 *)LOADING_BAR_AT = 0;
    vramSetBankC(VRAM_C_LCD);
    vramSetBankD(VRAM_D_LCD);
    copy_to_vram(LOADER9_VRAM, loader9, size9);
    copy_to_vram(LOADER7_VRAM, loader7, size7);

    pload_header7_t *header = (pload_header7_t *)LOADER7_VRAM;
    header->dldiDriver = (void *)io_dldi_data;
    header->bootDrive = PLOAD_BOOT_DRIVE_DLDI;
    copy_to_vram((u16 *)&header->loadParams, &params, sizeof(params));
    if (header->apiVersion >= 2)
        copy_to_vram((u16 *)&header->v2.launcherPath, launcher, sizeof(launcher));
    if (header->apiVersion >= 3)
        header->v3.cheats = NULL;
    if (!request->menu && header->enhanced.magic == PLOAD_ENHANCED_MAGIC)
    {
        header->enhanced.flags = PLOAD_ENHANCED_FLAG_COUNT_PLAY_TIME;
        if (((u32)header->entryPoint & LOADER7_OFFSET) >= offsetof(pload_header7_t, enhanced.reserved))
            header->enhanced.exitComboKeys = KEY_L | KEY_R | KEY_SELECT;
    }

    sysSetBusOwners(false, false);
    DC_FlushAll();
    IC_InvalidateAll();
    allow_execution_everywhere();

    vramSetBankC(VRAM_C_ARM7_0x06000000);
    vramSetBankD(VRAM_D_ARM7_0x06020000);
    ((void (*)(void))LOADER9_VRAM)();
    return NULL;
}
