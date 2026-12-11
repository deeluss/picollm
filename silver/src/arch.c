/* PicoLLM Silver: finding and reading archived variables. */
#include <string.h>
#include "flash.h"

int os_find(const uint8_t *op1, uint16_t *res);

void arch_read(uint8_t page, uint16_t addr, uint32_t off, void *dst, uint16_t n) {
    uint32_t lin = (uint32_t)(addr - 0x4000u) + off;
    uint8_t *d = (uint8_t *)dst;
    uint16_t p;
    page = (uint8_t)(page + (uint8_t)(lin >> 14));
    p = (uint16_t)(0x8000u + ((uint16_t)lin & 0x3FFFu));
    while (n) {
        uint16_t room = (uint16_t)(0xC000u - p), k = n < room ? n : room;
        ka.a = d;
        ka.b = (const uint8_t *)p;
        ka.page = page;
        ka.res = k;
        fl_copy();
        d += k;
        n -= k;
        page++;
        p = 0x8000u;
    }
}

/* An archived entry: flag, size (2), type, type2, version, address (2), page, name
 * length, name, then the data (its own 2-byte size first). */
int arch_find(uint8_t type, const char *name, uint8_t *page, uint16_t *addr, uint16_t *size) {
    uint8_t op1[9], b[2];
    uint16_t res[2];
    uint32_t off;
    memset(op1, 0, sizeof op1);
    op1[0] = type;
    strncpy((char *)op1 + 1, name, 8);
    if (!os_find(op1, res)) return 1;
    if (!res[0]) return 2;
    arch_read((uint8_t)res[0], res[1], 9, b, 1);
    off = 10u + b[0];
    arch_read((uint8_t)res[0], res[1], off, b, 2);
    off += 2;
    {
        uint32_t lin = (uint32_t)(res[1] - 0x4000u) + off;
        *page = (uint8_t)(res[0] + (uint8_t)(lin >> 14));
        *addr = (uint16_t)(0x4000u + ((uint16_t)lin & 0x3FFFu));
    }
    *size = (uint16_t)(b[0] | (b[1] << 8));
    return 0;
}
