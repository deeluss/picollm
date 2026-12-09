/* Key -> text for the problem editor (pure logic, tested on the PC). */
#ifndef PICO_INPUT_H
#define PICO_INPUT_H

#include <stdint.h>

enum { M_NORMAL, M_2ND, M_ALPHA, M_LOCK };

enum {
    K_NONE,         /* key ignored */
    K_TEXT,         /* *text holds what to insert */
    K_MODE,         /* mode changed (2nd / alpha / lock) */
    K_SYMBOLS,      /* open the symbol picker */
    K_SYMBOLS_CMP   /* open the symbol picker at the comparisons */
};

typedef struct {
    int mode;        /* what the next key types as */
    int base;        /* mode to return to after a one-shot 2nd or alpha */
    int lock_pref;   /* the Alpha lock setting */
} keystate;

/* Start of editing: letters first when the Alpha lock setting is on. */
void key_reset(keystate *ks, int lock_pref);

/* Translate one key press, updating the state. */
int key_text(uint8_t k, keystate *ks, const char **text);

#endif
