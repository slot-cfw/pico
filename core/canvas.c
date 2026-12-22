#include "canvas.h"

#include <string.h>

#define FONT_HEADER 12
#define GLYPH_SIZE 12
#define STAND_IN 0x25a1
#define ELLIPSIS 0x2026

typedef struct
{
    int w, h, left, top, advance;
    const uint8_t *coverage;
} glyph_t;

typedef struct
{
    canvas_t *canvas;
    const font_t *font;
    int x, y;
    uint16_t color;
    int space;
} pen_t;

static const struct
{
    uint16_t mark;
    char letters[13];
    uint16_t made[12];
} accents[] = {
    { 0x300, "AEIOUaeiou", { 0xc0, 0xc8, 0xcc, 0xd2, 0xd9, 0xe0, 0xe8, 0xec, 0xf2, 0xf9 } },
    { 0x301, "AEIOUYaeiouy", { 0xc1, 0xc9, 0xcd, 0xd3, 0xda, 0xdd, 0xe1, 0xe9, 0xed, 0xf3, 0xfa, 0xfd } },
    { 0x302, "AEIOUaeiou", { 0xc2, 0xca, 0xce, 0xd4, 0xdb, 0xe2, 0xea, 0xee, 0xf4, 0xfb } },
    { 0x303, "ANOano", { 0xc3, 0xd1, 0xd5, 0xe3, 0xf1, 0xf5 } },
    { 0x308, "AEIOUaeiouy", { 0xc4, 0xcb, 0xcf, 0xd6, 0xdc, 0xe4, 0xeb, 0xef, 0xf6, 0xfc, 0xff } },
    { 0x30a, "Aa", { 0xc5, 0xe5 } },
    { 0x327, "Cc", { 0xc7, 0xe7 } },
};

void canvas_clear(canvas_t *canvas, uint16_t color)
{
    canvas_rect(canvas, 0, 0, canvas->w, canvas->h, color);
}

void canvas_rect(canvas_t *canvas, int x, int y, int w, int h, uint16_t color)
{
    int right = x + w > canvas->w ? canvas->w : x + w;
    int bottom = y + h > canvas->h ? canvas->h : y + h;
    x = x < 0 ? 0 : x;
    for (y = y < 0 ? 0 : y; y < bottom; y++)
        for (int at = x; at < right; at++)
            canvas->pixels[y * canvas->w + at] = color;
}

void canvas_image(canvas_t *canvas, const image_t *image, int x, int y)
{
    int left = x < 0 ? -x : 0;
    int top = y < 0 ? -y : 0;
    int right = x + image->w > canvas->w ? canvas->w - x : image->w;
    int bottom = y + image->h > canvas->h ? canvas->h - y : image->h;
    for (int row = top; row < bottom; row++)
    {
        const uint16_t *from = image->pixels + row * image->w;
        uint16_t *to = canvas->pixels + (y + row) * canvas->w + x;
        for (int at = left; at < right; at++)
            if (from[at] & OPAQUE)
                to[at] = from[at];
    }
}

static uint16_t faded(uint16_t under, uint16_t over, int level)
{
    uint32_t low = (under & 0x7c1f) * (LEVEL_FULL - level) + (over & 0x7c1f) * level;
    uint32_t high = (under & 0x3e0) * (LEVEL_FULL - level) + (over & 0x3e0) * level;
    return OPAQUE | (low >> 4 & 0x7c1f) | (high >> 4 & 0x3e0);
}

void canvas_image_scaled(canvas_t *canvas, const image_t *image, int x, int y, int w, int h, int level)
{
    if (w <= 0 || h <= 0 || level <= 0)
        return;
    if (w == image->w && h == image->h && level == LEVEL_FULL)
    {
        canvas_image(canvas, image, x, y);
        return;
    }
    uint32_t across = ((uint32_t)image->w << 16) / w;
    uint32_t down = ((uint32_t)image->h << 16) / h;
    int left = x < 0 ? -x : 0;
    int right = x + w > canvas->w ? canvas->w - x : w;
    int bottom = y + h > canvas->h ? canvas->h - y : h;
    for (int row = y < 0 ? -y : 0; row < bottom; row++)
    {
        const uint16_t *from = image->pixels + ((row * down + down / 2) >> 16) * image->w;
        uint16_t *to = canvas->pixels + (y + row) * canvas->w + x;
        uint32_t source = left * across + across / 2;
        for (int at = left; at < right; at++, source += across)
        {
            uint16_t pixel = from[source >> 16];
            if (pixel & OPAQUE)
                to[at] = level == LEVEL_FULL ? pixel : faded(to[at], pixel, level);
        }
    }
}

void canvas_shade(canvas_t *canvas)
{
    for (int i = 0; i < canvas->w * canvas->h; i++)
    {
        uint32_t pixel = canvas->pixels[i];
        uint32_t low = (pixel & 0x7c1f) * 9 >> 5 & 0x7c1f;
        uint32_t high = (pixel & 0x3e0) * 9 >> 5 & 0x3e0;
        canvas->pixels[i] = OPAQUE | low | high;
    }
}

