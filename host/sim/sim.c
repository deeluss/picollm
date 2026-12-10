/* picoLLM PC simulator: runs the real app (ce/src) with the real model on a PC.
 * Drawing is the app's own ce/src/gfx.c (built with PICO_HOST); the AppVar calls
 * and the keypad are replaced by the functions below.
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

#include "gfx.h"
#include "ti/vars.h"
#include "../../ce/src/keys.h"

int sim_hour = 9, sim_min = 41;
extern int pg_drawn;   /* gfx.c counts drawing calls on the PC */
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
            uint16_t c = gfx_palette[gfx_vram[y * 320 + x]];
            uint8_t px[3];
            px[2] = (uint8_t)(((c >> 10) & 31) * 255 / 31);
            px[1] = (uint8_t)(((c >> 5) & 31) * 255 / 31);
            px[0] = (uint8_t)((c & 31) * 255 / 31);
            fwrite(px, 1, 3, f);
        }
    fclose(f);
}

/* ---- AppVars ------------------------------------------------------------------------------ */
static const char *modeldir;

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

/* os_GetAppVarData / os_CreateAppVar: model files come from the model dir,
 * everything else lives in memory for the run */
static struct { char name[9]; var_t *v; } vars[16];
static int nvars;

var_t *os_GetAppVarData(const char *name, int *archived) {
    char path[512];
    size_t len;
    uint8_t *data;
    int i;
    if (archived) *archived = 0;
    for (i = 0; i < nvars; i++)
        if (!strcmp(vars[i].name, name)) return vars[i].v;
    if (!strcmp(name, "PICOM")) snprintf(path, sizeof path, "%s/meta.bin", modeldir);
    else if (!strcmp(name, "PICOC")) snprintf(path, sizeof path, "%s/classifier.bin", modeldir);
    else if (!strcmp(name, "PICOT")) snprintf(path, sizeof path, "%s/texts.bin", modeldir);
    else if (!strncmp(name, "PICOW", 5)) snprintf(path, sizeof path, "%s/w%c.bin", modeldir, name[5]);
    else return 0;
    data = slurp(path, &len);
    if (!data || nvars == 16) return 0;
    vars[nvars].v = malloc(len + 2);
    vars[nvars].v->size = (uint16_t)len;
    memcpy(vars[nvars].v->data, data, len);
    free(data);
    strncpy(vars[nvars].name, name, 8);
    if (archived) *archived = 1;
    return vars[nvars++].v;
}

var_t *os_CreateAppVar(const char *name, uint16_t size) {
    if (nvars == 16) return 0;
    vars[nvars].v = calloc(1, size + 2u);
    vars[nvars].v->size = size;
    strncpy(vars[nvars].name, name, 8);
    return vars[nvars++].v;
}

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
    if (pg_drawn) { pg_drawn = 0; spins = 0; return 0; }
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
