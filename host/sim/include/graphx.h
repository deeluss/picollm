/* PC stand-in for the CE graphx library (just what picoLLM uses). */
#ifndef SIM_GRAPHX_H
#define SIM_GRAPHX_H
#include <stdint.h>
extern uint16_t gfx_palette[256];
extern uint8_t *gfx_vram;
#define gfx_RGBTo1555(r, g, b) ((uint16_t)((((r) >> 3) << 10) | (((g) >> 3) << 5) | ((b) >> 3)))
void gfx_Begin(void);
void gfx_End(void);
void gfx_SetColor(uint8_t c);
void gfx_SetTextFGColor(uint8_t c);
void gfx_SetTextBGColor(uint8_t c);
void gfx_SetTextTransparentColor(uint8_t c);
void gfx_SetTransparentColor(uint8_t c);
void gfx_SetTextScale(uint8_t w, uint8_t h);
void gfx_SetTextXY(int x, int y);
void gfx_SetMonospaceFont(uint8_t w);
uint8_t *gfx_SetFontData(const uint8_t *data);
void gfx_PrintChar(char c);
void gfx_PrintString(const char *s);
void gfx_PrintStringXY(const char *s, int x, int y);
void gfx_FillScreen(uint8_t c);
void gfx_FillRectangle_NoClip(int x, int y, int w, int h);
void gfx_FillRectangle(int x, int y, int w, int h);
void gfx_Rectangle_NoClip(int x, int y, int w, int h);
void gfx_Rectangle(int x, int y, int w, int h);
void gfx_HorizLine_NoClip(int x, int y, int len);
void gfx_VertLine_NoClip(int x, int y, int len);
void gfx_HorizLine(int x, int y, int len);
void gfx_VertLine(int x, int y, int len);
void gfx_SetPixel(int x, int y);
void gfx_Line(int x0, int y0, int x1, int y1);
void gfx_FillTriangle(int x0, int y0, int x1, int y1, int x2, int y2);
void gfx_Circle_NoClip(int x, int y, int r);
void gfx_FillCircle_NoClip(int x, int y, int r);
void gfx_FillCircle(int x, int y, int r);
void gfx_SetClipRegion(int xmin, int ymin, int xmax, int ymax);
void gfx_ShiftUp(int n);
uint8_t os_GetCSC(void);
#endif
