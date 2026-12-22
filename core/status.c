#include "status.h"

#define WHITE COLOR(0xff, 0xff, 0xff)
#define LOW COLOR(0xe8, 0x48, 0x40)
#define CHARGED COLOR(0x70, 0xd0, 0x78)
#define SPACE 1

bool same_status(const status_t *a, const status_t *b)
{
    return a->hour == b->hour && a->minute == b->minute && a->battery == b->battery && a->charging == b->charging;
}

static void draw_battery(canvas_t *canvas, int x, int y, const status_t *status)
{
    int fill = status->battery >= 11 ? 7 : status->battery >= 6 ? 4 : 2;
    uint16_t color = status->charging ? CHARGED : fill == 2 ? LOW : WHITE;
    canvas_rect(canvas, x, y, 11, 1, WHITE);
    canvas_rect(canvas, x, y + 5, 11, 1, WHITE);
    canvas_rect(canvas, x, y, 1, 6, WHITE);
    canvas_rect(canvas, x + 10, y, 1, 6, WHITE);
    canvas_rect(canvas, x + 11, y + 2, 1, 2, WHITE);
    canvas_rect(canvas, x + 2, y + 2, fill, 2, color);
}

static void draw_clock(canvas_t *canvas, const font_t *font, int y, const status_t *status)
{
    char time[6];
    char *at = time;
    if (status->hour >= 10)
        *at++ = '0' + status->hour / 10 % 10;
    *at++ = '0' + status->hour % 10;
    *at++ = ':';
    *at++ = '0' + status->minute / 10 % 10;
    *at++ = '0' + status->minute % 10;
    *at = 0;
    canvas_text_spaced(canvas, font, SCREEN_W - BAND_EDGE - spaced_width(font, time, SPACE), y, time, WHITE, SPACE);
}

void draw_status(canvas_t *canvas, const font_t *font, const status_t *status, int middle)
{
    if (status->battery >= 0)
        draw_battery(canvas, BAND_EDGE, middle - 3, status);
    if (status->hour >= 0 && status->minute >= 0)
        draw_clock(canvas, font, middle - font_height(font) / 2, status);
}
