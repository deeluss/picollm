/* picoLLM look & feel: palette, font, title bar, button row (soft keys). */
#ifndef PICO_UI_H
#define PICO_UI_H

#include <stdint.h>

enum { C_LCD = 1, C_INK, C_DIM, C_ACCENT, C_FAINT, C_ERR, C_PANEL };

#define BAR_H 22
#define KEY_Y 211

#define UI_NONE  -1   /* key is not for the button row */
#define UI_EAT   -2   /* handled (focus moved) */
#define UI_LEAVE -3   /* up arrow out of the row */

#define G_UP   "\x8A"
#define G_DOWN "\x8B"

void ui_init(void);
void ui_text(const char *s, int x, int y, uint8_t fg);
void ui_bold(const char *s, int x, int y, uint8_t fg);
int ui_w(const char *s);
int ui_wordmark(int x, int y, int scale, uint8_t fg, int cursor);
void ui_title(const char *left, const char *right);   /* left 0 = wordmark */
void ui_title_right(const char *right);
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
