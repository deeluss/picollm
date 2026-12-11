/* PicoLLM Silver: helpers for building the shared C code with zsdcc. */
#include <stdint.h>

/* a plain 64 x 64 multiply (see M64 in ce/src/calc.c) */
int64_t pico_mul64(int64_t a, int64_t b) { return a * b; }

/* 64-bit integer <-> float through 32-bit conversions (math32 has those) */
float pico_i2f(int64_t x) {
    long hi, lo32;
    unsigned long lo;
    float f;
    if (x >= -2147483647LL && x <= 2147483647LL) {
        lo32 = (long)x;
        f = (float)lo32;
        return f;
    }
    hi = (long)(x >> 32);
    lo = (unsigned long)(x & 0xFFFFFFFFLL);
    f = (float)hi;
    return f * 4294967296.0f + (float)lo;
}

int64_t pico_f2i(float x) {
    long hi, l;
    unsigned long lo;
    int64_t r;
    float h, rest;
    if (x > -2147483647.0f && x < 2147483647.0f) {
        l = (long)x;
        r = l;
        return r;
    }
    h = x / 4294967296.0f;
    hi = (long)(h < 0 ? h - 1 : h);
    rest = x - (float)hi * 4294967296.0f;
    lo = (unsigned long)rest;
    r = hi;
    r <<= 32;
    r += lo;
    return r;
}
