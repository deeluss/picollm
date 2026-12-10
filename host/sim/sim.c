/* picoLLM PC simulator: runs the real app (ce/src) with the real model on a PC.
 * graphx, fileioc and the keypad are replaced by the functions below.
 *
 *   sim <model dir> <out dir> <keys...>
 *
 * Keys are TI key names (enter, down, y=, graph, alpha, math, 3, ...), "@name"
 * saves the screen to <out dir>/name.bmp, and 'text' types the characters of
 * text as calculator keys (digits, + - * / ^ ( ) , . and letters via alpha).
 * When the keys run out the screen is saved as last.bmp and the program ends. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "font.h"
#include "graphx.h"
#include "../../ce/src/keys.h"

uint16_t gfx_palette[256];
static uint8_t vram_buf[320 * 240 * 2];
uint8_t *gfx_vram = vram_buf;
int sim_hour = 9, sim_min = 41;

static uint8_t color, tfg, tbg, ttrans, sx = 1, sy = 1;
static int tx, ty, cx0 = 0, cy0 = 0, cx1 = 320, cy1 = 240;
static const uint8_t *font = sim_font;
static int drawn;   /* drawing calls since the last os_GetCSC */
static const char *outdir;

/* ---- screenshots -------------------------------------------------------------------------- */
static void shot(const char *name) {
    char path[512];
    FILE *f;
    int x, y;
    uint8_t hdr[54] = {'B', 'M'};
    uint32_t size = 54 + 320 * 240 * 3;
    snprintf(path, sizeof path, "%s/%s.bmp", outdir, name);
    f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    memcpy(hdr + 2, &size, 4);
    hdr[10] = 54; hdr[14] = 40;
    hdr[18] = 320 & 255; hdr[19] = 320 >> 8;
    hdr[22] = 240;
    hdr[26] = 1; hdr[28] = 24;
    fwrite(hdr, 1, 54, f);
    for (y = 239; y >= 0; y--)
        for (x = 0; x < 320; x++) {
            uint16_t c = gfx_palette[vram_buf[y * 320 + x]];
            uint8_t px[3];
            px[2] = (uint8_t)(((c >> 10) & 31) * 255 / 31);
            px[1] = (uint8_t)(((c >> 5) & 31) * 255 / 31);
            px[0] = (uint8_t)((c & 31) * 255 / 31);
            fwrite(px, 1, 3, f);
        }
    fclose(f);
}

/* ---- pixels ------------------------------------------------------------------------------- */
static void put(int x, int y, uint8_t c) {
    if (x >= 0 && x < 320 && y >= 0 && y < 240) vram_buf[y * 320 + x] = c;
}
static void putc_clip(int x, int y, uint8_t c) {
    if (x >= cx0 && x < cx1 && y >= cy0 && y < cy1) put(x, y, c);
}

void gfx_Begin(void) { memset(vram_buf, 255, sizeof vram_buf); }
void gfx_End(void) {}
void gfx_SetColor(uint8_t c) { color = c; drawn++; }
void gfx_SetTextFGColor(uint8_t c) { tfg = c; }
void gfx_SetTextBGColor(uint8_t c) { tbg = c; }
void gfx_SetTextTransparentColor(uint8_t c) { ttrans = c; }
void gfx_SetTransparentColor(uint8_t c) { (void)c; }
void gfx_SetTextScale(uint8_t w, uint8_t h) { sx = w; sy = h; }
void gfx_SetTextXY(int x, int y) { tx = x; ty = y; }
void gfx_SetMonospaceFont(uint8_t w) { (void)w; }
uint8_t *gfx_SetFontData(const uint8_t *data) {
    const uint8_t *old = font;
    font = data ? data : sim_font;
    return (uint8_t *)old;
}

