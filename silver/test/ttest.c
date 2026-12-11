/* PicoLLM Silver engine in z88dk-ticks with silver/test/ti_flash.lua (the TI's flash
 * banking and the model AppVars in "archive").  Prints one solution in the host
 * driver's format.  Tool calls go to the Lua side, which answers from a list recorded
 * from the PC engine and reports any call that differs. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "engine_se.h"

extern uint8_t se_chunk_page[8];
extern uint16_t se_chunk_addr[8];
void se_platform_init(void);

static int in_expr;

#ifdef SE_DEBUG
static void hex8(uint8_t v) {
    putchar("0123456789abcdef"[v >> 4]);
    putchar("0123456789abcdef"[v & 15]);
}
void se_debug(const char *tag, int l, float v) {
    uint8_t b[4];
    memcpy(b, &v, 4);
    while (*tag) putchar(*tag++);
    putchar('0' + l);
    putchar('=');
    hex8(b[3]); hex8(b[2]); hex8(b[1]); hex8(b[0]);
    putchar('\n');
}
#endif

int se_emit(int ev, const char *text, int n, int aux) {
    int i;
    (void)aux;
    switch (ev) {
        case EV_TEXT:
            for (i = 0; i < n; i++) putchar(text[i] == '\n' ? 0x1F : text[i]);
            break;
        case EV_EXPR:
            if (!in_expr) { putchar(0xAB); in_expr = 1; }
            for (i = 0; i < n; i++) putchar(text[i]);
            break;
        case EV_RESULT:
            if (!in_expr) putchar(0xAB);
            putchar(0xBB);
            for (i = 0; i < n; i++) putchar(text[i]);
            in_expr = 0;
            break;
    }
    return 0;
}

void se_tool(const char *expr, const char *prompt, char *out, int outsz) {
    int i = 0;
    (void)prompt;
    while (*expr) outp(0x12, (uint8_t)*expr++);
    outp(0x12, 0);
    for (;;) {
        uint8_t c = inp(0x10);
        if (!c) break;
        if (i < outsz - 1) out[i++] = (char)c;
    }
    out[i] = 0;
}

static char prompt[200];

int main(void) {
    int i, n = 0, topic;
    uint8_t c;
    for (i = 0; i < 5; i++) {
        se_chunk_page[i] = (uint8_t)(0x10 + 5 * i);
        se_chunk_addr[i] = (uint16_t)(0x4000 + 0x123 * (i + 1));
    }
    topic = inp(0x11);                 /* the problem comes from the Lua side too */
    while ((c = inp(0x11)) != 0 && n < (int)sizeof prompt - 1) prompt[n++] = (char)c;
    prompt[n] = 0;
    se_platform_init();
    if (se_init()) { puts("bad model"); return 1; }
#ifdef SE_TOKTEST
    {
        int t;
        for (t = 30; t < 60; t++) {
            uint8_t len, k;
            const char *s = se_token_text((uint8_t)t, &len);
            putchar('[');
            for (k = 0; k < len; k++) putchar(s[k]);
            putchar(']');
        }
        putchar('\n');
        {
            uint8_t sp_lo, sp_hi;
            uint16_t v = (uint16_t)&sp_lo;
            (void)sp_hi;
            putchar("0123456789abcdef"[v >> 12]); putchar("0123456789abcdef"[(v >> 8) & 15]);
            putchar("0123456789abcdef"[(v >> 4) & 15]); putchar("0123456789abcdef"[v & 15]);
            putchar('\n');
        }
        return 0;
    }
#endif
    se_generate((uint8_t)topic, prompt);
    putchar('\n');
    return 0;
}
