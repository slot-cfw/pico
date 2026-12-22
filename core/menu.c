#include "menu.h"

#include <string.h>

#define WHITE COLOR(0xff, 0xff, 0xff)
#define FAINT COLOR(0x98, 0x94, 0x90)
#define OUTLINE COLOR(0x60, 0x58, 0x52)
#define SPACE 1
#define ROWS_STEP 24
#define ARROW_GAP 12
#define ARROW_H 9
#define CORNER_H 18
#define CORNER_W 60
#define GRID_TITLE_Y 5
#define GRID_X 11
#define GRID_Y 27
#define GRID_STEP_X 121
#define GRID_STEP_Y 68
#define CELL_W 113
#define CELL_H 54
#define CELL_BORDER 2
#define CELL_EDGE 3
#define NOTICE_Y 62
#define DETAIL_Y 114
#define PROBLEM_Y 38
#define REASON_Y 66
#define REASON_STEP 17
#define GO_ON_Y 140
#define LINE_ROOM 64

static const char row_names[][18] = {
    [MENU_RESUME] = "RESUME",
    [MENU_SAVE] = "SAVE STATE",
    [MENU_LOAD] = "LOAD STATE",
    [MENU_RESET] = "RESET GAME",
    [MENU_QUIT] = "EXIT GAME",
};

static const char questions[][28] = {
    [MENU_SAVE] = "CONFIRM TO OVERWRITE STATE",
    [MENU_RESET] = "CONFIRM TO RESET GAME",
};

static const char months[12][4] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };

void menu_open(menu_t *menu, bool states, bool leave)
{
    memset(menu, 0, sizeof(*menu));
    menu->states = states;
    menu->leave = leave;
    menu->status = (status_t){ -1, -1, -1, false };
}

int menu_rows(const menu_t *menu, menu_action_t *rows)
{
    int count = 0;
    rows[count++] = MENU_RESUME;
    if (menu->states)
    {
        rows[count++] = MENU_SAVE;
        rows[count++] = MENU_LOAD;
    }
    if (menu->leave)
    {
        rows[count++] = MENU_RESET;
        rows[count++] = MENU_QUIT;
    }
    return count;
}

const char *menu_name(menu_action_t row)
{
    return row_names[row];
}

const char *menu_question(menu_action_t asking)
{
    return questions[asking];
}

static char *put_two(char *at, unsigned value)
{
    *at++ = '0' + value / 10 % 10;
    *at++ = '0' + value % 10;
    return at;
}

void menu_when(const menu_slot_t *slot, char *text)
{
    text[0] = 0;
    if (!slot->used || !slot->dated || slot->month < 1 || slot->month > 12)
        return;
    memcpy(text, months[slot->month - 1], 3);
    text[3] = ' ';
    char *at = text + 4;
    if (slot->day >= 10)
        *at++ = '0' + slot->day / 10 % 10;
    *at++ = '0' + slot->day % 10;
    *at++ = ' ';
    at = put_two(at, slot->hour);
    *at++ = ':';
    *put_two(at, slot->minute) = 0;
}

static menu_action_t ask(menu_t *menu, menu_action_t action)
{
    menu->asking = action;
    menu->page = PAGE_ASK;
    return MENU_REDRAW;
}

static menu_action_t rows_keys(menu_t *menu, unsigned pressed)
{
    menu_action_t rows[MENU_MOST_ROWS];
    int count = menu_rows(menu, rows);
    if (pressed & MENU_KEY_B)
        return MENU_RESUME;
    if (pressed & MENU_KEY_A)
    {
        menu_action_t action = rows[menu->row];
        if (action == MENU_RESET)
            return ask(menu, action);
        if (action != MENU_SAVE && action != MENU_LOAD)
            return action;
        menu->page = action == MENU_SAVE ? PAGE_SAVE : PAGE_LOAD;
        return MENU_REDRAW;
    }
    int row = menu->row;
    if (pressed & MENU_KEY_UP)
        row = row > 0 ? row - 1 : count - 1;
    else if (pressed & MENU_KEY_DOWN)
        row = row < count - 1 ? row + 1 : 0;
    if (row == menu->row)
        return MENU_NOTHING;
    menu->row = row;
    return MENU_REDRAW;
}

static menu_action_t grid_keys(menu_t *menu, unsigned pressed)
{
    if (pressed & MENU_KEY_B)
    {
        menu->page = PAGE_ROWS;
        return MENU_REDRAW;
    }
    bool used = menu->slots[menu->slot].used;
    if (menu->page == PAGE_LOAD && pressed & MENU_KEY_X)
        return used ? MENU_LOAD : MENU_NOTHING;
    if (menu->page == PAGE_SAVE && pressed & MENU_KEY_A)
        return used ? ask(menu, MENU_SAVE) : MENU_SAVE;
    int slot = menu->slot;
    if (pressed & MENU_KEY_LEFT)
        slot &= ~1;
    else if (pressed & MENU_KEY_RIGHT)
        slot |= 1;
    else if (pressed & MENU_KEY_UP)
        slot &= ~2;
    else if (pressed & MENU_KEY_DOWN)
        slot |= 2;
    if (slot == menu->slot)
        return MENU_NOTHING;
    menu->slot = slot;
    return MENU_REDRAW;
}

