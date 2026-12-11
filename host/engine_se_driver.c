/* Host driver for the PicoLLM Silver engine (silver/src/engine_se.c).
 * usage: engine_se_driver <dir with psil0.bin ..>
 * stdin/stdout as engine_driver.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../silver/src/engine_se.h"
#include "../ce/src/calc.h"

#ifdef SE_DEBUG
void se_debug(const char *tag, int l, float v) { fprintf(stderr, "%s%d=%f\n", tag, l, v); }
#endif
static char outbuf[8192];
static int olen, in_expr;
static uint8_t *chunk[8];

static void put(const char *s, int n) {
    if (olen + n < (int)sizeof outbuf - 1) {
        memcpy(outbuf + olen, s, (size_t)n);
        olen += n;
    }
}

int se_emit(int ev, const char *text, int n, int aux) {
    (void)aux;
    switch (ev) {
        case EV_TEXT: put(text, n); break;
        case EV_EXPR:
            if (!in_expr) { put("\xAB", 1); in_expr = 1; }
            put(text, n);
            break;
        case EV_RESULT:
            if (!in_expr) put("\xAB", 1);
            put("\xBB", 1);
            put(text, n);
            in_expr = 0;
            break;
    }
    return 0;
}

void se_read(uint32_t addr, void *dst, uint16_t n) {
    memcpy(dst, chunk[addr >> 16] + (addr & 0xFFFF), n);
}

uint32_t se_rowq(const uint8_t *a, uint32_t addr, uint8_t n, uint8_t *prm) {
    const uint8_t *w = chunk[addr >> 16] + (addr & 0xFFFF);
    uint32_t s = 0;
    int i;
    memcpy(prm, w, SE_PRM);
    w += SE_PRM;
    for (i = 0; i < n; i++) {
        uint32_t t = (uint32_t)a[i] + w[i];
        s += t * t / 4;
    }
    return s;
}

uint32_t se_dot(const uint8_t *a, const uint8_t *b, uint8_t n) {
    uint32_t s = 0;
    int i;
    for (i = 0; i < n; i++) s += (uint32_t)a[i] * b[i];
    return s;
}

void se_tool(const char *expr, const char *prompt, char *out, int outsz) {
    calc_eval(expr, prompt, out, outsz);
    if (getenv("SE_TOOLLOG")) {
        FILE *f = fopen(getenv("SE_TOOLLOG"), "ab");
        if (f) { fprintf(f, "%s\t%s\n", expr, out); fclose(f); }
    }
}

static uint8_t *load(const char *path) {
    FILE *f = fopen(path, "rb");
    long sz;
    uint8_t *p;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    p = calloc(1, 65536);
    fread(p, 1, (size_t)sz, f);
    fclose(f);
    return p;
}

int main(int argc, char **argv) {
    static char line[4096];
    int i;
    if (argc < 2) return 2;
    for (i = 0; i < 8; i++) {
        char nm[1024];
        snprintf(nm, sizeof nm, "%s/psil%d.bin", argv[1], i);
        chunk[i] = load(nm);
    }
    if (se_init()) { fprintf(stderr, "bad model\n"); return 1; }
    while (fgets(line, sizeof line, stdin)) {
        char *tab = strchr(line, '\t'), *nl;
        int k;
        if (!tab) continue;
        nl = strchr(tab, '\n');
        if (nl) *nl = 0;
        nl = strchr(tab, '\r');
        if (nl) *nl = 0;
        *tab = 0;
        olen = 0;
        in_expr = 0;
        se_generate((uint8_t)atoi(line), tab + 1);
        for (k = 0; k < olen; k++)
            if (outbuf[k] == '\n') outbuf[k] = 0x1F;
        fwrite(outbuf, 1, (size_t)olen, stdout);
        fputc('\n', stdout);
        fflush(stdout);
    }
    return 0;
}
