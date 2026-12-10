/* Host test for gspec.c: "topic\tprompt\tanswer" per line -> a summary of the graph. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../ce/src/gspec.h"
#include "../ce/src/texts.h"

int main(void) {
    static char line[1024];
    static gspec g;
    static unsigned char texts[65536];
    FILE *tf = fopen("out/texts.bin", "rb");
    if (!tf || !fread(texts, 1, sizeof texts, tf) || tx_init(texts)) { fprintf(stderr, "need out/texts.bin\n"); return 1; }
    fclose(tf);
    while (fgets(line, sizeof line, stdin)) {
        char *a = strchr(line, '\t'), *b, *nl;
        float x0, x1, y0, y1, r[8], xe;
        int i, nr;
        char t1[24], t2[24], t3[24], t4[24];
        if (!a) continue;
        *a++ = 0;
        b = strchr(a, '\t');
        if (b) *b++ = 0;
        else b = "";
        if ((nl = strchr(b, '\n'))) *nl = 0;
        if ((nl = strchr(b, '\r'))) *nl = 0;
        if (!g_build(&g, atoi(line), a, b)) {
            printf("no graph\n");
            continue;
        }
        g_window(&g, &x0, &x1, &y0, &y1);
        g_fmt(x0, t1); g_fmt(x1, t2); g_fmt(y0, t3); g_fmt(y1, t4);
        printf("kind=%d win x[%s,%s] y[%s,%s]", g.kind, t1, t2, t3, t4);
        for (i = 0; i < g.ncurve; i++) {
            float v = g_curve(&g, i, 1.0f);
            g_fmt(v, t1);
            printf(" | c%d '%s'%s f(1)=%s", i, g.cexp[i], g.implicit[i] ? " (impl)" : "", t1);
        }
        nr = g_roots(&g, x0, x1, r, 8);
        if (nr) {
            printf(" | roots");
            for (i = 0; i < nr; i++) { g_fmt(r[i], t1); printf(" %s", t1); }
        }
        if (g.mark_extremum && g_extremum(&g, x0, x1, &xe)) { g_fmt(xe, t1); printf(" | vertex x=%s", t1); }
        if (g.npts) {
            printf(" | pts");
            for (i = 0; i < g.npts && i < 4; i++) {
                g_fmt(g.px[i], t1); g_fmt(g.py[i], t2);
                printf(" (%s,%s)%s", t1, t2, g.popen[i] ? "o" : "");
            }
        }
        if (g.nseg) printf(" | %d segs", g.nseg);
        if (g.shade) { g_fmt(g.sa, t1); g_fmt(g.sb, t2); printf(" | shade %s..%s", t1, t2); }
        if (g.ineq_rel) printf(" | ineq");
        if (g.kind == 1) { g_fmt(g.angle, t1); printf(" | angle %s", t1); }
        if (g.kind == 2) printf(" | %d values", g.nvals);
        if (g.info[0]) printf(" | info '%s'", g.info);
        printf("\n");
    }
    return 0;
}
