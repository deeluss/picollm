/* PC test for classify.c: one text per line -> "t1 t2 t3|stripped". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../ce/src/classify.h"
#include "../ce/src/texts.h"

int main(int argc, char **argv) {
    static char line[512], out[256];
    static uint8_t blob[32768];
    FILE *f;
    if (argc < 2 || !(f = fopen(argv[1], "rb"))) return 2;
    fread(blob, 1, sizeof blob, f);
    fclose(f);
    if (cls_init(blob)) { fprintf(stderr, "bad blob\n"); return 1; }
    {
        /* the phrase lists live in texts.bin next to the classifier */
        static char path[512];
        static uint8_t texts[65536];
        char *slash;
        strncpy(path, argv[1], sizeof path - 16);
        slash = strrchr(path, '/');
        if (!slash) slash = strrchr(path, '\\');
        strcpy(slash ? slash + 1 : path, "texts.bin");
        if (!(f = fopen(path, "rb")) || !fread(texts, 1, sizeof texts, f) || tx_init(texts)) {
            fprintf(stderr, "need %s\n", path);
            return 1;
        }
        fclose(f);
    }
    while (fgets(line, sizeof line, stdin)) {
        int t[3], p[3];
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        if ((nl = strchr(line, '\r'))) *nl = 0;
        cls_top3(line, t, p);
        cls_strip(line, out, sizeof out);
        printf("%d %d %d %d %d %d|%s\n", t[0], t[1], t[2], p[0], p[1], p[2], out);
    }
    return 0;
}
