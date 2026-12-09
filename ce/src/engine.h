/* PicoLLM inference engine: int8 transformer on the eZ80 (also builds on a PC). */
#ifndef PICO_ENGINE_H
#define PICO_ENGINE_H

#include <stdint.h>

#define PICO_D      128
#define PICO_LAYERS 4
#define PICO_HEADS  4
#define PICO_HD     32
#define PICO_FF     256
#define PICO_CTX    256
#define PICO_VOCAB  256
#define PICO_CHUNK  64512UL     /* bytes of weights per AppVar */
#define PICO_NCHUNK 8
#define PICO_NTOPIC 27

#define TOK_EOS    1
#define TOK_SEP    2
#define TOK_CALL   3
#define TOK_RET    4
#define TOK_TOPIC0 5

/* bytes of scratch memory pico_init needs for the attention cache */
#define PICO_KV_BYTES (PICO_LAYERS * PICO_CTX * PICO_HD * 2 + PICO_LAYERS * PICO_CTX * 2)

enum {
    EV_PREFILL,   /* n = prompt tokens processed so far, of total in aux */
    EV_TEXT,      /* text the model wrote */
    EV_EXPR,      /* text inside a tool call («...») */
    EV_RESULT,    /* the calculator's result for the call */
    EV_DONE
};

/* Return nonzero from the callback to stop generation. */
typedef int (*pico_emit_fn)(int ev, const char *text, int n, int aux);

/* meta: PICOM AppVar data; chunks: PICOW0..7 data; kv: PICO_KV_BYTES of RAM.
 * Returns 0 on success, or a negative error code. */
int pico_init(const uint8_t *meta, const uint8_t *const *chunks, uint8_t *kv);

/* Solve: topic index 0..26, prompt in the PicoLLM charset. Returns tokens generated. */
int pico_generate(uint8_t topic, const char *prompt, pico_emit_fn emit);

/* text of a token (not NUL terminated) */
const char *pico_token_text(uint8_t tok, uint8_t *len);

/* 1 if this character can be used in a prompt */
int pico_char_ok(uint8_t c);

/* tokens of context used so far (of PICO_CTX) */
int pico_pos(void);

#endif
