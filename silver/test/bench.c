/* timing pieces of the Silver engine in z88dk-ticks: mode from port $11 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "engine_se.h"
extern uint8_t se_chunk_page[8];
extern uint16_t se_chunk_addr[8];
void se_platform_init(void);
uint8_t *se_wtmp(void);
int se_emit(int ev, const char *text, int n, int aux) { (void)ev; (void)text; (void)n; (void)aux; return 0; }
void se_tool(const char *e, const char *p, char *o, int n) { (void)e; (void)p; (void)n; o[0] = 0; }
volatile float fsink;
volatile uint32_t isink;
int main(void) {
    int i, mode;
    uint8_t prm[SE_PRM];
    for (i = 0; i < 5; i++) {
        se_chunk_page[i] = (uint8_t)(0x10 + 5 * i);
        se_chunk_addr[i] = (uint16_t)(0x4000 + 0x123 * (i + 1));
    }
    se_platform_init();
    se_init();
    mode = inp(0x11);
    outp(0x13, 1);                       /* start mark */
    if (mode == 1) for (i = 0; i < 1000; i++) isink = se_rowq(se_wtmp(), 0x1000, 96, se_wtmp() + 100);
    if (mode == 2) for (i = 0; i < 1000; i++) fsink = (float)(int32_t)(isink + i) * fsink * 1.0001f + fsink;
    if (mode == 3) for (i = 0; i < 1000; i++) isink = se_dot(se_wtmp(), se_wtmp() + 32, 16);
    if (mode == 4) for (i = 0; i < 1000; i++) { uint8_t b[10]; se_read(0x1000, se_wtmp(), 10); (void)b; }
    outp(0x13, 2);                       /* end mark */
    return 0;
}