void gfx_PrintChar(char ch) {
    const uint8_t *g = font + (uint8_t)ch * 8;
    int r, c, i, j;
    drawn++;
    for (r = 0; r < 8; r++)
        for (c = 0; c < 8; c++) {
            int on = (g[r] >> (7 - c)) & 1;
            uint8_t col = on ? tfg : tbg;
            if (col == ttrans) continue;
            for (i = 0; i < sy; i++)
                for (j = 0; j < sx; j++) put(tx + c * sx + j, ty + r * sy + i, col);
        }
    tx += 8 * sx;
}
void gfx_PrintString(const char *s) { while (*s) gfx_PrintChar(*s++); }
void gfx_PrintStringXY(const char *s, int x, int y) { tx = x; ty = y; gfx_PrintString(s); }

void gfx_FillScreen(uint8_t c) { memset(vram_buf, c, 320 * 240); drawn++; }
void gfx_FillRectangle_NoClip(int x, int y, int w, int h) {
    int i, j;
    drawn++;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++) put(i, j, color);
}
void gfx_FillRectangle(int x, int y, int w, int h) {
    int i, j;
    drawn++;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++) putc_clip(i, j, color);
}
void gfx_HorizLine_NoClip(int x, int y, int len) { gfx_FillRectangle_NoClip(x, y, len, 1); }
void gfx_VertLine_NoClip(int x, int y, int len) { gfx_FillRectangle_NoClip(x, y, 1, len); }
void gfx_HorizLine(int x, int y, int len) { gfx_FillRectangle(x, y, len, 1); }
void gfx_VertLine(int x, int y, int len) { gfx_FillRectangle(x, y, 1, len); }
void gfx_Rectangle_NoClip(int x, int y, int w, int h) {
    gfx_HorizLine_NoClip(x, y, w);
    gfx_HorizLine_NoClip(x, y + h - 1, w);
    gfx_VertLine_NoClip(x, y, h);
    gfx_VertLine_NoClip(x + w - 1, y, h);
}
void gfx_Rectangle(int x, int y, int w, int h) {
    gfx_HorizLine(x, y, w);
    gfx_HorizLine(x, y + h - 1, w);
    gfx_VertLine(x, y, h);
    gfx_VertLine(x + w - 1, y, h);
}
void gfx_SetPixel(int x, int y) { putc_clip(x, y, color); drawn++; }
void gfx_Line(int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0), sx_ = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy_ = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    drawn++;
    for (;;) {
        putc_clip(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        {
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx_; }
            if (e2 <= dx) { err += dx; y0 += sy_; }
        }
    }
}
static int edge(int ax, int ay, int bx, int by, int px, int py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}
void gfx_FillTriangle(int x0, int y0, int x1, int y1, int x2, int y2) {
    int minx = x0, maxx = x0, miny = y0, maxy = y0, x, y;
    int area = edge(x0, y0, x1, y1, x2, y2);
    drawn++;
    if (x1 < minx) minx = x1; if (x2 < minx) minx = x2;
    if (x1 > maxx) maxx = x1; if (x2 > maxx) maxx = x2;
    if (y1 < miny) miny = y1; if (y2 < miny) miny = y2;
    if (y1 > maxy) maxy = y1; if (y2 > maxy) maxy = y2;
    for (y = miny; y <= maxy; y++)
        for (x = minx; x <= maxx; x++) {
            int a = edge(x1, y1, x2, y2, x, y), b = edge(x2, y2, x0, y0, x, y), c = edge(x0, y0, x1, y1, x, y);
            if (area < 0) { a = -a; b = -b; c = -c; }
            if (a >= 0 && b >= 0 && c >= 0) putc_clip(x, y, color);
        }
}
void gfx_Circle_NoClip(int xc, int yc, int r) {
    int x = r, y = 0, err = 1 - r;
    drawn++;
    while (x >= y) {
        put(xc + x, yc + y, color); put(xc + y, yc + x, color);
        put(xc - y, yc + x, color); put(xc - x, yc + y, color);
        put(xc - x, yc - y, color); put(xc - y, yc - x, color);
        put(xc + y, yc - x, color); put(xc + x, yc - y, color);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}
void gfx_FillCircle_NoClip(int xc, int yc, int r) {
    int x, y;
    drawn++;
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++)
            if (x * x + y * y <= r * r + r) put(xc + x, yc + y, color);
}
void gfx_FillCircle(int xc, int yc, int r) {
    int x, y;
    drawn++;
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++)
            if (x * x + y * y <= r * r + r) putc_clip(xc + x, yc + y, color);
}
void gfx_SetClipRegion(int xmin, int ymin, int xmax, int ymax) { cx0 = xmin; cy0 = ymin; cx1 = xmax; cy1 = ymax; }
void gfx_ShiftUp(int n) {
    int y;
    drawn++;
    for (y = cy0; y + n < cy1; y++)
        memmove(vram_buf + y * 320 + cx0, vram_buf + (y + n) * 320 + cx0, (size_t)(cx1 - cx0));
}

