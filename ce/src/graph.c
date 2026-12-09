/* picoLLM grapher: draws a gspec on a TI-style grid with pan, zoom and trace. */
#include <graphx.h>
#include <math.h>
#include <string.h>
#include <ti/getcsc.h>

#include "charset.h"
#include "graph.h"
#include "gspec.h"
#include "ui.h"

#define X0 6
#define X1 314
#define Y0 24
#define Y1 192
#define PW (X1 - X0)
#define PH (Y1 - Y0)

static gspec G;
static float xmin, xmax, ymin, ymax;
static int tracing, tcurve;
static float tx;

static int sx(float x) { return X0 + (int)((x - xmin) / (xmax - xmin) * PW); }
static int sy(float y) { return Y1 - (int)((y - ymin) / (ymax - ymin) * PH); }
static float wx(int px) { return xmin + (float)(px - X0) * (xmax - xmin) / PW; }

static uint8_t col(int c) {
    return c == GC_INK ? C_INK : c == GC_ACCENT ? C_ACCENT : C_DIM;
}

static float nice_step(float range) {
    float raw = range / 8, p = 1;
    if (raw <= 0) return 1;
    while (p * 10 <= raw) p *= 10;
    while (p > raw) p /= 10;
    if (raw / p > 5) return p * 10;
    if (raw / p > 2) return p * 5;
    if (raw / p > 1) return p * 2;
    return p;
}

static void label_box(const char *s, int x, int y, uint8_t fg) {
    int w = (int)strlen(s) * 8;
    if (x + w > X1 - 2) x = X1 - 2 - w;
    if (x < X0 + 2) x = X0 + 2;
    if (y < Y0 + 2) y = Y0 + 2;
    if (y > Y1 - 10) y = Y1 - 10;
    gfx_SetColor(C_LCD);
    gfx_FillRectangle_NoClip(x - 1, y - 1, w + 2, 10);
    ui_text(s, x, y, fg);
}

static void pair_text(char *b, float x, float y) {
    char t[16];
    strcpy(b, "(");
    g_fmt(x, t);
    strcat(b, t);
    strcat(b, ", ");
    g_fmt(y, t);
    strcat(b, t);
    strcat(b, ")");
}

static void dot(int x, int y, uint8_t c, int open) {
    if (x < X0 || x > X1 || y < Y0 || y > Y1) return;
    gfx_SetColor(c);
    gfx_FillCircle_NoClip(x, y, 3);
    if (open) {
        gfx_SetColor(C_LCD);
        gfx_FillCircle_NoClip(x, y, 1);
    }
}

static void grid_and_axes(void) {
    float st, v;
    char t[16];
    gfx_SetColor(C_LCD);
    gfx_FillRectangle_NoClip(X0, Y0, PW + 1, PH + 1);
    gfx_SetColor(C_PANEL);
    st = nice_step(xmax - xmin);
    for (v = ceilf(xmin / st) * st; v <= xmax; v += st) gfx_VertLine_NoClip(sx(v), Y0, PH);
    st = nice_step(ymax - ymin);
    for (v = ceilf(ymin / st) * st; v <= ymax; v += st) gfx_HorizLine_NoClip(X0, sy(v), PW);
    gfx_SetColor(C_INK);
    if (ymin <= 0 && ymax >= 0) gfx_HorizLine_NoClip(X0, sy(0), PW);
    if (xmin <= 0 && xmax >= 0) gfx_VertLine_NoClip(sx(0), Y0, PH);
    gfx_Rectangle_NoClip(X0, Y0, PW + 1, PH + 1);
    /* window corners */
    g_fmt(xmin, t); ui_text(t, X0 + 2, Y1 - 9, C_DIM);
    g_fmt(xmax, t); ui_text(t, X1 - 1 - (int)strlen(t) * 8, Y1 - 9, C_DIM);
    g_fmt(ymax, t); ui_text(t, X0 + 2, Y0 + 2 + 10 * G.ncurve, C_DIM);
    g_fmt(ymin, t); ui_text(t, X0 + 2, Y1 - 19, C_DIM);
}

static void draw_curve(int c) {
    int px, have = 0, ly = 0;
    uint8_t k = col(G.ccol[c]);
    gfx_SetColor(k);
    for (px = X0; px <= X1; px++) {
        float y = g_curve(&G, c, wx(px));
        int py;
        if (isnan(y) || y > ymax + (ymax - ymin) * 4 || y < ymin - (ymax - ymin) * 4) { have = 0; continue; }
        py = sy(y);
        if (have && (ly - py < PH && py - ly < PH)) {
            gfx_Line(px - 1, ly, px, py);
            if (G.ccol[c] == GC_INK) gfx_Line(px - 1, ly + 1, px, py + 1);
        }
        have = 1;
        ly = py;
    }
}