static uint32_t number(const uint8_t *data, int bytes)
{
    uint32_t value = 0;
    for (int i = bytes - 1; i >= 0; i--)
        value = value << 8 | data[i];
    return value;
}

static int glyph_count(const font_t *font)
{
    return number(font->data + 8, 2);
}

static void read_glyph(const font_t *font, int index, glyph_t *glyph)
{
    const uint8_t *record = font->data + FONT_HEADER + index * GLYPH_SIZE;
    glyph->w = record[2];
    glyph->h = record[3];
    glyph->left = (int8_t)record[4];
    glyph->top = (int8_t)record[5];
    glyph->advance = record[6];
    glyph->coverage = font->data + FONT_HEADER + glyph_count(font) * GLYPH_SIZE + number(record + 8, 4);
}

bool font_open(font_t *font, const void *data, size_t size)
{
    font->data = data;
    font->size = size;
    if (size < FONT_HEADER || memcmp(data, "SLT1", 4) != 0)
        return false;
    int count = glyph_count(font);
    size_t start = FONT_HEADER + count * GLYPH_SIZE;
    if (count == 0 || size < start)
        return false;
    for (int i = 0; i < count; i++)
    {
        const uint8_t *record = font->data + FONT_HEADER + i * GLYPH_SIZE;
        uint32_t offset = number(record + 8, 4);
        if (offset > size - start || (size_t)(record[2] * record[3] + 1) / 2 > size - start - offset)
            return false;
    }
    return true;
}

int font_height(const font_t *font)
{
    return number(font->data + 4, 2);
}

static bool find_glyph(const font_t *font, uint32_t code, glyph_t *glyph)
{
    int low = 0;
    int high = glyph_count(font);
    while (low < high)
    {
        int middle = (low + high) / 2;
        uint32_t found = number(font->data + FONT_HEADER + middle * GLYPH_SIZE, 2);
        if (found == code)
        {
            read_glyph(font, middle, glyph);
            return true;
        }
        if (found < code)
            low = middle + 1;
        else
            high = middle;
    }
    return false;
}

static uint32_t next_code(const char **text)
{
    const uint8_t *at = (const uint8_t *)*text;
    int extra = at[0] < 0x80 ? 0 : at[0] >= 0xf0 && at[0] < 0xf5 ? 3 : at[0] >= 0xe0 && at[0] < 0xf0 ? 2 : at[0] >= 0xc2 && at[0] < 0xe0 ? 1 : -1;
    *text += 1;
    if (extra <= 0)
        return extra == 0 ? at[0] : STAND_IN;
    uint32_t code = at[0] & (0x3f >> extra);
    for (int i = 1; i <= extra; i++)
    {
        if ((at[i] & 0xc0) != 0x80)
        {
            *text += i - 1;
            return STAND_IN;
        }
        code = code << 6 | (at[i] & 0x3f);
    }
    *text += extra;
    return code;
}

static uint32_t with_mark(uint32_t code, uint32_t mark)
{
    for (size_t i = 0; i < sizeof(accents) / sizeof(accents[0]); i++)
    {
        const char *letter = accents[i].mark == mark && code > 0 && code < 0x80 ? strchr(accents[i].letters, code) : NULL;
        if (letter)
            return accents[i].made[letter - accents[i].letters];
    }
    return code;
}

static uint32_t next_letter(const char **text, const char *end)
{
    uint32_t code = next_code(text);
    while (*text < end)
    {
        const char *after = *text;
        uint32_t mark = next_code(&after);
        if (mark < 0x300 || mark > 0x36f)
            break;
        code = with_mark(code, mark);
        *text = after;
    }
    return code;
}

static void letter_glyph(const font_t *font, uint32_t code, glyph_t *glyph)
{
    if (!find_glyph(font, code, glyph) && !find_glyph(font, STAND_IN, glyph))
        memset(glyph, 0, sizeof(*glyph));
}

static int span_width(const font_t *font, const char *text, const char *end)
{
    int width = 0;
    while (text < end)
    {
        glyph_t glyph;
        letter_glyph(font, next_letter(&text, end), &glyph);
        width += glyph.advance;
    }
    return width;
}

int text_width(const font_t *font, const char *text)
{
    return span_width(font, text, text + strlen(text));
}

static uint16_t blend(uint16_t under, uint16_t over, int level)
{
    uint16_t out = OPAQUE;
    for (int shift = 0; shift < 15; shift += 5)
    {
        int from = under >> shift & 31;
        int to = over >> shift & 31;
        out |= (from + ((to - from) * level + (to > from ? 7 : -7)) / 15) << shift;
    }
    return out;
}

