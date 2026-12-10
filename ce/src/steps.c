/* STEPS: the solution one line at a time.  The text the model wrote while
 * THINKING is kept here (with its colors); NEXT reveals the next step, and
 * after the last step comes the answer card with the answer check. */
#include <graphx.h>
#include <string.h>

#include "check.h"
#include "keys.h"
#include "steps.h"
#include "misc.h"
#include "ui.h"

#define SOLN 900
#define MAXST 24
#define COLS 34
#define TX 34
#define Y0 46
#define Y1 206
#define LH 11

static char sol[SOLN];
static uint8_t col[SOLN];
static int nsol;
static int st_start[MAXST], st_len[MAXST], nst;

void steps_reset(void) { nsol = 0; }

void steps_add(char c, uint8_t color) {
    if (nsol < SOLN) {
        sol[nsol] = c;
        col[nsol] = color;
        nsol++;
    }
}

/* lines of the solution, up to the "ans: " line */
static void split(void) {
    int i = 0;
    nst = 0;
    while (i < nsol && nst < MAXST) {
        int j = i;
        while (j < nsol && sol[j] != '\n') j++;
        if (j - i >= 5 && !memcmp(sol + i, "ans: ", 5)) break;
        if (j > i) {
            st_start[nst] = i;
            st_len[nst] = j - i;
            nst++;
        }
        i = j + 1;
    }
}

int steps_count(void) {
    split();
    return nst;
}

/* wrapped line count of a step (break at a space when one is near the end) */
static int wrap(int s, int len, int *brk, int maxb) {
    int n = 0, at = 0;
    while (len - at > COLS && n < maxb) {
        int cut = COLS, k;
        for (k = COLS; k > COLS - 12; k--)
            if (sol[s + at + k] == ' ') { cut = k + 1; break; }
        brk[n++] = at + cut;
        at += cut;
    }
    return n + 1;
}

static int step_h(int i) {
    int brk[6];
    return wrap(st_start[i], st_len[i], brk, 6) * LH + 8;
}

static void draw_step(int i, int y, int current) {
    int brk[6], lines = wrap(st_start[i], st_len[i], brk, 6), h = lines * LH + 8, k, l = 0, x = TX, yy = y + 5;
    char num[4];
    ui_num(num, (unsigned long)(i + 1));
    if (current) ui_card(4, y, 312, h, C_WHITE, C_INK);
    ui_badge(9, y + 3, 16, num, current ? C_INK : C_FAINT, current ? C_LCD : C_INK);
    for (k = 0; k < st_len[i]; k++) {
        if (l < lines - 1 && k == brk[l]) {
            l++;
            x = TX;
            yy += LH;
        }
        gfx_SetTextFGColor(current ? col[st_start[i] + k] : (col[st_start[i] + k] == C_INK ? C_INK : C_DIM));
        gfx_SetTextXY(x, yy);
        gfx_PrintChar(sol[st_start[i] + k]);
        x += 8;
    }
}

/* the check result: a colored badge with a label, and what was checked below it (24 px) */
void steps_check_line(int x, int y, int code, const char *how) {
    char h[37];
    strncpy(h, how, 36);
    h[36] = 0;
    if (code == CK_OK) {
        ui_badge(x, y - 3, 14, G_CHECK, C_OK, C_WHITE);
        ui_bold("checked", x + 20, y, C_OK);
    } else if (code == CK_BAD) {
        ui_badge(x, y - 3, 14, G_CROSS, C_ERR, C_WHITE);
        ui_bold(M_CHECK_FAILED, x + 20, y, C_ERR);
    } else {
        ui_badge(x, y - 3, 14, "-", C_FAINT, C_INK);
        ui_bold("not checked", x + 20, y, C_DIM);
        if (!h[0]) strcpy(h, M_NO_TEST);
    }
    ui_text(h, x + 20, y + 12, code == CK_SKIP ? C_DIM : C_INK);
}

void steps_answer_card(int y, const char *ans, int code, const char *how) {
    int n = (int)strlen(ans), big = n <= 16, two = n > 36;
    int cy = y + (big ? 42 : two ? 46 : 34);
    ui_card(4, y, 312, cy - y + 28, C_WHITE, C_INK);
    ui_bold("ANSWER", 12, y + 6, C_ACCENT);
    if (big) {
        gfx_SetTextScale(2, 2);
        ui_bold(ans, 12, y + 19, C_INK);
        gfx_SetTextScale(1, 1);
    } else {
        char part[40];
        memcpy(part, ans, (size_t)(two ? 36 : n));
        part[two ? 36 : n] = 0;
        ui_bold(part, 12, y + 19, C_INK);
        if (two) ui_bold(ans + 36, 12, y + 31, C_INK);
    }
    steps_check_line(12, cy, code, how);
}

/* returns when the user leaves */
void steps_show(const char *prompt, const char *topic, const char *ans, int code, const char *how) {
    int cur = 0, first, i;
    split();
    ui_focus_clear();
    for (;;) {
        uint8_t k;
        int r, y, need, done = cur >= nst;
        char right[16];
        /* title: STEPS  k of n */
        ui_num(right, (unsigned long)(done ? nst : cur + 1));
        strcat(right, " of ");
        ui_num(right + strlen(right), (unsigned long)nst);
        ui_title("STEPS", done ? "answer" : right);
        ui_text(">", 10, 28, C_DIM);
        {
            char p[36];
            strncpy(p, prompt, 34);
            p[34] = 0;
            ui_text(p, 26, 28, C_DIM);
        }
        /* progress: one segment per step, then the answer */
        for (i = 0; i <= nst; i++) {
            int w = 300 / (nst + 1), x = 10 + i * w;
            gfx_SetColor(i < cur || (i == cur && !done) ? C_INK : i == nst && done ? C_OK : C_FAINT);
            gfx_FillRectangle_NoClip(x, 39, w - 2, 3);
        }
        /* which steps fit: the current one and as many before it as possible */
        need = done ? 82 : 0;
        first = done ? nst : cur;
        if (!done) need = step_h(cur);
        while (first > 0 && need + step_h(first - 1) + 2 <= Y1 - Y0) {
            first--;
            need += step_h(first) + 2;
        }
        y = Y0;
        for (i = first; i < nst && i <= cur; i++) {
            draw_step(i, y, i == cur && !done);
            y += step_h(i) + 2;
        }
        if (done) steps_answer_card(y + 2 > Y1 - 82 ? Y1 - 82 : y + 2, ans, code, how);
        else if (cur == nst - 1) ui_text(M_NEXT_ANSWER, 180, Y1 - 4, C_DIM);
        ui_softkeys("PREV", "NEXT", "ALL", 0, "BACK");
        k = ui_wait_key();
        r = ui_soft_handle(k);
        if (r == 4 || k == sk_Clear || k == sk_Mode) return;
        if (r == UI_EAT || r == UI_LEAVE) continue;
        if (r == 0 || k == sk_Up || k == sk_Left) { if (cur) cur--; }
        else if (r == 1 || k == sk_Down || k == sk_Right || k == sk_Enter) { if (cur < nst) cur++; }
        else if (r == 2) cur = nst;
        (void)topic;
    }
}
