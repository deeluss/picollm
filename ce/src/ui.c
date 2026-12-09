/* picoLLM look & feel.  The button row sits over the y= window zoom trace graph
 * keys; each button names its key, and the row can also be reached with the
 * down arrow, moved along with left/right and pressed with enter. */
#include <graphx.h>
#include <string.h>

#include "keys.h"
#include "ui.h"

static uint8_t font[256 * 8];
static const uint8_t glyphs[][8] = {
    {0x00, 0x00, 0xFE, 0x6C, 0x6C, 0x6C, 0x6C, 0x00}, /* π */
    {0x38, 0x6C, 0xC6, 0xFE, 0xC6, 0x6C, 0x38, 0x00}, /* θ */
    {0x00, 0x00, 0x7E, 0xD8, 0xCC, 0xCC, 0x78, 0x00}, /* σ */
    {0x0F, 0x0C, 0x0C, 0x0C, 0xEC, 0x6C, 0x3C, 0x1C}, /* √ */
    {0x38, 0x6C, 0x6C, 0x38, 0x00, 0x00, 0x00, 0x00}, /* ° */
    {0x18, 0x18, 0x7E, 0x18, 0x18, 0x00, 0x7E, 0x00}, /* ± */
    {0x00, 0x76, 0xDC, 0x00, 0x76, 0xDC, 0x00, 0x00}, /* ≈ */
    {0x0C, 0x18, 0x30, 0x18, 0x0C, 0x00, 0x7E, 0x00}, /* ≤ */
    {0x30, 0x18, 0x0C, 0x18, 0x30, 0x00, 0x7E, 0x00}, /* ≥ */
    {0x00, 0x18, 0x0C, 0xFE, 0x0C, 0x18, 0x00, 0x00}, /* → */
    {0x18, 0x3C, 0x7E, 0x18, 0x18, 0x18, 0x18, 0x00}, /* ↑ */
    {0x18, 0x18, 0x18, 0x18, 0x7E, 0x3C, 0x18, 0x00}, /* ↓ */
};

void ui_init(void) {
    const uint8_t *def;
    gfx_palette[C_LCD]    = gfx_RGBTo1555(207, 232, 243);
    gfx_palette[C_INK]    = gfx_RGBTo1555(11, 22, 34);
    gfx_palette[C_DIM]    = gfx_RGBTo1555(88, 106, 120);
    gfx_palette[C_ACCENT] = gfx_RGBTo1555(28, 98, 132);
    gfx_palette[C_FAINT]  = gfx_RGBTo1555(160, 192, 207);
    gfx_palette[C_ERR]    = gfx_RGBTo1555(160, 36, 36);
    gfx_palette[C_PANEL]  = gfx_RGBTo1555(190, 219, 232);
    def = gfx_SetFontData(font);
    memcpy(font, def, 128 * 8);
    memcpy(font + 0x80 * 8, glyphs, sizeof glyphs);
    gfx_SetMonospaceFont(8);
    gfx_SetTextTransparentColor(0);
    gfx_SetTextBGColor(0);
    gfx_SetTransparentColor(0);
}

void ui_text(const char *s, int x, int y, uint8_t fg) {
    gfx_SetTextFGColor(fg);
    gfx_PrintStringXY(s, x, y);
}

void ui_bold(const char *s, int x, int y, uint8_t fg) {
    ui_text(s, x, y, fg);
    ui_text(s, x + 1, y, fg);
}

int ui_w(const char *s) { return (int)strlen(s) * 8; }

void ui_num(char *p, unsigned long v) {
    char t[12];
    int n = 0;
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) *p++ = t[--n];
    *p = 0;
}

void ui_tenths(char *p, unsigned long tenths) {
    ui_num(p, tenths / 10);
    p += strlen(p);
    *p++ = '.';
    *p++ = (char)('0' + tenths % 10);
    *p = 0;
}

int ui_wordmark(int x, int y, int scale, uint8_t fg, int cursor) {
    gfx_SetTextScale((uint8_t)scale, (uint8_t)scale);
    ui_text("pico", x, y, fg);
    ui_text("LLM", x + 32 * scale, y, fg);
    ui_text("LLM", x + 32 * scale + scale, y, fg);
    gfx_SetTextScale(1, 1);
    x += 56 * scale + scale;
    if (cursor) {
        gfx_SetColor(fg);
        gfx_FillRectangle_NoClip(x + scale, y + 7 * scale, 7 * scale, scale > 1 ? scale : 2);
    }
    return x;
}