static void shade_area(void) {
    int px, p0 = sx(G.sa), p1 = sx(G.sb), zy;
    if (p0 < X0) p0 = X0;
    if (p1 > X1) p1 = X1;
    zy = ymin > 0 ? Y1 : ymax < 0 ? Y0 : sy(0);
    gfx_SetColor(C_FAINT);
    for (px = p0; px <= p1; px++) {
        float y = g_curve(&G, 0, wx(px));
        int py;
        if (isnan(y)) continue;
        py = sy(y);
        if (py < Y0) py = Y0;
        if (py > Y1) py = Y1;
        if (py < zy) gfx_VertLine_NoClip(px, py, zy - py);
        else gfx_VertLine_NoClip(px, zy, py - zy);
    }
}

static int rel_holds(int rel, float a, float b) {
    switch (rel) {
        case '<': return a < b;
        case '>': return a > b;
        case CH_LE: return a <= b;
        case CH_GE: return a >= b;
    }
    return 0;
}

static void shade_ineq(void) {
    int px, y = (ymin <= 0 && ymax >= 0) ? sy(0) : Y1 - 3;
    gfx_SetColor(C_ACCENT);
    for (px = X0 + 1; px < X1; px++) {
        float x = wx(px), a = g_curve(&G, 0, x), b = g_curve(&G, 1, x);
        if (!isnan(a) && !isnan(b) && rel_holds(G.ineq_rel, a, b)) gfx_VertLine_NoClip(px, y - 2, 5);
    }
}

static void draw_segment(int i) {
    int x0 = sx(G.sx0[i]), y0 = sy(G.sy0[i]), x1 = sx(G.sx1[i]), y1 = sy(G.sy1[i]);
    uint8_t c = i == 2 ? C_ACCENT : C_INK;
    gfx_SetColor(c);
    gfx_Line(x0, y0, x1, y1);
    gfx_Line(x0 + 1, y0, x1 + 1, y1);
    if (G.sarrow[i]) {
        float dx = (float)(x1 - x0), dy = (float)(y1 - y0), L = sqrtf(dx * dx + dy * dy);
        if (L > 4) {
            float ux = dx / L, uy = dy / L;
            int ax = x1 - (int)(ux * 9 - uy * 5), ay = y1 - (int)(uy * 9 + ux * 5);
            int bx = x1 - (int)(ux * 9 + uy * 5), by = y1 - (int)(uy * 9 - ux * 5);
            gfx_FillTriangle(x1, y1, ax, ay, bx, by);
        }
    }
}

static void legend(void) {
    int c;
    for (c = 0; c < G.ncurve; c++) {
        char lab[26];
        int y = Y0 + 3 + c * 10;
        strncpy(lab, G.clabel[c], 24);
        lab[24] = 0;
        gfx_SetColor(C_LCD);
        gfx_FillRectangle_NoClip(X0 + 2, y - 1, 16 + (int)strlen(lab) * 8, 10);
        gfx_SetColor(col(G.ccol[c]));
        gfx_FillRectangle_NoClip(X0 + 3, y + 3, 10, 2);
        ui_text(lab, X0 + 16, y, col(G.ccol[c]));
    }
}

/* the line under the plot: markers, answer, or trace position */
static char info[48];

static void info_line(void) {
    gfx_SetColor(C_LCD);
    gfx_FillRectangle_NoClip(0, Y1 + 2, 320, 16);
    ui_bold(info, 8, Y1 + 6, C_INK);
}

