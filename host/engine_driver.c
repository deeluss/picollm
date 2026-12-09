/* Host driver for the real C engine.
 * usage: engine_driver <dir with meta.bin, w0..w7.bin>
 * stdin: "topic\tprompt\n" lines (PicoLLM charset).
 * stdout: one line per problem: the solution with «expr»result markup,
 *         newlines written as 0x1F. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../ce/src/engine.h"

static char outbuf[8192];
static int olen, in_expr;

static void put(const char *s, int n) {
    if (olen + n < (int)sizeof outbuf - 1) {
        memcpy(outbuf + olen, s, (size_t)n);
        olen += n;
    }
}

static int emit(int ev, const char *text, int n, int aux) {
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

static uint8_t *load(const char *dir, const char *name) {
    char path[1024];
    FILE *f;
    long sz;
    uint8_t *p;
    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "cannot open %s\n", path); exit(1); }
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    p = malloc((size_t)sz + 64);
    fread(p, 1, (size_t)sz, f);
    fclose(f);
    return p;
}

int main(int argc, char **argv) {
    static char line[4096];
    static uint8_t kv[PICO_KV_BYTES];
    const uint8_t *chunks[PICO_NCHUNK];
    uint8_t *meta;
    int i;
    if (argc < 2) return 2;
    meta = load(argv[1], "meta.bin");
    for (i = 0; i < PICO_NCHUNK; i++) {
        char nm[16];
        snprintf(nm, sizeof nm, "w%d.bin", i);
        chunks[i] = load(argv[1], nm);
    }
    if (pico_init(meta, chunks, kv)) { fprintf(stderr, "bad model\n"); return 1; }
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
        pico_generate((uint8_t)atoi(line), tab + 1, emit);
        for (k = 0; k < olen; k++)
            if (outbuf[k] == '\n') outbuf[k] = 0x1F;
        fwrite(outbuf, 1, (size_t)olen, stdout);
        fputc('\n', stdout);
        fflush(stdout);
    }
    return 0;
}
