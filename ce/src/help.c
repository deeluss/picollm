/* HELP: five pages.  What you get is on the left in bold; the keys that do it
 * are drawn as navy key caps on the right, like the real calculator keys. */
#include <graphx.h>
#include <string.h>

#include "keys.h"
#include "ui.h"

typedef struct {
    const char *what;
    const char *k1, *k2;   /* key caps; k2 may be 0 (one key) */
    const char *note;      /* small text after the caps, may be 0 */
} row_t;

#define ROW_Y0 46
#define ROW_H  26

static int cap(const char *s, int x, int y) {
    int w = ui_w(s) + 10;
    gfx_SetColor(C_INK);
    gfx_FillRectangle_NoClip(x + 1, y, w - 2, 15);
    gfx_FillRectangle_NoClip(x, y + 1, w, 13);
    ui_text(s, x + 5, y + 4, C_LCD);
    return x + w;
}

static void section(const char *title, const char *sub) {
    ui_bold(title, 12, 29, C_ACCENT);
    if (sub) ui_text(sub, 12 + ui_w(title) + 10, 29, C_DIM);
}

static void rows(const row_t *r, int n) {
    int i;
    for (i = 0; i < n; i++) {
        int y = ROW_Y0 + i * ROW_H, x = 150;
        if (i % 2 == 0) {
            gfx_SetColor(C_PANEL);
            gfx_FillRectangle_NoClip(4, y - 5, 312, ROW_H);
        }
        ui_bold(r[i].what, 12, y + 4, C_INK);
        x = cap(r[i].k1, x, y);
        if (r[i].k2) {
            ui_bold("+", x + 4, y + 4, C_DIM);
            x = cap(r[i].k2, x + 16, y);
        }
        if (r[i].note) ui_text(r[i].note, x + 6, y + 4, C_DIM);
    }
}

static const row_t typing[] = {
    {"=", "sto\x89", 0, 0},
    {"x", "X,T,\x81,n", 0, 0},
    {"a to z", "alpha", "key", 0},
    {"space", "alpha", "0", 0},
    {"< > \x87 \x88 | !", "math", 0, "picker"},
    {"delete", "del", 0, 0},
};

static const row_t mathkeys[] = {
    {"^2", "x^2", 0, 0},
    {"\x83(  root", "2nd", "x^2", 0},
    {"\x80  pi", "2nd", "^", 0},
    {"\x84  degrees", "2nd", "apps", 0},
    {"sin( cos( tan(", "sin", 0, "etc."},
    {"asin( acos(", "2nd", "sin", "etc."},
};

static const row_t graphkeys[] = {
    {"move around", "arrows", 0, 0},
    {"zoom in", "zoom", 0, "IN"},
    {"zoom out", "window", 0, "OUT"},
    {"reset view", "y=", 0, "FIT"},
    {"follow a curve", "trace", 0, G_UP G_DOWN " swap"},
    {"go back", "graph", 0, "or clear"},
};

static void page_buttons(void) {
    static const char *const labs[5] = {"SEND", "EXAMPLE", "", "HELP", "BACK"};
    static const char *const keys[5] = {"y=", "window", "zoom", "trace", "graph"};
    int i;
    section("Buttons", "bottom of the screen");
    ui_text("Each button sits right above a", 12, 46, C_INK);
    ui_text("real key and names it:", 12, 58, C_INK);
    for (i = 0; i < 5; i++) {
        int x = 8 + 62 * i, mid = x + 29;
        if (labs[i][0]) {
            gfx_SetColor(C_INK);
            gfx_Rectangle_NoClip(x, 78, 58, 18);
            ui_bold(labs[i], mid - ui_w(labs[i]) / 2, 83, C_INK);
        }
        ui_bold(G_DOWN, mid - 4, 100, C_DIM);
        cap(keys[i], mid - (ui_w(keys[i]) + 10) / 2, 112);
    }
    gfx_SetColor(C_PANEL);
    gfx_FillRectangle_NoClip(4, 138, 312, 66);
    ui_bold("Or use the arrows:", 12, 144, C_INK);
    ui_text(G_DOWN " from the last item enters the row", 12, 158, C_INK);
    ui_text("\x89 moves along it, enter presses it", 12, 171, C_INK);
    ui_text(G_UP " leaves the row", 12, 184, C_INK);
}

static void page_any(void) {
    static const char *const ex[] = {"derivative of 3x^4", "factor x^2+5x+6", "solve 2x+5<13",
                                     "distance between (1,2),(4,6)", "mean of 2,4,4,5,7"};
    int i;
    section("Ask anything", "home, item 1");
    ui_text("Type a question your own way:", 12, 46, C_INK);
    for (i = 0; i < 5; i++) {
        int y = 62 + i * 18;
        if (i % 2 == 0) {
            gfx_SetColor(C_PANEL);
            gfx_FillRectangle_NoClip(4, y - 4, 312, 18);
        }
        ui_bold(">", 14, y, C_DIM);
        ui_bold(ex[i], 30, y, C_INK);
    }
    ui_text("picoLLM shows its 3 best topic", 12, 160, C_INK);
    ui_text("guesses. Pick one, press SOLVE.", 12, 172, C_INK);
    ui_text("Alpha lock: SET on the home screen.", 12, 190, C_DIM);
}

void help_screen(void) {
    static const char *const names[5] = {"typing", "math keys", "buttons", "graph", "ask"};
    int page = 0;
    ui_focus_clear();
    for (;;) {
        uint8_t k;
        int r, i;
        char right[20];
        right[0] = (char)('1' + page);
        right[1] = '/';
        right[2] = '5';
        right[3] = ' ';
        strcpy(right + 4, names[page]);
        ui_title("HELP", right);
        switch (page) {
            case 0: section("Typing", "what you get / key"); rows(typing, 6); break;
            case 1: section("Math keys", "what you get / key"); rows(mathkeys, 6); break;
            case 2: page_buttons(); break;
            case 3: section("Graph", "after an answer, GRAPH"); rows(graphkeys, 6); break;
            case 4: page_any(); break;
        }
        /* page dots */
        for (i = 0; i < 5; i++) {
            gfx_SetColor(i == page ? C_INK : C_FAINT);
            gfx_FillRectangle_NoClip(140 + i * 10, 205, 6, 4);
        }
        ui_softkeys("PREV", "NEXT", 0, 0, "BACK");
        k = ui_wait_key();
        r = ui_soft_handle(k);
        if (r == 4 || k == sk_Clear || k == sk_Mode) return;
        if (r == 0 || k == sk_Left || k == sk_Up) page = (page + 4) % 5;
        if (r == 1 || k == sk_Right || k == sk_Down || k == sk_Enter) page = (page + 1) % 5;
    }
}
