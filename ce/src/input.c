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
        if (k == sk_0) *text = " ";
        if (k == sk_DecPnt) *text = ":";
        if (k == sk_Chs) *text = "?";
        if (k == sk_3) *text = "\x81";   /* theta */
        if (ks->mode == M_ALPHA && *text) ks->mode = ks->base;
        return *text ? K_TEXT : K_NONE;
    }
    if (ks->mode == M_2ND) {
        ks->mode = ks->base;
        switch (k) {
            case sk_Square: *text = "\x83("; break;
            case sk_Power: *text = "\x80"; break;
            case sk_Sin: *text = "asin("; break;
            case sk_Cos: *text = "acos("; break;
            case sk_Tan: *text = "atan("; break;
            case sk_Ln: *text = "e^("; break;
            case sk_Log: *text = "10^("; break;
            case sk_Div: *text = "e"; break;
            case sk_Apps: *text = "\x84"; break;
            case sk_Math: return K_SYMBOLS_CMP;
        }
        return *text ? K_TEXT : K_NONE;
    }
    switch (k) {
        case sk_0: *text = "0"; break;
        case sk_1: *text = "1"; break;
        case sk_2: *text = "2"; break;
        case sk_3: *text = "3"; break;
        case sk_4: *text = "4"; break;
        case sk_5: *text = "5"; break;
        case sk_6: *text = "6"; break;
        case sk_7: *text = "7"; break;
        case sk_8: *text = "8"; break;
        case sk_9: *text = "9"; break;
        case sk_DecPnt: *text = "."; break;
        case sk_Chs: case sk_Sub: *text = "-"; break;
        case sk_Add: *text = "+"; break;
        case sk_Mul: *text = "*"; break;
        case sk_Div: *text = "/"; break;
        case sk_Power: *text = "^"; break;
        case sk_Square: *text = "^2"; break;
        case sk_LParen: *text = "("; break;
        case sk_RParen: *text = ")"; break;
        case sk_Comma: *text = ","; break;
        case sk_GraphVar: *text = "x"; break;
        case sk_Store: *text = "="; break;
        case sk_Recip: *text = "!"; break;
        case sk_Sin: *text = "sin("; break;
        case sk_Cos: *text = "cos("; break;
        case sk_Tan: *text = "tan("; break;
        case sk_Log: *text = "log("; break;
        case sk_Ln: *text = "ln("; break;
        case sk_Math: return K_SYMBOLS;
    }
    return *text ? K_TEXT : K_NONE;
}
