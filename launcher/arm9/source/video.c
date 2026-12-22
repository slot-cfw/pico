#include "video.h"

#include <nds.h>

#define SCREEN_BYTES (SCREEN_W * SCREEN_H * 2)

static uint16_t pixels[2][SCREEN_W * SCREEN_H] __attribute__((aligned(32)));
static canvas_t canvases[2] = {
    { pixels[0], SCREEN_W, SCREEN_H },
    { pixels[1], SCREEN_W, SCREEN_H },
};
static u16 *targets[2];
static volatile int refreshes;

static void count_refresh(void)
{
    refreshes++;
}

void video_init(void)
{
    setBrightness(3, 0);
    lcdMainOnTop();
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    targets[0] = bgGetGfxPtr(bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0));
    targets[1] = bgGetGfxPtr(bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0));
    irqSet(IRQ_VBLANK, count_refresh);
    irqEnable(IRQ_VBLANK);
}

canvas_t *video_canvas(bool top)
{
    return &canvases[top];
}

static void copy(int screen)
{
    DC_FlushRange(pixels[screen], SCREEN_BYTES);
    dmaCopyWords(3, pixels[screen], targets[screen], SCREEN_BYTES);
}

void video_show(bool top, bool bottom)
{
    swiWaitForVBlank();
    if (top)
        copy(1);
    if (bottom)
        copy(0);
}

int video_elapsed(void)
{
    static int seen;
    int now = refreshes;
    int passed = now - seen;
    seen = now;
    return passed;
}