void ui_title(const char *left, const char *right) {
    gfx_FillScreen(C_LCD);
    gfx_SetColor(C_INK);
    gfx_FillRectangle_NoClip(0, 0, 320, BAR_H);
    if (left) ui_bold(left, 8, 7, C_LCD);
    else ui_wordmark(8, 7, 1, C_LCD, 1);
    if (right) ui_bold(right, 311 - ui_w(right), 7, C_LCD);
}

void ui_title_right(const char *right) {
    gfx_SetColor(C_INK);
    gfx_FillRectangle_NoClip(176, 0, 144, BAR_H);
    if (right) ui_bold(right, 311 - ui_w(right), 7, C_LCD);
}

void ui_meter(int x, int y, int w, int h, int val, int max) {
    int f = max > 0 ? (int)((long)w * val / max) : 0;
    if (f > w) f = w;
    if (f < 0) f = 0;
    gfx_SetColor(C_FAINT);
    gfx_FillRectangle_NoClip(x, y, w, h);
    gfx_SetColor(C_ACCENT);
    if (f) gfx_FillRectangle_NoClip(x, y, f, h);
}

/* ---- button row ---------------------------------------------------------------------- */
static const char *const key_names[5] = {"y=", "window", "zoom", "trace", "graph"};
static const char *lab[5];
static int focus = -1;

static void draw_row(void) {
    int i;
    gfx_SetColor(C_LCD);
    gfx_FillRectangle_NoClip(0, KEY_Y, 320, 240 - KEY_Y);
    gfx_SetColor(C_INK);
    gfx_FillRectangle_NoClip(0, KEY_Y, 320, 1);
    for (i = 0; i < 5; i++) {
        int x = 2 + 64 * i, mid = x + 30;
        if (!lab[i]) continue;
        gfx_SetColor(C_INK);
        if (i == focus) {
            gfx_FillRectangle_NoClip(x, KEY_Y + 3, 60, 26);
            ui_bold(lab[i], mid - ui_w(lab[i]) / 2, KEY_Y + 7, C_LCD);
            ui_text(key_names[i], mid - ui_w(key_names[i]) / 2, KEY_Y + 18, C_FAINT);
        } else {
            gfx_Rectangle_NoClip(x, KEY_Y + 3, 60, 26);
            ui_bold(lab[i], mid - ui_w(lab[i]) / 2, KEY_Y + 7, C_INK);
            ui_text(key_names[i], mid - ui_w(key_names[i]) / 2, KEY_Y + 18, C_DIM);
        }
    }
}

void ui_softkeys(const char *a, const char *b, const char *c, const char *d, const char *e) {
    lab[0] = a; lab[1] = b; lab[2] = c; lab[3] = d; lab[4] = e;
    if (focus >= 0 && !lab[focus]) focus = -1;
    draw_row();
}

void ui_focus_clear(void) { focus = -1; }

void ui_focus_first(void) {
    int i;
    for (i = 0; i < 5; i++)
        if (lab[i]) { focus = i; break; }
    draw_row();
}

int ui_focused(void) { return focus; }

int ui_soft_index(uint8_t k) {
    switch (k) {
        case sk_Yequ: return 0;
        case sk_Window: return 1;
        case sk_Zoom: return 2;
        case sk_Trace: return 3;
        case sk_Graph: return 4;
    }
    return -1;
}

int ui_soft_handle(uint8_t k) {
    int s = ui_soft_index(k), i;
    if (s >= 0) {
        if (!lab[s]) return UI_EAT;
        focus = -1;
        return s;
    }
    if (focus < 0) return UI_NONE;
    switch (k) {
        case sk_Left:
            for (i = focus - 1; i >= 0; i--)
                if (lab[i]) { focus = i; break; }
            draw_row();
            return UI_EAT;
        case sk_Right:
            for (i = focus + 1; i < 5; i++)
                if (lab[i]) { focus = i; break; }
            draw_row();
            return UI_EAT;
        case sk_Enter:
            s = focus;
            focus = -1;
            return s;
        case sk_Up:
            focus = -1;
            draw_row();
            return UI_LEAVE;
        case sk_Down:
            return UI_EAT;
    }
    return UI_NONE;
}

uint8_t ui_wait_key(void) {
    uint8_t k;
    while (!(k = os_GetCSC()))
        ;
    return k;
}
