/* build helper (silver/build.ps1): the engine's memory layout as the Z80 compiler sees it */
#include <stdio.h>
#include <stddef.h>
#include "engine_se.c"
int se_emit(int ev, const char *text, int n, int aux) { (void)ev; (void)text; (void)n; (void)aux; return 0; }
void se_tool(const char *e, const char *p, char *o, int n) { (void)e; (void)p; (void)n; o[0] = 0; }
uint32_t se_rowq(const uint8_t *a, uint32_t addr, uint8_t n, uint8_t *prm) { (void)a; (void)addr; (void)n; (void)prm; return 0; }
uint32_t se_dot(const uint8_t *a, const uint8_t *b, uint8_t n) { (void)a; (void)b; (void)n; return 0; }
void se_read(uint32_t addr, void *dst, uint16_t n) { (void)addr; (void)dst; (void)n; }
int main(void) {
    printf("size=%u\n", (unsigned)sizeof(struct se_mem));
    printf("calc=%u\n", (unsigned)offsetof(struct se_mem, u));
    printf("qtab=%u\n", (unsigned)offsetof(struct se_mem, qtab));
    printf("vt=%u\n", (unsigned)offsetof(struct se_mem, Vt));
    printf("a8=%u\n", (unsigned)offsetof(struct se_mem, a8));
    return 0;
}