static void draw_letter(pen_t *pen, uint32_t code)
{
    glyph_t glyph;
    letter_glyph(pen->font, code, &glyph);
    for (int row = 0; row < glyph.h; row++)
    {
        int y = pen->y + glyph.top + row;
        if (y < 0 || y >= pen->canvas->h)
            continue;
        for (int column = 0; column < glyph.w; column++)
        {
            int x = pen->x + glyph.left + column;
            int at = row * glyph.w + column;
            int level = glyph.coverage[at / 2] >> (at % 2 * 4) & 15;
            if (level == 0 || x < 0 || x >= pen->canvas->w)
                continue;
            uint16_t *pixel = &pen->canvas->pixels[y * pen->canvas->w + x];
            *pixel = blend(*pixel, pen->color, level);
        }
    }
    pen->x += glyph.advance + pen->space;
}

static void draw_span(pen_t *pen, const char *text, const char *end)
{
    while (text < end)
        draw_letter(pen, next_letter(&text, end));
}

void canvas_text(canvas_t *canvas, const font_t *font, int x, int y, const char *text, uint16_t color)
{
    pen_t pen = { canvas, font, x, y, color, 0 };
    draw_span(&pen, text, text + strlen(text));
}

int spaced_width(const font_t *font, const char *text, int space)
{
    const char *end = text + strlen(text);
    int width = text < end ? -space : 0;
    while (text < end)
    {
        glyph_t glyph;
        letter_glyph(font, next_letter(&text, end), &glyph);
        width += glyph.advance + space;
    }
    return width;
}

void canvas_text_spaced(canvas_t *canvas, const font_t *font, int x, int y, const char *text, uint16_t color, int space)
{
    pen_t pen = { canvas, font, x, y, color, space };
    draw_span(&pen, text, text + strlen(text));
}

static const char *fit_letters(const font_t *font, const char *text, const char *end, int w)
{
    int width = 0;
    while (text < end)
    {
        const char *after = text;
        glyph_t glyph;
        letter_glyph(font, next_letter(&after, end), &glyph);
        width += glyph.advance;
        if (width > w)
            break;
        text = after;
    }
    return text;
}

static const char *line_end(const font_t *font, const char *text, const char *end, int w)
{
    const char *newline = memchr(text, '\n', end - text);
    if (newline)
        end = newline;
    const char *stop = fit_letters(font, text, end, w);
    if (stop == end)
        return stop;
    for (const char *space = stop; space > text; space--)
        if (*space == ' ')
            return space;
    if (stop == text)
        next_letter(&stop, end);
    return stop;
}

static int draw_lines(canvas_t *canvas, const font_t *font, int x, int y, int w, int max_lines, const char *text, uint16_t color, bool centered)
{
    const char *end = text + strlen(text);
    int lines = 0;
    while (text < end && lines < max_lines)
    {
        const char *stop = line_end(font, text, end, w);
        glyph_t dots;
        letter_glyph(font, ELLIPSIS, &dots);
        bool cut = lines == max_lines - 1 && stop < end;
        if (cut)
        {
            const char *newline = memchr(text, '\n', end - text);
            stop = fit_letters(font, text, newline ? newline : end, w - dots.advance);
        }
        int width = span_width(font, text, stop) + (cut ? dots.advance : 0);
        pen_t pen = { canvas, font, x + (centered ? (w - width) / 2 : 0), y + lines * font_height(font), color, 0 };
        draw_span(&pen, text, stop);
        if (cut)
            draw_letter(&pen, ELLIPSIS);
        lines++;
        text = stop;
        if (text < end && (*text == ' ' || *text == '\n'))
            text++;
    }
    return lines;
}

int canvas_text_box(canvas_t *canvas, const font_t *font, int x, int y, int w, int max_lines, const char *text, uint16_t color)
{
    return draw_lines(canvas, font, x, y, w, max_lines, text, color, true);
}

int canvas_text_lines(canvas_t *canvas, const font_t *font, int x, int y, int w, int max_lines, const char *text, uint16_t color)
{
    return draw_lines(canvas, font, x, y, w, max_lines, text, color, false);
}

#define CHIP_WHITE COLOR(0xff, 0xff, 0xff)
#define CHIP_INK COLOR(0x18, 0x10, 0x08)
#define CHIP_SPACE 1

static const char *chip_name(const char *hint)
{
    while (*hint && *hint != ' ')
        hint++;
    return hint;
}

int chip_width(const font_t *font, const char *hint)
{
    const char *name = chip_name(hint);
    return span_width(font, hint, name) + 7 + (*name ? spaced_width(font, name + 1, CHIP_SPACE) : 0);
}

int canvas_chip(canvas_t *canvas, const font_t *font, int x, int y, const char *hint)
{
    const char *name = chip_name(hint);
    int w = span_width(font, hint, name) + 4;
    canvas_rect(canvas, x, y + 1, w, font_height(font) - 2, CHIP_WHITE);
    pen_t pen = { canvas, font, x + 2, y, CHIP_INK, 0 };
    draw_span(&pen, hint, name);
    if (*name)
        canvas_text_spaced(canvas, font, x + w + 3, y, name + 1, CHIP_WHITE, CHIP_SPACE);
    return x + chip_width(font, hint);
}