static menu_action_t ask_keys(menu_t *menu, unsigned pressed)
{
    if (!(pressed & (MENU_KEY_A | MENU_KEY_B)))
        return MENU_NOTHING;
    menu->page = menu->asking == MENU_RESET ? PAGE_ROWS : PAGE_SAVE;
    return pressed & MENU_KEY_B ? MENU_REDRAW : menu->asking;
}

menu_action_t menu_keys(menu_t *menu, unsigned held, unsigned pressed)
{
    if (!menu->released)
    {
        menu->released = held == 0;
        return MENU_NOTHING;
    }
    if (menu->page == PAGE_ROWS)
        return rows_keys(menu, pressed);
    if (menu->page == PAGE_ASK)
        return ask_keys(menu, pressed);
    return grid_keys(menu, pressed);
}

static void draw_centered(canvas_t *canvas, const font_t *font, int y, const char *text, uint16_t color, int space)
{
    canvas_text_spaced(canvas, font, (SCREEN_W - spaced_width(font, text, space)) / 2, y, text, color, space);
}

static void draw_frame(canvas_t *canvas, int x, int y, int w, int h, int line, uint16_t color)
{
    canvas_rect(canvas, x, y, w, line, color);
    canvas_rect(canvas, x, y + h - line, w, line, color);
    canvas_rect(canvas, x, y, line, h, color);
    canvas_rect(canvas, x + w - line, y, line, h, color);
}

static void draw_strip_pixels(canvas_t *canvas, const menu_skin_t *skin)
{
    if (skin->strip)
        memcpy(canvas->pixels + BAND_Y * canvas->w, skin->strip, STRIP_SIZE);
}

static void draw_hints(canvas_t *canvas, const menu_skin_t *skin, const char *left, const char *right)
{
    draw_strip_pixels(canvas, skin);
    canvas_hints(canvas, skin->tiny, left, right);
}

static int rows_x(const menu_skin_t *skin, const menu_action_t *rows, int count)
{
    int widest = 0;
    for (int i = 0; i < count; i++)
    {
        int width = spaced_width(skin->small, row_names[rows[i]], SPACE);
        widest = width > widest ? width : widest;
    }
    return (SCREEN_W - widest) / 2;
}

static void draw_row(canvas_t *canvas, const menu_skin_t *skin, const menu_t *menu, int row)
{
    menu_action_t rows[MENU_MOST_ROWS];
    int count = menu_rows(menu, rows);
    int x = rows_x(skin, rows, count);
    int y = (BAND_Y - count * ROWS_STEP) / 2 + row * ROWS_STEP;
    bool chosen = row == menu->row;
    canvas_rect(canvas, 0, y, SCREEN_W, ROWS_STEP, OPAQUE);
    for (int i = 0; chosen && i < 5; i++)
        canvas_rect(canvas, x - ARROW_GAP + i, y + (ROWS_STEP - ARROW_H) / 2 + i, 1, ARROW_H - i * 2, WHITE);
    canvas_text_spaced(canvas, skin->small, x, y + (ROWS_STEP - font_height(skin->small)) / 2, row_names[rows[row]], chosen ? WHITE : FAINT, SPACE);
}

static void draw_info(canvas_t *canvas, const menu_skin_t *skin, const menu_slot_t *slot, int index, int x, int y, uint16_t color)
{
    char text[MENU_WHEN_SIZE] = { '1' + index };
    canvas_text(canvas, skin->small, x, y, text, color);
    y += 19;
    if (!slot->used)
    {
        canvas_text(canvas, skin->tiny, x, y, "EMPTY", color);
        return;
    }
    menu_when(slot, text);
    int length = strlen(text);
    if (length == 0)
        return;
    canvas_text(canvas, skin->tiny, x, y + font_height(skin->tiny) + 1, text + length - 5, color);
    text[length - 6] = 0;
    canvas_text(canvas, skin->tiny, x, y, text, color);
}

