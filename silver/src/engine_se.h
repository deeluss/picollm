/* PicoLLM Silver inference engine: the small model on the TI-84 Plus Silver Edition (Z80).
 * Also builds on a PC (host/engine_se_driver.c) to check it against the reference. */
#ifndef SE_ENGINE_H
#define SE_ENGINE_H

#include <stdint.h>

#define SE_D      96
#define SE_LAYERS 3
#define SE_HEADS  6
#define SE_HD     16
#define SE_FF     192
#define SE_VOCAB  256
#define SE_CHUNK  60000UL     /* bytes per model AppVar (export_se.py CHUNK) */
#ifndef SE_CTX
#define SE_CTX    160          /* tokens of context the cache holds (97.8% of solutions fit) */
#endif
#define SE_NTOPIC 27

#define TOK_EOS    1
#define TOK_SEP    2
#define TOK_CALL   3
#define TOK_RET    4
#define TOK_TOPIC0 5

enum {
    EV_PREFILL,   /* n = prompt tokens processed so far, of total in aux */
    EV_TEXT,      /* text the model wrote */
    EV_EXPR,      /* text inside a tool call */
    EV_RESULT,    /* the calculator's result for the call */
    EV_DONE
};

/* ---- supplied by the platform (se_host.c on a PC, the app on the calculator) ---- */
/* copy n bytes of the model stream at addr ((chunk << 16) | offset) to dst */
void se_read(uint32_t addr, void *dst, uint16_t n);
#define SE_PRM 10   /* row parameters: scale (float), rowsum (u16), sum of squares (u32) */
/* prm <- the row's SE_PRM parameter bytes at addr; returns sum q[a[i] + w[i]] over the n
 * weight bytes that follow them, q[s] = s*s/4 rounded down (n a multiple of 16) */
uint32_t se_rowq(const uint8_t *a, uint32_t addr, uint8_t n, uint8_t *prm);
/* sum a[i] * b[i], n a multiple of 16 (both in RAM) */
uint32_t se_dot(const uint8_t *a, const uint8_t *b, uint8_t n);
/* evaluate a tool call */
void se_tool(const char *expr, const char *prompt, char *out, int outsz);
/* report progress / text; return nonzero to stop */
int se_emit(int ev, const char *text, int n, int aux);

/* ---- the engine ---- */
int se_init(void);                                  /* 0 ok, < 0 bad model */
int se_generate(uint8_t topic, const char *prompt); /* tokens generated */
const char *se_token_text(uint8_t tok, uint8_t *len);
int se_char_ok(uint8_t c);
int se_pos(void);

#endif
