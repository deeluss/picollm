/* timing the Silver engine's own steps (statics reached by including the source) */
#include <stdlib.h>
#include "engine_se.c"
extern uint8_t se_chunk_page[8];
extern uint16_t se_chunk_addr[8];
void se_platform_init(void);
int se_emit(int ev, const char *text, int n, int aux) { (void)ev; (void)text; (void)n; (void)aux; return 0; }
void se_tool(const char *e, const char *p, char *o, int n) { (void)e; (void)p; (void)n; o[0] = 0; }
int main(void) {
    int i, mode;
    acc_t asum;
    for (i = 0; i < 5; i++) {
        se_chunk_page[i] = (uint8_t)(0x10 + 5 * i);
        se_chunk_addr[i] = (uint16_t)(0x4000 + 0x123 * (i + 1));
    }
    se_platform_init();
    se_init();
    for (i = 0; i < D; i++) M.x[i] = (float)(i % 13) - 6.0f;
    for (i = 0; i < FF; i++) M.buf[i] = (float)(i % 11) - 3.0f;
    mode = inp(0x11);
    outp(0x13, 1);
    if (mode == 1) for (i = 0; i < 10; i++) norm_quant(0, &asum);            /* 10 norms */
    if (mode == 2) for (i = 0; i < 10; i++) quant_s(M.buf, FF, M.a8, &asum);  /* 10 x 192 */
    if (mode == 3) matvec(MAT(M_UP, 0), FF, D, asum, 0, 0.01f, M.buf, 0);     /* 192 rows */
    if (mode == 4) for (i = 0; i < 40; i++) forward((uint8_t)(40 + i), i, 0); /* 40 tokens, no logits */
    if (mode == 5) forward(50, 0, 1);                                         /* one with logits */
    outp(0x13, 2);
    return 0;
}
