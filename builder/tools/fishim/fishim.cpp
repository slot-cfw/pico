#include <cldib.h>
#include <FreeImage.h>
#include <png.h>
#include <stdlib.h>
#include <string.h>
void FreeImage_Initialise(int) {}
void FreeImage_DeInitialise() {}
FREE_IMAGE_FORMAT FreeImage_GetFIFFromFilename(const char *f) { const char *e = strrchr(f, '.'); return e && !strcmp(e, ".png") ? FIF_PNG : FIF_UNKNOWN; }
int FreeImage_FIFSupportsReading(FREE_IMAGE_FORMAT f) { return f == FIF_PNG; }
int FreeImage_FIFSupportsWriting(FREE_IMAGE_FORMAT) { return 0; }
int FreeImage_FIFSupportsExportBPP(FREE_IMAGE_FORMAT, int) { return 0; }
int FreeImage_IsPluginEnabled(FREE_IMAGE_FORMAT f) { return f == FIF_PNG; }
int FreeImage_GetFIFCount() { return 1; }
const char *FreeImage_GetFIFExtensionList(FREE_IMAGE_FORMAT) { return "png"; }
const char *FreeImage_GetFIFDescription(FREE_IMAGE_FORMAT) { return "PNG"; }
FIBITMAP *FreeImage_Allocate(int w, int h, int bpp, unsigned, unsigned, unsigned)
{
    FIBITMAP *b = (FIBITMAP *)calloc(1, sizeof(FIBITMAP));
    b->w = w; b->h = h; b->bpp = bpp; b->pitch = (w * bpp + 31) / 32 * 4;
    b->bits = (uint8_t *)calloc(b->pitch, h);
    return b;
}
FIBITMAP *FreeImage_Load(FREE_IMAGE_FORMAT, const char *path, int)
{
    FILE *f = fopen(path, "rb");
    if (!f) return nullptr;
    png_structp p = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop i = png_create_info_struct(p);
    png_init_io(p, f);
    png_read_info(p, i);
    int bpp = png_get_bit_depth(p, i) * png_get_channels(p, i);
    if (png_get_color_type(p, i) != PNG_COLOR_TYPE_PALETTE || bpp == 2) { fclose(f); return nullptr; }
    FIBITMAP *b = FreeImage_Allocate(png_get_image_width(p, i), png_get_image_height(p, i), bpp);
    png_colorp c; int n = 0;
    png_get_PLTE(p, i, &c, &n);
    for (int k = 0; k < n; k++) { b->pal[k * 4] = c[k].blue; b->pal[k * 4 + 1] = c[k].green; b->pal[k * 4 + 2] = c[k].red; }
    for (int y = 0; y < b->h; y++) png_read_row(p, b->bits + (b->h - 1 - y) * b->pitch, nullptr);
    fclose(f);
    return b;
}
int FreeImage_Save(FREE_IMAGE_FORMAT, FIBITMAP *, const char *, int) { return 0; }
int FreeImage_GetWidth(FIBITMAP *b) { return b->w; }
int FreeImage_GetHeight(FIBITMAP *b) { return b->h; }
int FreeImage_GetBPP(FIBITMAP *b) { return b->bpp; }
int FreeImage_GetColorsUsed(FIBITMAP *b) { return b->bpp <= 8 ? 1 << b->bpp : 0; }
uint8_t *FreeImage_GetBits(FIBITMAP *b) { return b->bits; }
RGBQUAD *FreeImage_GetPalette(FIBITMAP *b) { return (RGBQUAD *)b->pal; }
void FreeImage_Unload(FIBITMAP *b) { if (b) { free(b->bits); free(b); } }
int FreeImage_FlipVertical(FIBITMAP *) { return 1; }