static void draw_xy(const char *answer) {
    float r[8], xe;
    int i, nr;
    grid_and_axes();
    gfx_SetClipRegion(X0 + 1, Y0 + 1, X1, Y1);
    if (G.shade) shade_area();
    if (G.ineq_rel) shade_ineq();
    for (i = G.ncurve - 1; i >= 0; i--) draw_curve(i);
    for (i = 0; i < G.nseg; i++) draw_segment(i);
    gfx_SetClipRegion(0, 0, 320, 240);
    info[0] = 0;
    nr = g_roots(&G, xmin, xmax, r, 8);
    for (i = 0; i < nr; i++) {
        char b[24];
        float y = g_curve(&G, 0, r[i]);
        dot(sx(r[i]), sy(y), C_ACCENT, 0);
        pair_text(b, r[i], y);
        if (nr <= 3) label_box(b, sx(r[i]) + 6, sy(y) - 12, C_ACCENT);
    }
    if (nr) {
        char t[16];
        strcpy(info, "x = ");
        for (i = 0; i < nr && i < 4; i++) {
            g_fmt(r[i], t);
            if (i) strcat(info, ", ");
            strcat(info, t);
        }
    }
    if (G.mark_extremum && g_extremum(&G, xmin, xmax, &xe)) {
        char b[24];
        float y = g_curve(&G, 0, xe);
        dot(sx(xe), sy(y), C_ACCENT, 0);
        pair_text(b, xe, y);
        label_box(b, sx(xe) + 6, sy(y) + 6, C_ACCENT);
        strcpy(info, "vertex ");
        strcat(info, b);
    }
    for (i = 0; i < G.npts; i++) {
        dot(sx(G.px[i]), sy(G.py[i]), G.popen[i] ? C_ACCENT : C_INK, G.popen[i]);
        if (G.npts <= 3) {
            char b[24];
            pair_text(b, G.px[i], G.py[i]);
            label_box(b, sx(G.px[i]) + 6, sy(G.py[i]) - 12, G.popen[i] ? C_ACCENT : C_INK);
        }
    }
    legend();
    if (G.info[0]) strcpy(info, G.info);
    if (!info[0] && answer) strncpy(info, answer, 39), info[39] = 0;
    if (tracing && G.ncurve) {
        char b[24];
        float y = g_curve(&G, tcurve, tx);
        int px = sx(tx), py = sy(y);
        if (!isnan(y)) {
            gfx_SetColor(C_INK);
            gfx_HorizLine_NoClip(px - 5, py, 11);
            gfx_VertLine_NoClip(px, py - 5, 11);
            gfx_Rectangle_NoClip(px - 2, py - 2, 5, 5);
        }
        strcpy(info, G.clabel[tcurve]);
        info[12] = 0;
        strcat(info, "  ");
        pair_text(b, tx, y);
        strcat(info, b);
    }
    info_line();
}

static void draw_unit(const char *answer) {
    const int cx = 160, cy = 108, R = 72;
    float a = G.angle * 3.14159265f / 180.0f, c = cosf(a), s = sinf(a);
    int px = cx + (int)(c * R), py = cy - (int)(s * R), i;
    char b[32];
    gfx_SetColor(C_LCD);
    gfx_FillRectangle_NoClip(X0, Y0, PW + 1, PH + 1);
    gfx_SetColor(C_INK);
    gfx_Rectangle_NoClip(X0, Y0, PW + 1, PH + 1);
    gfx_HorizLine_NoClip(cx - R - 14, cy, 2 * R + 28);
    gfx_VertLine_NoClip(cx, cy - R - 10, 2 * R + 20);
    gfx_Circle_NoClip(cx, cy, R);
    gfx_Circle_NoClip(cx, cy, R - 1);
    ui_text("1", cx + R + 3, cy + 3, C_DIM);
    ui_text("-1", cx - R - 18, cy + 3, C_DIM);
    ui_text("1", cx + 3, cy - R - 9, C_DIM);
    /* projections */
    gfx_SetColor(C_FAINT);
    gfx_VertLine_NoClip(px, py < cy ? py : cy, py < cy ? cy - py : py - cy);
    gfx_HorizLine_NoClip(px < cx ? px : cx, py, px < cx ? cx - px : px - cx);
    /* angle arc */
    gfx_SetColor(C_ACCENT);
    for (i = 0; i <= 60; i++) {
        float t = a * (float)i / 60.0f;
        gfx_SetPixel(cx + (int)(cosf(t) * 18), cy - (int)(sinf(t) * 18));
        gfx_SetPixel(cx + (int)(cosf(t) * 19), cy - (int)(sinf(t) * 19));
    }
    gfx_SetColor(C_INK);
    gfx_Line(cx, cy, px, py);
    gfx_Line(cx + 1, cy, px + 1, py);
    gfx_FillCircle_NoClip(px, py, 4);
    g_fmt(G.angle, b);
    strcat(b, "\x84");
    label_box(b, cx + 22, cy - 22, C_ACCENT);
    strcpy(b, "(");
    {
        char t[12];
        g_fmt(c, t); strcat(b, t); strcat(b, ", ");
        g_fmt(s, t); strcat(b, t); strcat(b, ")");
    }
    label_box(b, px + (c >= 0 ? 8 : -8 - (int)strlen(b) * 8), py + (s >= 0 ? -14 : 6), C_INK);
    ui_text("cos", X0 + 4, Y0 + 4, C_DIM);
    ui_text("= x", X0 + 32, Y0 + 4, C_INK);
    ui_text("sin", X0 + 4, Y0 + 14, C_DIM);
    ui_text("= y", X0 + 32, Y0 + 14, C_INK);
    strcpy(info, "answer: ");
    if (answer) strncat(info, answer, 30);
    info_line();
}

