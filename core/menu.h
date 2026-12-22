#pragma once

#include "canvas.h"
#include "status.h"

#define MENU_SLOTS 4
#define MENU_MOST_ROWS 5
#define MENU_WHEN_SIZE 13
#define MENU_PICTURE_W 64
#define MENU_PICTURE_H 48
#define MENU_WOOD_H 64
#define MENU_WOOD_COLORS 16
#define MENU_WOOD_SIZE (MENU_WOOD_COLORS * 2 + SCREEN_W * MENU_WOOD_H / 2)
#define MENU_BAR_X 70
#define MENU_BAR_Y 100
#define MENU_BAR_W 116
#define MENU_BAR_H 2

enum
{
    MENU_KEY_A = 1,
    MENU_KEY_B = 2,
    MENU_KEY_UP = 4,
    MENU_KEY_DOWN = 8,
    MENU_KEY_LEFT = 16,
    MENU_KEY_RIGHT = 32,
    MENU_KEY_X = 64,
    MENU_KEY_OTHER = 128,
};

typedef enum
{
    MENU_NOTHING,
    MENU_REDRAW,
    MENU_RESUME,
    MENU_SAVE,
    MENU_LOAD,
    MENU_RESET,
    MENU_QUIT,
} menu_action_t;

typedef enum
{
    PAGE_ROWS,
    PAGE_SAVE,
    PAGE_LOAD,
    PAGE_ASK,
} menu_page_t;

typedef struct
{
    bool used, dated;
    uint8_t year, month, day, hour, minute;
    const uint16_t *picture;
} menu_slot_t;

typedef struct
{
    bool states, leave;
    status_t status;
    menu_slot_t slots[MENU_SLOTS];
    menu_page_t page;
    int row, slot;
    menu_action_t asking;
    bool released;
} menu_t;

typedef struct
{
    const font_t *tiny, *small;
    const uint8_t *wood;
    const uint16_t *strip;
} menu_skin_t;

void menu_open(menu_t *menu, bool states, bool leave);
int menu_rows(const menu_t *menu, menu_action_t *rows);
const char *menu_name(menu_action_t row);
const char *menu_question(menu_action_t asking);
void menu_when(const menu_slot_t *slot, char *text);
menu_action_t menu_keys(menu_t *menu, unsigned held, unsigned pressed);
void draw_menu(canvas_t *canvas, const menu_skin_t *skin, const menu_t *menu, const menu_t *before);
void draw_notice(canvas_t *canvas, const menu_skin_t *skin, const char *title, const char *detail);
void draw_progress(canvas_t *canvas, const menu_skin_t *skin, const char *title, int percent);
