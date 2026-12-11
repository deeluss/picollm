/* PicoLLM Silver: reading the archived model on the Z80 (TI-84 Plus Silver Edition).
 *
 * The model AppVars PSIL0.. stay in archive.  Flash is read by mapping its page at
 * $8000-$BFFF (memory bank B, port 7) with interrupts off: kern.asm does the mapping,
 * the copies and the dot products.  se_chunk_page/se_chunk_addr say where each AppVar's
 * data starts (page, and address as seen at $4000-$7FFF), filled in by the app from the
 * OS's symbol table (or by the simulator test).                                         */
#include <stdint.h>
#include <string.h>

#include "engine_se.h"

#include "flash.h"

struct kargs ka;

void kq_add(void);
void kq_sub(void);
void kq_add_flash(void);

uint8_t se_chunk_page[8];
uint16_t se_chunk_addr[8];

uint8_t *se_qtab(void);
uint8_t *se_wtmp(void);

/* page and $8000-$BFFF address of a model stream address */
static uint16_t locate(uint32_t addr, uint8_t *page) {
    uint8_t c = (uint8_t)(addr >> 16);
    uint32_t lin = (uint32_t)(se_chunk_addr[c] - 0x4000u) + (uint16_t)addr;
    *page = (uint8_t)(se_chunk_page[c] + (uint8_t)(lin >> 14));
    return (uint16_t)(0x8000u + ((uint16_t)lin & 0x3FFFu));
}

/* dst must be at $C000 or above */
void se_read(uint32_t addr, void *dst, uint16_t n) {
    uint8_t page;
    uint16_t p = locate(addr, &page);
    uint8_t *d = (uint8_t *)dst;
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

uint32_t se_rowq(const uint8_t *a, uint32_t addr, uint8_t n, uint8_t *prm) {
    uint8_t page;
    uint16_t p;
    se_read(addr, prm, SE_PRM);
    p = locate(addr + SE_PRM, &page);
    if ((uint32_t)p + n <= 0xC000u) {
        ka.a = a;
        ka.b = (const uint8_t *)p;
        ka.n16 = n >> 4;
        ka.page = page;
        kq_add_flash();
    } else {                      /* the row crosses into the next page */
        uint8_t *w = se_wtmp();
        se_read(addr + SE_PRM, w, n);
        ka.a = a;
        ka.b = w;
        ka.n16 = n >> 4;
        kq_add();
    }
    return ka.res;
}

uint32_t se_dot(const uint8_t *a, const uint8_t *b, uint8_t n) {
    uint32_t s;
    ka.a = a;
    ka.b = b;
    ka.n16 = n >> 4;
    kq_add();
    s = ka.res;
    ka.a = a;
    ka.b = b;
    ka.n16 = n >> 4;
    kq_sub();
    return s - ka.res;
}

/* the quarter-square table at $C000: low bytes, then high bytes at $C200 */
void se_platform_init(void) {
    uint8_t *t = se_qtab();
    uint16_t s;
    for (s = 0; s < 512; s++) {
        uint16_t q = (uint16_t)(((uint32_t)s * s) >> 2);
        t[s] = (uint8_t)q;
        t[512 + s] = (uint8_t)(q >> 8);
    }
}

/* find the model AppVars PSIL0..PSIL4 in archive: 0 ok, else -(10 * reason + chunk)
 * with reason 1 missing, 2 not archived */
int se_find_model(void) {
    char name[6] = "PSIL0";
    int i;
    for (i = 0; i < 5; i++) {
        uint8_t page;
        uint16_t addr, size;
        int r;
        name[4] = (char)('0' + i);
        r = arch_find(T_APPVAR, name, &page, &addr, &size);
        if (r) return -(10 * r + i);
        se_chunk_page[i] = page;
        se_chunk_addr[i] = addr;
    }
    return 0;
}