/* ---- AppVars ------------------------------------------------------------------------------ */
static const char *modeldir;
static struct { char name[9]; uint8_t *data; size_t len, pos; int write; } files[8];

static uint8_t *slurp(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    uint8_t *p;
    long n;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    p = malloc((size_t)n + 1);
    if (fread(p, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(p); return 0; }
    fclose(f);
    *len = (size_t)n;
    return p;
}

uint8_t ti_Open(const char *name, const char *mode) {
    char path[512];
    int h;
    for (h = 1; h < 8 && files[h].name[0]; h++)
        ;
    if (h == 8) return 0;
    if (!strcmp(name, "PICOM")) snprintf(path, sizeof path, "%s/meta.bin", modeldir);
    else if (!strcmp(name, "PICOC")) snprintf(path, sizeof path, "%s/classifier.bin", modeldir);
    else if (!strcmp(name, "PICOT")) snprintf(path, sizeof path, "%s/texts.bin", modeldir);
    else if (!strncmp(name, "PICOW", 5)) snprintf(path, sizeof path, "%s/w%c.bin", modeldir, name[5]);
    else snprintf(path, sizeof path, "%s/%s.var", outdir, name);
    strncpy(files[h].name, name, 8);
    files[h].pos = 0;
    files[h].write = mode[0] == 'w';
    if (files[h].write) {
        files[h].data = calloc(1, 65536);
        files[h].len = 0;
        return (uint8_t)h;
    }
    files[h].data = slurp(path, &files[h].len);
    if (!files[h].data) { files[h].name[0] = 0; return 0; }
    return (uint8_t)h;
}
int ti_Close(uint8_t h) {
    if (files[h].write) {
        char path[512];
        FILE *f;
        snprintf(path, sizeof path, "%s/%s.var", outdir, files[h].name);
        f = fopen(path, "wb");
        if (f) { fwrite(files[h].data, 1, files[h].len, f); fclose(f); }
        free(files[h].data);
    }
    /* read data stays allocated: the app keeps pointers into archived AppVars */
    files[h].name[0] = 0;
    return 1;
}
size_t ti_Read(void *p, size_t sz, size_t n, uint8_t h) {
    size_t want = sz * n, have = files[h].len - files[h].pos;
    if (want > have) want = have - have % sz;
    memcpy(p, files[h].data + files[h].pos, want);
    files[h].pos += want;
    return want / sz;
}
size_t ti_Write(const void *p, size_t sz, size_t n, uint8_t h) {
    memcpy(files[h].data + files[h].pos, p, sz * n);
    files[h].pos += sz * n;
    if (files[h].pos > files[h].len) files[h].len = files[h].pos;
    return n;
}
void *ti_GetDataPtr(uint8_t h) { return files[h].data; }

uint8_t boot_GetBatteryStatus(void) { return 3; }
uint8_t boot_BatteryCharging(void) { return 0; }

/* ---- keypad ------------------------------------------------------------------------------- */
static const struct { const char *n; uint8_t k; } names[] = {
    {"down", sk_Down}, {"left", sk_Left}, {"right", sk_Right}, {"up", sk_Up}, {"enter", sk_Enter},
    {"+", sk_Add}, {"-", sk_Sub}, {"*", sk_Mul}, {"/", sk_Div}, {"^", sk_Power}, {"clear", sk_Clear},
    {"(-)", sk_Chs}, {"3", sk_3}, {"6", sk_6}, {"9", sk_9}, {")", sk_RParen}, {"tan", sk_Tan},
    {"vars", sk_Vars}, {".", sk_DecPnt}, {"2", sk_2}, {"5", sk_5}, {"8", sk_8}, {"(", sk_LParen},
    {"cos", sk_Cos}, {"prgm", sk_Prgm}, {"stat", sk_Stat}, {"0", sk_0}, {"1", sk_1}, {"4", sk_4},
    {"7", sk_7}, {",", sk_Comma}, {"sin", sk_Sin}, {"apps", sk_Apps}, {"xt", sk_GraphVar},
    {"sto", sk_Store}, {"ln", sk_Ln}, {"log", sk_Log}, {"x2", sk_Square}, {"x-1", sk_Recip},
    {"math", sk_Math}, {"alpha", sk_Alpha}, {"graph", sk_Graph}, {"trace", sk_Trace},
    {"zoom", sk_Zoom}, {"window", sk_Window}, {"y=", sk_Yequ}, {"2nd", sk_2nd}, {"mode", sk_Mode},
    {"del", sk_Del},
};
/* letter -> key under it (green alpha letters) */
static const uint8_t alpha_key[26] = {
    sk_Math, sk_Apps, sk_Prgm, sk_Recip, sk_Sin, sk_Cos, sk_Tan, sk_Power, sk_Square, sk_Comma,
    sk_LParen, sk_RParen, sk_Div, sk_Log, sk_7, sk_8, sk_9, sk_Mul, sk_Ln, sk_4, sk_5, sk_6,
    sk_Sub, sk_Store, sk_1, sk_2,
};

static uint8_t queue[4096];
static char *shots[4096];
static int qn, qi;

static void push(uint8_t k) { shots[qn] = 0; queue[qn++] = k; }

static uint8_t key_of(const char *s) {
    size_t i;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (!strcmp(names[i].n, s)) return names[i].k;
    fprintf(stderr, "unknown key %s\n", s);
    exit(2);
}

/* typed text: letters with alpha (alpha lock off), the rest as plain keys */
static void push_text(const char *s) {
    for (; *s; s++) {
        char c = *s, one[2] = {c, 0};
        if (c == 'x') push(sk_GraphVar);
        else if (c >= 'a' && c <= 'z') { push(sk_Alpha); push(alpha_key[c - 'a']); }
        else if (c == ' ') { push(sk_Alpha); push(sk_0); }
        else if (c == '=') push(sk_Store);
        else if (c == '?') { push(sk_Alpha); push(sk_Chs); }
        else if (c == ':') { push(sk_Alpha); push(sk_DecPnt); }
        else push(key_of(one));
    }
}

static int spins;
uint8_t os_GetCSC(void) {
    /* hand out a key only while the app is waiting in a tight key loop, not to the
       stop check that runs between tokens (that one draws in between) */
    if (drawn) { drawn = 0; spins = 0; return 0; }
    if (++spins < 20) return 0;
    spins = 0;
    while (qi < qn && shots[qi]) { shot(shots[qi]); free(shots[qi]); qi++; }
    if (qi >= qn) { shot("last"); exit(0); }
    return queue[qi++];
}

int pico_main(void);

int main(int argc, char **argv) {
    int i;
    if (argc < 3) { fprintf(stderr, "usage: sim <model dir> <out dir> keys...\n"); return 2; }
    modeldir = argv[1];
    outdir = argv[2];
    for (i = 3; i < argc; i++) {
        const char *a = argv[i];
        if (a[0] == '@') { shots[qn] = _strdup(a + 1); queue[qn++] = 0; }
        else if (a[0] == '\'') push_text(a + 1);
        else push(key_of(a));
    }
    return pico_main();
}
