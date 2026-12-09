/* PC test for input.c: simulated key presses -> typed text. */
#include <stdio.h>
#include <string.h>

#include "../ce/src/input.h"
#include "../ce/src/keys.h"

static int fails;

static void expect(const char *name, const uint8_t *keys, int n, int lock_pref, const char *want) {
    char out[256];
    keystate ks;
    int i;
    key_reset(&ks, lock_pref);
    out[0] = 0;
    for (i = 0; i < n; i++) {
        const char *t;
        int r = key_text(keys[i], &ks, &t);
        if (r == K_TEXT) strcat(out, t);
        if (r == K_SYMBOLS) strcat(out, "[SYM]");
        if (r == K_SYMBOLS_CMP) strcat(out, "[CMP]");
    }
    if (strcmp(out, want)) {
        printf("FAIL %-34s got '%s' want '%s'\n", name, out, want);
        fails++;
    } else {
        printf("ok   %-34s '%s'\n", name, out);
    }
}

int main(void) {
    static const uint8_t letters[26] = {
        sk_Math, sk_Apps, sk_Prgm, sk_Recip, sk_Sin, sk_Cos, sk_Tan, sk_Power, sk_Square,
        sk_Comma, sk_LParen, sk_RParen, sk_Div, sk_Log, sk_7, sk_8, sk_9, sk_Mul, sk_Ln,
        sk_4, sk_5, sk_6, sk_Sub, sk_Store, sk_1, sk_2};
    uint8_t seq[64];
    int i, n;

    /* --- setting OFF: TI behavior --- */
    for (n = 0, i = 0; i < 26; i++) { seq[n++] = sk_Alpha; seq[n++] = letters[i]; }
    expect("off: alpha+key for a..z", seq, n, 0, "abcdefghijklmnopqrstuvwxyz");
    { uint8_t k[] = {sk_Alpha, sk_Math, sk_Math}; expect("off: a then math = symbols", k, 3, 0, "a[SYM]"); }
    { uint8_t k[] = {sk_2nd, sk_Alpha, sk_Math, sk_Prgm, sk_0, sk_7, sk_Alpha, sk_7};
      expect("off: 2nd alpha lock, alpha leaves", k, 8, 0, "ac o7"); }
    { uint8_t k[] = {sk_3, sk_GraphVar, sk_Sub, sk_7, sk_Store, sk_1, sk_1};
      expect("off: 3x-7=11", k, 7, 0, "3x-7=11"); }
    { uint8_t k[] = {sk_2nd, sk_Square, sk_2nd, sk_Power, sk_2nd, sk_Math};
      expect("off: 2nd functions", k, 6, 0, "\x83(\x80[CMP]"); }

    /* --- setting ON: letters first, alpha toggles ABC <-> 123 and stays --- */
    for (n = 0, i = 0; i < 26; i++) seq[n++] = letters[i];
    expect("on: a..z with no alpha presses", seq, n, 1, "abcdefghijklmnopqrstuvwxyz");
    { uint8_t k[] = {sk_Prgm, sk_Math, sk_Tan, sk_Alpha, sk_7, sk_8, sk_Alpha, sk_7};
      expect("on: 'cag' alpha '78' alpha 'o'", k, 8, 1, "cag78o"); }
    { uint8_t k[] = {sk_Recip, sk_Cos, sk_0, sk_Alpha, sk_1, sk_0, sk_Alpha, sk_Math};
      expect("on: 'df ' then 10 then 'a'", k, 8, 1, "df 10a"); }
    { uint8_t k[] = {sk_2nd, sk_Power, sk_Math};
      expect("on: 2nd pi, back to letters", k, 3, 1, "\x80" "a"); }
    { uint8_t k[] = {sk_Alpha, sk_2nd, sk_Square, sk_4};
      expect("on: in 123, 2nd sqrt, still 123", k, 4, 1, "\x83(4"); }

    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails != 0;
}
