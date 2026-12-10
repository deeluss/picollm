/* Key -> text for the problem editor.  Mirrors the TI-84 Plus CE keyboard:
 * alpha letters are printed above the keys (A on math, B on apps ... Z on 2).
 *
 * Alpha lock setting OFF (TI behavior): alpha = one letter, 2nd alpha = lock,
 *   alpha again leaves the lock.
 * Alpha lock setting ON: typing starts in letters, and alpha simply switches
 *   between letters (ABC) and numbers (123) and stays there. */
#include "input.h"
#include "charset.h"
#include "keys.h"

static const uint8_t alpha_keys[26] = {
    sk_Math, sk_Apps, sk_Prgm, sk_Recip, sk_Sin, sk_Cos, sk_Tan, sk_Power, sk_Square,
    sk_Comma, sk_LParen, sk_RParen, sk_Div, sk_Log, sk_7, sk_8, sk_9, sk_Mul, sk_Ln,
    sk_4, sk_5, sk_6, sk_Sub, sk_Store, sk_1, sk_2};

static const char *const letters[26] = {
    "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m",
    "n", "o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z"};

void key_reset(keystate *ks, int lock_pref) {
    ks->lock_pref = lock_pref;
    ks->base = lock_pref ? M_LOCK : M_NORMAL;
    ks->mode = ks->base;
}

typedef struct {
    uint8_t key;
    const char *text;
} kt_t;

/* 2nd + key */
static const kt_t second[] = {
    {sk_Square, "\x83("}, {sk_Power, "\x80"}, {sk_Sin, "asin("}, {sk_Cos, "acos("}, {sk_Tan, "atan("},
    {sk_Ln, "e^("}, {sk_Log, "10^("}, {sk_Div, "e"}, {sk_Apps, "\x84"}, {0, 0}};

/* plain keys (math opens the symbol picker instead) */
static const kt_t plain[] = {
    {sk_0, "0"}, {sk_1, "1"}, {sk_2, "2"}, {sk_3, "3"}, {sk_4, "4"}, {sk_5, "5"}, {sk_6, "6"}, {sk_7, "7"},
    {sk_8, "8"}, {sk_9, "9"}, {sk_DecPnt, "."}, {sk_Chs, "-"}, {sk_Sub, "-"}, {sk_Add, "+"}, {sk_Mul, "*"},
    {sk_Div, "/"}, {sk_Power, "^"}, {sk_Square, "^2"}, {sk_LParen, "("}, {sk_RParen, ")"}, {sk_Comma, ","},
    {sk_GraphVar, "x"}, {sk_Store, "="}, {sk_Recip, "!"}, {sk_Sin, "sin("}, {sk_Cos, "cos("},
    {sk_Tan, "tan("}, {sk_Log, "log("}, {sk_Ln, "ln("}, {0, 0}};

/* alpha + key, besides the letters */
static const kt_t alpha_extra[] = {{sk_0, " "}, {sk_DecPnt, ":"}, {sk_Chs, "?"}, {sk_3, "\x81"}, {0, 0}};

static const char *find(const kt_t *t, uint8_t k) {
    for (; t->key; t++)
        if (t->key == k) return t->text;
    return 0;
}

int key_text(uint8_t k, keystate *ks, const char **text) {
    int i;
    *text = 0;
    if (k == sk_2nd) {
        ks->mode = ks->mode == M_2ND ? ks->base : M_2ND;
        return K_MODE;
    }
    if (k == sk_Alpha) {
        if (ks->mode == M_2ND) {
            ks->base = ks->mode = M_LOCK;                       /* 2nd alpha: lock */
        } else if (ks->lock_pref) {
            ks->base = ks->mode = ks->mode == M_LOCK ? M_NORMAL : M_LOCK;   /* ABC <-> 123 */
        } else if (ks->mode == M_LOCK || ks->mode == M_ALPHA) {
            ks->base = ks->mode = M_NORMAL;
        } else {
            ks->mode = M_ALPHA;                                 /* one letter */
        }
        return K_MODE;
    }
    if (ks->mode == M_ALPHA || ks->mode == M_LOCK) {
        for (i = 0; i < 26; i++)
            if (k == alpha_keys[i]) *text = letters[i];
        if (!*text) *text = find(alpha_extra, k);
        if (ks->mode == M_ALPHA && *text) ks->mode = ks->base;
        return *text ? K_TEXT : K_NONE;
    }
    if (ks->mode == M_2ND) {
        ks->mode = ks->base;
        if (k == sk_Math) return K_SYMBOLS_CMP;
        *text = find(second, k);
        return *text ? K_TEXT : K_NONE;
    }
    if (k == sk_Math) return K_SYMBOLS;
    *text = find(plain, k);
    return *text ? K_TEXT : K_NONE;
}
