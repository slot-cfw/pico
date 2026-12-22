#include "video.h"

#include <nds.h>

#define SCREEN_BYTES (SCREEN_W * SCREEN_H * 2)
#define DARKEST 16

static uint16_t pixels[2][SCREEN_W * SCREEN_H] __attribute__((aligned(32)));
static canvas_t canvases[2] = {
    { pixels[0], SCREEN_W, SCREEN_H },
    { pixels[1], SCREEN_W, SCREEN_H },
};
static u16 *targets[2];
static volatile int refreshes;
static volatile int darkness = DARKEST;
static volatile bool lighting;

void __real_vramDefault(void);

void __wrap_vramDefault(void)
{
    setBrightness(3, -DARKEST);
    __real_vramDefault();
}

static void count_refresh(void)
{
    refreshes++;
    if (!lighting)
        return;
    darkness--;
    setBrightness(3, -darkness);
    lighting = darkness > 0;
}

void video_init(void)
{
    setBrightness(3, -DARKEST);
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
    bool dark = darkness == DARKEST;
    swiWaitForVBlank();
    if (top || dark)
        copy(1);
    if (bottom || dark)
        copy(0);
    if (dark)
        lighting = true;
}

void video_settle(void)
{
    while (lighting)
        swiWaitForVBlank();
}

void video_darken(void)
{
    video_settle();
    while (darkness < DARKEST)
    {
        swiWaitForVBlank();
        darkness += 2;
        setBrightness(3, -darkness);
    }
}

int video_elapsed(void)
{
    static int seen;
    int now = refreshes;
    int passed = now - seen;
    seen = now;
    return passed;
}
