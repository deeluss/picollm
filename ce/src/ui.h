/* picoLLM look & feel: palette, font, title bar, button row (soft keys). */
#ifndef PICO_UI_H
#define PICO_UI_H

#include <stdint.h>

enum { C_LCD = 1, C_INK, C_DIM, C_ACCENT, C_FAINT, C_ERR, C_PANEL, C_OK, C_WHITE, C_DEEP };

#define BAR_H 22
#define KEY_Y 211

#define UI_NONE  -1   /* key is not for the button row */
#define UI_EAT   -2   /* handled (focus moved) */
#define UI_LEAVE -3   /* up arrow out of the row */

/* UI-only glyphs (the model never writes these bytes) */
#define G_UP     "\x8A"
#define G_DOWN   "\x8B"
#define G_CHECK  "\x8C"
#define G_CROSS  "\x8D"
#define G_SQ     "\x8E"   /* superscript 2 */
#define G_CUBE   "\x8F"   /* superscript 3 */
#define G_INT    "\x90"
#define G_SUM    "\x91"
#define G_MU     "\x92"
#define G_XBAR   "\x93"
#define G_DOT    "\x94"
#define G_INF    "\x95"
#define G_TRI    "\x96"   /* small right-pointing triangle */
#define G_DELTA  "\x97"
#define G_I_GEO  "\x98"   /* icons */
#define G_I_STAT "\x99"
#define G_I_LIST "\x9A"
#define G_I_WAVE "\x9B"
#define G_I_ASK  "\x9C"
#define G_DIV    "\x9D"
#define G_TIMES  "\x9E"

void ui_init(void);
void ui_text(const char *s, int x, int y, uint8_t fg);
void ui_bold(const char *s, int x, int y, uint8_t fg);
int ui_w(const char *s);
int ui_wordmark(int x, int y, int scale, uint8_t fg, int cursor);
void ui_title(const char *left, const char *right);   /* left 0 = wordmark */
void ui_title_right(const char *right);
void ui_status(void);                                    /* clock + battery, right of the title bar */
void ui_badge(int x, int y, int size, const char *glyph, uint8_t bg, uint8_t fg);
void ui_card(int x, int y, int w, int h, uint8_t fill, uint8_t edge);
void ui_center(const char *s, int y, uint8_t fg);
void ui_meter(int x, int y, int w, int h, int val, int max);
void ui_num(char *p, unsigned long v);
void ui_tenths(char *p, unsigned long tenths);

void ui_softkeys(const char *a, const char *b, const char *c, const char *d, const char *e);
void ui_focus_clear(void);
void ui_focus_first(void);
int ui_focused(void);
int ui_soft_index(uint8_t k);
int ui_soft_handle(uint8_t k);
uint8_t ui_wait_key(void);

#endif
