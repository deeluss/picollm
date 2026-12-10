/* picoLLM's own 8-bit drawing routines: the part of the graphx API the app uses.
 *
 * graphx is a LibLoad library, and LibLoad copies every library a program uses
 * into RAM next to it (about 11 KB for graphx).  Drawing ourselves keeps picoLLM
 * small enough to run.  The behaviour follows graphx: 8 bpp palette mode, 320x240
 * at 0xD40000, monospace 8x8 text, text pixels in the transparent color skipped.
 * On the PC (PICO_HOST) the same code draws into a buffer for the simulator. */
#ifndef PICO_GFX_H
#define PICO_GFX_H

#include <stdint.h>

/* our own names, so they never clash with the graphx stubs CEdev links in */
#define gfx_Begin pg_Begin
#define gfx_End pg_End
#define gfx_SetColor pg_SetColor
#define gfx_SetTextFGColor pg_SetTextFGColor
#define gfx_SetTextBGColor pg_SetTextBGColor
#define gfx_SetTextTransparentColor pg_SetTextTransparentColor
#define gfx_SetTextScale pg_SetTextScale
#define gfx_SetTextXY pg_SetTextXY
#define gfx_SetFontData pg_SetFontData
#define gfx_PrintChar pg_PrintChar
#define gfx_PrintStringXY pg_PrintStringXY
#define gfx_FillScreen pg_FillScreen
#define gfx_FillRectangle_NoClip pg_FillRectangle_NoClip
#define gfx_Rectangle_NoClip pg_Rectangle_NoClip
#define gfx_HorizLine_NoClip pg_HorizLine_NoClip
#define gfx_VertLine_NoClip pg_VertLine_NoClip
#define gfx_SetPixel pg_SetPixel
#define gfx_Line pg_Line
#define gfx_FillTriangle pg_FillTriangle
#define gfx_Circle_NoClip pg_Circle_NoClip
#define gfx_FillCircle_NoClip pg_FillCircle_NoClip
#define gfx_SetClipRegion pg_SetClipRegion
#define gfx_ShiftUp pg_ShiftUp
#define gfx_ascii_font pg_ascii_font
#define gfx_SetDraw pg_SetDraw
#define gfx_Flip pg_Flip
#define gfx_SyncHidden pg_SyncHidden

#ifdef PICO_HOST
extern uint16_t gfx_palette[256];
extern uint8_t *gfx_vram;
#else
#define gfx_palette ((uint16_t *)0xE30200)
#define gfx_vram ((uint8_t *)0xD40000)
#endif

/* same encoding as graphx */
#define gfx_RGBTo1555(r, g, b) \
    ((uint16_t)(((((r) & 255) >> 3) << 10) | ((((g) & 255) >> 3) << 5) | (((b) & 255) >> 3)))

extern const uint8_t gfx_ascii_font[96 * 8];   /* glyphs for 0x20..0x7F */

void gfx_Begin(void);   /* also selects drawing to the hidden screen */

/* Double buffering: the second half of VRAM is a hidden screen (it also holds the
 * model's attention cache while it generates, so only draw hidden when idle). */
void gfx_SetDraw(int hidden);   /* 1: draw to the hidden screen, 0: straight to the display */
void gfx_Flip(void);            /* show the hidden screen (if it changed) */
void gfx_SyncHidden(void);      /* copy the display into the hidden screen */
void gfx_End(void);
void gfx_SetColor(uint8_t c);
void gfx_SetTextFGColor(uint8_t c);
void gfx_SetTextBGColor(uint8_t c);
void gfx_SetTextTransparentColor(uint8_t c);
void gfx_SetTextScale(uint8_t w, uint8_t h);
void gfx_SetTextXY(int x, int y);
void gfx_SetFontData(const uint8_t *data);   /* 256 glyphs, 8 bytes each */
void gfx_PrintChar(char c);
void gfx_PrintStringXY(const char *s, int x, int y);
void gfx_FillScreen(uint8_t c);
void gfx_FillRectangle_NoClip(int x, int y, int w, int h);
void gfx_Rectangle_NoClip(int x, int y, int w, int h);
void gfx_HorizLine_NoClip(int x, int y, int len);
void gfx_VertLine_NoClip(int x, int y, int len);
void gfx_SetPixel(int x, int y);
void gfx_Line(int x0, int y0, int x1, int y1);           /* clipped to the clip region */
void gfx_FillTriangle(int x0, int y0, int x1, int y1, int x2, int y2);   /* clipped */
void gfx_Circle_NoClip(int x, int y, int r);
void gfx_FillCircle_NoClip(int x, int y, int r);
void gfx_SetClipRegion(int xmin, int ymin, int xmax, int ymax);
void gfx_ShiftUp(int n);                                 /* the clip region, n pixels up */

#endif
