/* HELP: five pages.  What you get is on the left in bold; the keys that do it
 * are drawn as navy key caps on the right, like the real calculator keys. */
#include <graphx.h>
#include <string.h>

#include "keys.h"
#include "texts.h"
#include "misc.h"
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

static row_t typing[6];

static row_t mathkeys[6];

static row_t graphkeys[6];

static void page_buttons(void) {
    static const char *const labs[5] = {"SEND", "EXAMPLE", "", "HELP", "BACK"};
    static const char *const keys[5] = {"y=", "window", "zoom", "trace", "graph"};
    int i;
    section("Buttons", M_BOTTOM_OF_SCREEN);
    ui_lines(TX_BTN_TOP, 2, 12, 46, 12, C_INK);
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
    ui_bold(M_USE_ARROWS, 12, 144, C_INK);
    ui_lines(TX_BTN_BOTTOM, 3, 12, 158, 13, C_INK);
}

/* every letter and the key it is printed above (green on the calculator) */
static void page_letters(void) {
    static const char *keyname[27];
    tx_fill(keyname, TX_H_LETTERS, 27);
    int i;
    section("Letters", M_LETTERS_SUB);
    for (i = 0; i < 27; i++) {
        int col = i / 9, row = i % 9, x = 8 + col * 104, y = 44 + row * 17;
        char l[2];
        l[0] = i < 26 ? (char)('a' + i) : '_';
        l[1] = 0;
        if (row % 2 == 0) {
            gfx_SetColor(C_PANEL);
            gfx_FillRectangle_NoClip(x - 2, y - 3, 100, 17);
        }
        ui_bold(i < 26 ? l : "spc", x + 4, y + 1, C_INK);
        cap(keyname[i], x + 34, y - 2);
    }
}

static void page_any(void) {
    static const char *ex[5];
    tx_fill(ex, TX_H_EX, 5);
    int i;
    section("Ask anything", "home, item 1");
    ui_text(M_TYPE_YOUR_WAY, 12, 46, C_INK);
    for (i = 0; i < 5; i++) {
        int y = 62 + i * 18;
        if (i % 2 == 0) {
            gfx_SetColor(C_PANEL);
            gfx_FillRectangle_NoClip(4, y - 4, 312, 18);
        }
        ui_bold(">", 14, y, C_DIM);
        ui_bold(ex[i], 30, y, C_INK);
    }
    ui_lines(TX_ANY_BOTTOM, 2, 12, 160, 12, C_INK);
    ui_text(M_ALPHA_LOCK_TIP, 12, 190, C_DIM);
}

void help_screen(void) {
    static const char *names[6];
    tx_fill(names, TX_H_NAMES, 6);
    tx_fill((const char **)typing, TX_H_TYPING, 24);
    tx_fill((const char **)mathkeys, TX_H_MATHKEYS, 24);
    tx_fill((const char **)graphkeys, TX_H_GRAPHKEYS, 24);
    int page = 0;
    ui_focus_clear();
    for (;;) {
        uint8_t k;
        int r, i;
        char right[20];
        right[0] = (char)('1' + page);
        right[1] = '/';
        right[2] = '6';
        right[3] = ' ';
        strcpy(right + 4, names[page]);
        ui_title("HELP", right);
        switch (page) {
            case 0: section("Typing", M_WHAT_KEY); rows(typing, 6); break;
            case 1: section("Math keys", M_WHAT_KEY); rows(mathkeys, 6); break;
            case 2: page_buttons(); break;
            case 3: section("Graph", M_AFTER_ANSWER); rows(graphkeys, 6); break;
            case 4: page_any(); break;
            case 5: page_letters(); break;
        }
        /* page dots */
        for (i = 0; i < 6; i++) {
            gfx_SetColor(i == page ? C_INK : C_FAINT);
            gfx_FillRectangle_NoClip(132 + i * 10, 205, 6, 4);
        }
        ui_softkeys("PREV", "NEXT", 0, 0, "BACK");
        k = ui_wait_key();
        r = ui_soft_handle(k);
        if (r == 4 || k == sk_Clear || k == sk_Mode) return;
        if (r == 0 || k == sk_Left || k == sk_Up) page = (page + 5) % 6;
        if (r == 1 || k == sk_Right || k == sk_Down || k == sk_Enter) page = (page + 1) % 6;
    }
}
