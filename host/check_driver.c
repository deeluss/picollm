/* PC driver for ce/src/check.c: lines "topic<TAB>prompt<TAB>answer" in,
 * lines "code<TAB>how" out (0 skipped, 1 ok, 2 wrong). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../ce/src/check.h"
#include "../ce/src/texts.h"

int main(void) {
    static char line[1024];
    char how[64];
    static unsigned char texts[65536];
    FILE *tf = fopen("out/texts.bin", "rb");
    if (!tf || !fread(texts, 1, sizeof texts, tf) || tx_init(texts)) { fprintf(stderr, "need out/texts.bin\n"); return 1; }
    fclose(tf);
    while (fgets(line, sizeof line, stdin)) {
        char *a = strchr(line, '\t'), *b;
        size_t n;
        if (!a) continue;
        *a++ = 0;
        b = strchr(a, '\t');
        if (!b) continue;
        *b++ = 0;
        n = strlen(b);
        while (n && (b[n - 1] == '\n' || b[n - 1] == '\r')) b[--n] = 0;
        printf("%d\t%s\n", chk_answer(atoi(line), a, b, how), how);
    }
    return 0;
}
