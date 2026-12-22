#pragma once
#include <stdint.h>
#include <windows_types_shim.h>
#define FI_ENUM(x) enum x
typedef int FREE_IMAGE_FORMAT;
#define FIF_UNKNOWN (-1)
#define FIF_PNG 13
struct FIBITMAP { int w, h, bpp, pitch; uint8_t *bits; uint8_t pal[1024]; };
void FreeImage_Initialise(int = 0);
void FreeImage_DeInitialise();
FREE_IMAGE_FORMAT FreeImage_GetFIFFromFilename(const char *);
int FreeImage_FIFSupportsReading(FREE_IMAGE_FORMAT);
int FreeImage_FIFSupportsWriting(FREE_IMAGE_FORMAT);
int FreeImage_FIFSupportsExportBPP(FREE_IMAGE_FORMAT, int);
int FreeImage_IsPluginEnabled(FREE_IMAGE_FORMAT);
int FreeImage_GetFIFCount();
const char *FreeImage_GetFIFExtensionList(FREE_IMAGE_FORMAT);
const char *FreeImage_GetFIFDescription(FREE_IMAGE_FORMAT);
FIBITMAP *FreeImage_Load(FREE_IMAGE_FORMAT, const char *, int);
int FreeImage_Save(FREE_IMAGE_FORMAT, FIBITMAP *, const char *, int);
FIBITMAP *FreeImage_Allocate(int, int, int, unsigned = 0, unsigned = 0, unsigned = 0);
int FreeImage_GetWidth(FIBITMAP *);
int FreeImage_GetHeight(FIBITMAP *);
int FreeImage_GetBPP(FIBITMAP *);
int FreeImage_GetColorsUsed(FIBITMAP *);
uint8_t *FreeImage_GetBits(FIBITMAP *);
RGBQUAD *FreeImage_GetPalette(FIBITMAP *);
void FreeImage_Unload(FIBITMAP *);
int FreeImage_FlipVertical(FIBITMAP *);