static void draw_cell(canvas_t *canvas, const menu_skin_t *skin, const menu_t *menu, int index)
{
    const menu_slot_t *slot = &menu->slots[index];
    bool chosen = index == menu->slot;
    int x = GRID_X + index % 2 * GRID_STEP_X;
    int y = GRID_Y + index / 2 * GRID_STEP_Y;
    canvas_rect(canvas, x, y, CELL_W, CELL_H, OPAQUE);
    if (chosen)
        draw_frame(canvas, x, y, CELL_W, CELL_H, CELL_BORDER, WHITE);
    x += CELL_EDGE;
    y += CELL_EDGE;
    if (slot->used && slot->picture)
        for (int row = 0; row < MENU_PICTURE_H; row++)
            for (int at = 0; at < MENU_PICTURE_W; at++)
                canvas->pixels[(y + row) * canvas->w + x + at] = OPAQUE | slot->picture[row * MENU_PICTURE_W + at];
    else
        draw_frame(canvas, x, y, MENU_PICTURE_W, MENU_PICTURE_H, 1, OUTLINE);
    draw_info(canvas, skin, slot, index, x + MENU_PICTURE_W + 5, y, chosen ? WHITE : FAINT);
}

static void draw_question(canvas_t *canvas, const menu_skin_t *skin, menu_action_t asking)
{
    const char *go = asking == MENU_SAVE ? "A SAVE" : "A RESET";
    draw_centered(canvas, skin->small, (BAND_Y - font_height(skin->small)) / 2, questions[asking], WHITE, SPACE);
    draw_hints(canvas, skin, "B CANCEL", go);
}

static void draw_corners(canvas_t *canvas, const menu_skin_t *skin, const status_t *status)
{
    canvas_rect(canvas, 0, 0, CORNER_W, CORNER_H, OPAQUE);
    canvas_rect(canvas, SCREEN_W - CORNER_W, 0, CORNER_W, CORNER_H, OPAQUE);
    draw_status(canvas, skin->tiny, status, CORNER_H / 2 + 1);
}

void draw_menu(canvas_t *canvas, const menu_skin_t *skin, const menu_t *menu, const menu_t *before)
{
    bool all = !before || before->page != menu->page;
    if (all)
        canvas_rect(canvas, 0, 0, SCREEN_W, BAND_Y, OPAQUE);
    if (all || !same_status(&menu->status, &before->status))
        draw_corners(canvas, skin, &menu->status);
    if (menu->page == PAGE_ASK)
    {
        if (all)
            draw_question(canvas, skin, menu->asking);
        return;
    }
    if (menu->page == PAGE_ROWS)
    {
        menu_action_t rows[MENU_MOST_ROWS];
        int count = menu_rows(menu, rows);
        for (int row = 0; row < count; row++)
            if (all || row == menu->row || row == before->row)
                draw_row(canvas, skin, menu, row);
        if (all)
            draw_hints(canvas, skin, "B RESUME", "A SELECT");
        return;
    }
    for (int i = 0; i < MENU_SLOTS; i++)
        if (all || i == menu->slot || i == before->slot)
            draw_cell(canvas, skin, menu, i);
    if (all)
    {
        bool saving = menu->page == PAGE_SAVE;
        draw_centered(canvas, skin->small, GRID_TITLE_Y, row_names[saving ? MENU_SAVE : MENU_LOAD], WHITE, SPACE);
        draw_hints(canvas, skin, "B BACK", saving ? "A SAVE" : "X LOAD");
    }
}

void draw_notice(canvas_t *canvas, const menu_skin_t *skin, const char *title, const char *detail)
{
    canvas_rect(canvas, 0, 0, SCREEN_W, SCREEN_H, OPAQUE);
    draw_strip_pixels(canvas, skin);
    draw_centered(canvas, skin->small, NOTICE_Y, title, WHITE, SPACE);
    draw_centered(canvas, skin->tiny, DETAIL_Y, detail, FAINT, 0);
}

void draw_problem(canvas_t *canvas, const menu_skin_t *skin, const font_t *body, const char *title, const char *detail, bool can_go_on)
{
    canvas_rect(canvas, 0, 0, SCREEN_W, SCREEN_H, OPAQUE);
    draw_strip_pixels(canvas, skin);
    draw_centered(canvas, skin->small, PROBLEM_Y, title, WHITE, SPACE);
    for (int y = REASON_Y; *detail; y += REASON_STEP)
    {
        char line[LINE_ROOM];
        int length = 0;
        while (detail[length] && detail[length] != '\n' && length < LINE_ROOM - 1)
        {
            line[length] = detail[length];
            length++;
        }
        line[length] = 0;
        draw_centered(canvas, body, y, line, FAINT, 0);
        detail += length + (detail[length] == '\n');
    }
    if (can_go_on)
        draw_centered(canvas, skin->tiny, GO_ON_Y, "PRESS ANY BUTTON", WHITE, SPACE);
}

void draw_progress(canvas_t *canvas, const menu_skin_t *skin, const char *title, int percent)
{
    percent = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    draw_notice(canvas, skin, title, "Do not turn the console off");
    draw_frame(canvas, MENU_BAR_X - 2, MENU_BAR_Y - 2, MENU_BAR_W + 4, MENU_BAR_H + 4, 1, FAINT);
    canvas_rect(canvas, MENU_BAR_X, MENU_BAR_Y, MENU_BAR_W * percent / 100, MENU_BAR_H, WHITE);
}
