/* PicoLLM Silver: reading archived variables (silver/src/arch.c, flread.asm). */
#ifndef SE_FLASH_H
#define SE_FLASH_H
#include <stdint.h>

struct kargs {            /* arguments of the asm routines (kern.asm, flread.asm) */
    const uint8_t *a;
    const uint8_t *b;
    uint8_t n16, page;
    uint32_t res;
};
extern struct kargs ka;   /* one per Flash App page */
void fl_copy(void);

/* copy n bytes at offset off of archived data starting at (page, addr in $4000-$7FFF)
 * to RAM dst, which must be at $C000 or above */
void arch_read(uint8_t page, uint16_t addr, uint32_t off, void *dst, uint16_t n);
/* where an archived variable's data is: 0 ok, 1 missing, 2 in RAM (not archived) */
int arch_find(uint8_t type, const char *name, uint8_t *page, uint16_t *addr, uint16_t *size);

#define T_APPVAR 0x15
#endif
