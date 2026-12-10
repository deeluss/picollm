/* indices into the MISC texts (same order as T_misc in ce/texts/texts_src.c) */
#ifndef PICO_MISC_H
#define PICO_MISC_H
#include "texts.h"
#define M_SOLVE_SOMETHING tx(TX_MISC + 0)
#define M_TYPE_LETTERS tx(TX_MISC + 1)
#define M_WILL_GUESS tx(TX_MISC + 2)
#define M_HINT_STEPS tx(TX_MISC + 3)
#define M_HINT_GRAPH tx(TX_MISC + 4)
#define M_READING tx(TX_MISC + 5)
#define M_WORD_PROBLEM tx(TX_MISC + 6)
#define M_TAGLINE tx(TX_MISC + 7)
#define M_BOTTOM_OF_SCREEN tx(TX_MISC + 8)
#define M_USE_ARROWS tx(TX_MISC + 9)
#define M_LETTERS_SUB tx(TX_MISC + 10)
#define M_TYPE_YOUR_WAY tx(TX_MISC + 11)
#define M_ALPHA_LOCK_TIP tx(TX_MISC + 12)
#define M_WHAT_KEY tx(TX_MISC + 13)
#define M_AFTER_ANSWER tx(TX_MISC + 14)
#define M_CHECK_FAILED tx(TX_MISC + 15)
#define M_NO_TEST tx(TX_MISC + 16)
#define M_NEXT_ANSWER tx(TX_MISC + 17)
void ui_lines(int first, int n, int x, int y, int dy, unsigned char color);
#endif