static void draw_dots(void) {
    static float v[24];
    float mean = 0, med, st, x;
    int n = G.nvals, i, j, base = 150;
    char t[16];
    memcpy(v, G.vals, sizeof(float) * (size_t)n);
    for (i = 1; i < n; i++)
        for (j = i; j > 0 && v[j - 1] > v[j]; j--) { float k = v[j]; v[j] = v[j - 1]; v[j - 1] = k; }
    for (i = 0; i < n; i++) mean += v[i];
    mean /= (float)n;
    med = n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
    gfx_SetColor(C_LCD);
    gfx_FillRectangle_NoClip(X0, Y0, PW + 1, PH + 1);
    gfx_SetColor(C_INK);
    gfx_Rectangle_NoClip(X0, Y0, PW + 1, PH + 1);
    gfx_HorizLine_NoClip(X0 + 4, base, PW - 8);
    st = nice_step(xmax - xmin);
    for (x = ceilf(xmin / st) * st; x <= xmax; x += st) {
        gfx_VertLine_NoClip(sx(x), base, 4);
        g_fmt(x, t);
        ui_text(t, sx(x) - (int)strlen(t) * 4, base + 7, C_DIM);
    }
    for (i = 0; i < n; i++) {
        int stack = 0;
        for (j = 0; j < i; j++)
            if (v[j] == v[i]) stack++;
        gfx_SetColor(C_INK);
        gfx_FillCircle_NoClip(sx(v[i]), base - 6 - stack * 9, 3);
    }
    gfx_SetColor(C_ACCENT);
    gfx_FillTriangle(sx(mean), base + 18, sx(mean) - 4, base + 25, sx(mean) + 4, base + 25);
    ui_text("mean", sx(mean) - 16, base + 27, C_ACCENT);
    gfx_SetColor(C_DIM);
    gfx_VertLine_NoClip(sx(med), Y0 + 20, base - Y0 - 22);
    ui_text("median", sx(med) - 24, Y0 + 10, C_DIM);
    strcpy(info, "n=");
    { char b[8]; b[0] = (char)('0' + n / 10); b[1] = (char)('0' + n % 10); b[2] = 0; strcat(info, n < 10 ? b + 1 : b); }
    strcat(info, "  mean=");
    g_fmt(mean, t); strcat(info, t);
    strcat(info, "  median=");
    g_fmt(med, t); strcat(info, t);
    info_line();
}

static void draw_all(const char *answer, const char *title) {
    ui_title("GRAPH", title);
    if (G.kind == GK_UNIT) draw_unit(answer);
    else if (G.kind == GK_DOTS) draw_dots();
    else draw_xy(answer);
    if (G.kind == GK_XY) ui_softkeys("FIT", "OUT", "IN", tracing ? "PAN" : "TRACE", "BACK");
    else ui_softkeys(0, 0, 0, 0, "BACK");
}

int graph_available(int topic, const char *prompt, const char *answer) {
    return g_build(&G, topic, prompt, answer);
}

static void zoom(float f) {
    float cx = (xmin + xmax) / 2, cy = (ymin + ymax) / 2;
    float hx = (xmax - xmin) / 2 * f, hy = (ymax - ymin) / 2 * f;
    xmin = cx - hx; xmax = cx + hx;
    ymin = cy - hy; ymax = cy + hy;
}

void graph_show(int topic, const char *prompt, const char *answer, const char *title) {
    if (!g_build(&G, topic, prompt, answer)) return;
    g_window(&G, &xmin, &xmax, &ymin, &ymax);
    tracing = 0;
    tcurve = 0;
    tx = (xmin + xmax) / 2;
    ui_focus_clear();
    for (;;) {
        uint8_t k;
        int s;
        draw_all(answer, title);
        k = ui_wait_key();
        s = ui_soft_handle(k);
        if (s == 4 || k == sk_Clear || k == sk_Mode) return;
        if (G.kind != GK_XY) continue;
        if (s == 0) { g_window(&G, &xmin, &xmax, &ymin, &ymax); continue; }
        if (s == 1) { zoom(2); continue; }
        if (s == 2) { zoom(0.5f); continue; }
        if (s == 3) {
            tracing = !tracing && G.ncurve > 0;
            if (tracing && (tx < xmin || tx > xmax)) tx = (xmin + xmax) / 2;
            continue;
        }
        if (s != UI_NONE) continue;
        if (tracing) {
            float step = (xmax - xmin) / PW * 3;
            if (k == sk_Left) tx -= step;
            else if (k == sk_Right) tx += step;
            else if (k == sk_Up || k == sk_Down) tcurve = (tcurve + 1) % G.ncurve;
            if (tx < xmin) { float d = xmin - tx; xmin -= d; xmax -= d; }
            if (tx > xmax) { float d = tx - xmax; xmin += d; xmax += d; }
        } else {
            float dx = (xmax - xmin) / 4, dy = (ymax - ymin) / 4;
            if (k == sk_Left) { xmin -= dx; xmax -= dx; }
            else if (k == sk_Right) { xmin += dx; xmax += dx; }
            else if (k == sk_Up) { ymin += dy; ymax += dy; }
            else if (k == sk_Down) { ymin -= dy; ymax -= dy; }
        }
    }
}
