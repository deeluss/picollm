/* Text that lives in the PICOT AppVar (see ce/texts/texts_src.c). */
#include <stdint.h>
#include <string.h>

#include "texts.h"

static const unsigned char *base;

int tx_init(const unsigned char *p) {
    if (!p || memcmp(p, "PTXT", 4) || (p[4] | p[5] << 8) != TX_COUNT) return -1;
    base = p;
    return 0;
}

const char *tx(int i) {
    const unsigned char *o = base + 6 + 2 * i;
    return (const char *)base + (o[0] | o[1] << 8);
}

void tx_fill(const char **dst, int first, int n) {
    int i;
    for (i = 0; i < n; i++) {
        const char *s = tx(first + i);
        dst[i] = *s ? s : 0;
    }
}
