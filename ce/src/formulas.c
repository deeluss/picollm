/* Formula sheet: five subjects, two pages each, seven formulas a page.
 * Each row is a small name with the formula under it in bold. */
#include <graphx.h>
#include <string.h>

#include "formulas.h"
#include "keys.h"
#include "texts.h"
#include "ui.h"

#define PI "\x80"
#define TH "\x81"
#define SG "\x82"
#define RT "\x83"
#define DG "\x84"
#define PM "\x85"

typedef struct {
    const char *name, *f;
} fm_t;












static const char *titles[5];
#define PER 7

static void page(int s, int p) {
    char right[24];
    int i;
    strcpy(right, titles[s]);
    strcat(right, p ? " 2/2" : " 1/2");
    ui_title("FORMULAS", right);
    for (i = 0; i < PER; i++) {
        int id = TX_F_ALG + s * 28 + (p * PER + i) * 2;
        int y = 27 + i * 26;
        if (i % 2 == 0) {
            gfx_SetColor(C_PANEL);
            gfx_FillRectangle_NoClip(4, y, 312, 26);
        }
        ui_text(tx(id), 12, y + 3, C_DIM);
        ui_bold(tx(id + 1), 12, y + 14, C_INK);
    }
}

static void show(int s) {
    int p = 0;
    ui_focus_clear();
    for (;;) {
        uint8_t k;
        int r;
        page(s, p);
        ui_softkeys("PREV", "NEXT", 0, 0, "BACK");
        k = ui_wait_key();
        r = ui_soft_handle(k);
        if (r == 4 || k == sk_Clear || k == sk_Mode) return;
        if (r == UI_EAT || r == UI_LEAVE) continue;
        if (r == 0 || k == sk_Left || k == sk_Up) {
            if (p) p = 0;
            else { s = (s + 4) % 5; p = 1; }
        } else if (r == 1 || k == sk_Right || k == sk_Down || k == sk_Enter) {
            if (!p) p = 1;
            else { s = (s + 1) % 5; p = 0; }
        }
    }
}

int list_menu(const char *left, const char *right, const char *const *items, int n, int sel,
              const char *const *icons, const char *const *subs, const char *const *hints,
              const char *b2, const char *b3, const char *b4, const char *back);

void formulas_screen(void) {
    static const char *const icons[5] = {"x", G_I_GEO, G_I_WAVE, G_INT, G_I_STAT};
    static const char *subs[5];
    tx_fill(titles, TX_F_TITLES, 5);
    tx_fill(subs, TX_F_SUBS, 5);
    int s = 0;
    for (;;) {
        s = list_menu("FORMULAS", "pick a subject", titles, 5, s, icons, subs, 0, 0, 0, 0, "BACK");
        if (s < 0 || s >= 100) return;
        show(s);
    }
}
