#include <nds.h>

#include "handoff.h"
#include "picoLoader7.h"

static volatile bool handoff_requested = false;

static void on_vblank(void)
{
    inputGetAndSend();
}

static void on_handoff(u32 value, void *userdata)
{
    (void)userdata;
    if (value == HANDOFF_REQUEST)
        handoff_requested = true;
}

static void enter_loader(void)
{
    REG_SOUNDCNT = 0;
    for (int i = 0; i < 16; i++)
        SCHANNEL_CR(i) = 0;

    fifoSendValue32(HANDOFF_FIFO, HANDOFF_READY);
    swiWaitForVBlank();
    swiWaitForVBlank();

    REG_IME = 0;
    for (int i = 0; i < 4; i++)
        DMA_CR(i) = 0;

    while ((REG_VRAMSTAT & 3) != HANDOFF_VRAM_CD_ON_ARM7)
        ;

    pload_header7_t *header = (pload_header7_t *)0x06000000;
    ((void (*)(void))header->entryPoint)();
}

int main(void)
{
    enableSound();
    readUserSettings();
    writePowerManagement(PM_CONTROL_REG, readPowerManagement(PM_CONTROL_REG) | PM_BACKLIGHT_BOTTOM | PM_BACKLIGHT_TOP);
    ledBlink(LED_ALWAYS_ON);
    touchInit();
    irqInit();
    fifoInit();
    installSoundFIFO();
    installSystemFIFO();
    initClockIRQTimer(LIBNDS_DEFAULT_TIMER_RTC);
    fifoSetValue32Handler(HANDOFF_FIFO, on_handoff, NULL);
    irqSet(IRQ_VBLANK, on_vblank);
    irqEnable(IRQ_VBLANK);

    while (true)
    {
        swiWaitForVBlank();
        if (handoff_requested)
            enter_loader();
    }
}
