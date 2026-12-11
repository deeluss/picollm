/* PicoLLM tool evaluator -- C port of calc.py.
 *
 * Every rule here mirrors calc.py so that the calculator writes exactly the
 * result strings the model saw in training.  Exact values are c*sqrt(r) with
 * c a reduced int32 fraction; anything else falls back to single floats. */
#include <math.h>
#include <setjmp.h>
#include <stdint.h>
#include <string.h>
#ifdef __Z80
#include "z80compat.h"   /* PicoLLM Silver */
#endif

#include "calc.h"
#include "charset.h"

/* 32 x 32 -> 64-bit products.  On the Z80 (PicoLLM Silver) they go through a plain
 * 64-bit multiply: zsdcc would otherwise call a widening helper z88dk lacks. */
#ifdef __Z80
int64_t pico_mul64(int64_t a, int64_t b);
#define M64(a, b) pico_mul64((int64_t)(a), (int64_t)(b))
float pico_i2f(int64_t x);
int64_t pico_f2i(float x);
#define I2F(x) pico_i2f(x)
#define F2I(x) pico_f2i(x)
#else
#define M64(a, b) ((int64_t)(a) * (int64_t)(b))
#define I2F(x) ((float)(x))
#define F2I(x) ((int64_t)(x))
#endif

#define LIM     2147483647LL
#define RADMAX  1000000LL
#define MAXPOW  64
#ifndef MAXL
#define MAXL    24
#endif

enum { K_EXACT, K_FLOAT, K_TEXT };

/* functions, by their position in FUNCS */
enum { F_ASIN, F_ACOS, F_ATAN, F_SQRT, F_MEAN, F_MODE, F_PAIR, F_NCDF, F_SIN, F_COS, F_TAN, F_LOG,
       F_EXP, F_ABS, F_NCR, F_NPR, F_GCD, F_MED, F_MAX, F_MIN, F_SIG, F_LEN, F_DEC, F_LN, F_SS, F_SX };

typedef struct {
    int32_t n, d;   /* exact coefficient n/d, d > 0 */
    int32_t r;      /* squarefree radicand >= 1 */
    float f;
    uint8_t k;      /* K_EXACT / K_FLOAT / K_TEXT */
    uint8_t dec;    /* prefer decimal output */
} val;

static jmp_buf undef_jb;
static char text_res[48];
static const char *S;
static int I;
static val Lst[MAXL];
static int nL;
/* argument lists live in a pool, not on the stack (keeps eZ80 code small) */
#define POOL (MAXL * 4)
static val pool[POOL];
static int pool_top;
static val ys[MAXL];       /* listfn's sorted copy (with the other globals: on PicoLLM */
static int cnt[MAXL];      /* Silver every calculator page must lay them out alike) */

static void undef(void) { longjmp(undef_jb, 1); }

/* PicoLLM Silver spreads this file over several Flash App pages (CALC_PAGE 1-4, see
 * silver/build.ps1): functions called from another page are global there (CF), the rest
 * stay static, and each page compiles only its own group (PG).  Elsewhere nothing changes. */
#ifdef CALC_PAGE
#define CF
#define PG(p) (CALC_PAGE == (p))
#else
#define CF static
#define PG(p) 1
#endif

CF void flv(val *o, float x, int dec);
CF void ex(val *o, int32_t n, int32_t d, int32_t r, int dec);
CF void mk(val *o, int64_t n, int64_t d, int64_t r, int dec);
CF void rmul(int64_t an, int64_t ad, int64_t bn, int64_t bd, int64_t *n, int64_t *d);
CF void add(val *o, const val *a, const val *b, int sign);
CF void mul(val *o, const val *a, const val *b);
CF void divv(val *o, const val *a, const val *b);
CF void vsqrt(val *o, const val *a);
CF void vpow(val *o, const val *a, const val *b);
CF int32_t need_int(const val *v);
CF void listfn(val *o, int f, val *a, int n);
CF void call(val *o, int f, val *a, int n);
CF void expr(val *o);
CF void fmt(const val *v, char *out);
CF void vlog(val *o, val *args, int na);

static int64_t gcd64(int64_t a, int64_t b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b) { int64_t t = a % b; a = b; b = t; }
    return a;
}

static int fits(int64_t n, int64_t d) {
    return (n <= LIM && n >= -LIM && d <= LIM);
}

static float rfloat(int64_t n, int64_t d, int64_t r) {
    float q = I2F(n) / I2F(d);
    if (r == 1) return q;
    return q * sqrtf(I2F(r));
}

static void chkf(float x) {
    if (isnan(x) || isinf(x)) undef();
}

#if PG(2)
CF void flv(val *o, float x, int dec) {
    val v;
    chkf(x);
    v.k = K_FLOAT; v.f = x; v.dec = (uint8_t)dec; v.n = 0; v.d = 1; v.r = 1;
    { *o = v; return; }
}
#endif

#if PG(2)
CF void ex(val *o, int32_t n, int32_t d, int32_t r, int dec) {
    val v;
    v.k = K_EXACT; v.n = n; v.d = d; v.r = r; v.dec = (uint8_t)dec; v.f = 0;
    { *o = v; return; }
}
#endif

#if PG(2)
static void sqfree(int64_t n, int64_t *k, int64_t *m) {
    int64_t kk = 1, i;
    for (i = 2; i * i <= n; i++) {
        while (n % (i * i) == 0) { n /= i * i; kk *= i; }
    }
    *k = kk; *m = n;
}
#endif

/* Build an exact value from a reduced rational n/d (d > 0) and radicand r. */
#if PG(2)
CF void mk(val *o, int64_t n, int64_t d, int64_t r, int dec) {
    if (n == 0 || r == 0) { ex(o, 0, 1, 1, dec); return; }
    if (!fits(n, d)) { flv(o, rfloat(n, d, r), dec); return; }
    if (r > 1) {
        int64_t k, m, g;
        if (r > RADMAX) { flv(o, rfloat(n, d, r), dec); return; }
        sqfree(r, &k, &m);
        g = gcd64(k, d);
        n = n * (k / g);
        d = d / g;
        r = m;
    }
    if (!fits(n, d)) { flv(o, rfloat(n, d, r), dec); return; }
    { ex(o, (int32_t)n, (int32_t)d, (int32_t)r, dec); return; }
}
#endif

static float fval(const val *a) {
    if (a->k == K_TEXT) undef();
    if (a->k == K_FLOAT) return a->f;
    return rfloat(a->n, a->d, a->r);
}

/* reduced product of two reduced fractions, exact in int64 */
#if PG(2)
CF void rmul(int64_t an, int64_t ad, int64_t bn, int64_t bd, int64_t *n, int64_t *d) {
    int64_t g1 = gcd64(an, bd), g2 = gcd64(bn, ad);
    if (g1 == 0) g1 = 1;
    if (g2 == 0) g2 = 1;
    *n = (an / g1) * (bn / g2);
    *d = (ad / g2) * (bd / g1);
    if (*n == 0) *d = 1;
}
#endif

#if PG(2)
CF void add(val *o, const val *a, const val *b, int sign) {
    int dec = a->dec || b->dec;
    if (a->k == K_EXACT && b->k == K_EXACT) {
        if (b->n == 0) { ex(o, a->n, a->d, a->r, dec); return; }
        if (a->n == 0) {
            int64_t nn = sign > 0 ? (int64_t)b->n : -(int64_t)b->n;
            if (fits(nn, b->d)) { ex(o, (int32_t)nn, b->d, b->r, dec); return; }
            { flv(o, sign * fval(b), dec); return; }
        }
        if (a->r == b->r) {
            int64_t t = M64(b->n, a->d);
            int64_t n = M64(a->n, b->d) + (sign > 0 ? t : -t);
            int64_t d = M64(a->d, b->d);
            int64_t g = gcd64(n, d);
            if (n == 0) { ex(o, 0, 1, 1, dec); return; }
            { mk(o, n / g, d / g, a->r, dec); return; }
        }
    }
    { flv(o, fval(a) + sign * fval(b), dec); return; }
}
#endif

#if PG(2)
CF void mul(val *o, const val *a, const val *b) {
    int dec = a->dec || b->dec;
    if (a->k == K_EXACT && b->k == K_EXACT) {
        int64_t r = M64(a->r, b->r), n, d;
        if (r > RADMAX) { flv(o, fval(a) * fval(b), dec); return; }
        rmul(a->n, a->d, b->n, b->d, &n, &d);
        { mk(o, n, d, r, dec); return; }
    }
    { flv(o, fval(a) * fval(b), dec); return; }
}
#endif

#if PG(2)
CF void divv(val *o, const val *a, const val *b) {
    int dec = a->dec || b->dec;
    if (b->k == K_EXACT && b->n == 0) undef();
    if (a->k == K_EXACT && b->k == K_EXACT) {
        int64_t r = M64(a->r, b->r), n, d, g;
        int64_t bn = b->n, bd = b->d;
        if (r > RADMAX) { flv(o, fval(a) / fval(b), dec); return; }
        if (bn < 0) { bn = -bn; bd = -bd; }
        /* a->c / b->c */
        rmul(a->n, a->d, bd, bn, &n, &d);
        if (d < 0) { d = -d; n = -n; }
        /* ... / b->r */
        g = gcd64(n, b->r);
        if (g == 0) g = 1;
        n /= g;
        if (d > INT64_MAX / (b->r / g)) { flv(o, fval(a) / fval(b), dec); return; }
        d *= b->r / g;
        { mk(o, n, d, r, dec); return; }
    }
    {
        float bv = fval(b);
        if (bv == 0) undef();
        { flv(o, fval(a) / bv, dec); return; }
    }
}
#endif

#if PG(2)
CF void vsqrt(val *o, const val *a) {
    if (a->k == K_EXACT && a->r == 1) {
        int64_t nn;
        if (a->n < 0) undef();
        nn = M64(a->n, a->d);
        if (nn > RADMAX) { flv(o, sqrtf(fval(a)), a->dec); return; }
        { mk(o, 1, a->d, nn, a->dec); return; }
    }
    {
        float v = fval(a);
        if (v < 0) undef();
        { flv(o, sqrtf(v), a->dec); return; }
    }
}
#endif

#if PG(2)
CF void vpow(val *o, const val *a, const val *b) {
    int dec = a->dec || b->dec;
    if (b->k == K_EXACT && b->r == 1 && b->d == 1) {
        int32_t n = b->n;
        if (a->k == K_EXACT && n <= MAXPOW && n >= -MAXPOW) {
            val res, base;
            int32_t m;
            if (a->n == 0) {
                if (n < 0) undef();
                { ex(o, n == 0 ? 1 : 0, 1, 1, dec); return; }
            }
            ex(&res, 1, 1, 1, dec);
            ex(&base, a->n, a->d, a->r, dec);
            m = n < 0 ? -n : n;
            while (m) {
                if (m & 1) mul(&res, &res, &base);
                m >>= 1;
                if (m) mul(&base, &base, &base);
            }
            if (n < 0) {
                val one;

                ex(&one, 1, 1, 1, dec);
                divv(&res, &one, &res);
            }
            { *o = res; return; }
        }
        {
            float x = fval(a);
            if (x == 0 && n < 0) undef();
            { flv(o, powf(x, (float)n), dec); return; }
        }
    }
    if (b->k == K_EXACT && b->r == 1 && b->n == 1 && b->d == 2) {
        val r;

        vsqrt(&r, a);
        r.dec = (uint8_t)dec;
        { *o = r; return; }
    }
    {
        float x = fval(a), y = fval(b);
        if (x < 0) undef();
        if (x == 0) {
            if (y <= 0) undef();
            { ex(o, 0, 1, 1, dec); return; }
        }
        { flv(o, expf(y * logf(x)), dec); return; }
    }
}
#endif

/* ---- trig (degrees) ------------------------------------------------------ */
#if PG(3)
static int sin_exact(int32_t deg, val *out) {
    int32_t a = deg % 360;
    int sign = 1;
    if (a < 0) a += 360;
    if (a >= 180) { a -= 180; sign = -1; }
    if (a > 90) a = 180 - a;
    switch (a) {
        case 0:  ex(out, 0, 1, 1, 0); return 1;
        case 30: mk(out, sign, 2, 1, 0); return 1;
        case 45: mk(out, sign, 2, 2, 0); return 1;
        case 60: mk(out, sign, 2, 3, 0); return 1;
        case 90: ex(out, sign, 1, 1, 0); return 1;
    }
    return 0;
}
#endif

#define DEG2RAD 0.017453292519943295f

#if PG(3)
static void trig(val *o, int which, const val *a) {   /* 0 sin 1 cos 2 tan */
    if (a->k == K_EXACT && a->r == 1 && a->d == 1) {
        val s, c;
        if (sin_exact(a->n, &s) && sin_exact(a->n + 90, &c)) {
            if (which == 0) { s.dec = a->dec; { *o = s; return; } }
            if (which == 1) { c.dec = a->dec; { *o = c; return; } }
            if (c.n == 0) undef();
            divv(&s, &s, &c);
            s.dec = a->dec;
            { *o = s; return; }
        }
    }
    {
        float x = fval(a), rad = x * DEG2RAD;
        if (which == 0) { flv(o, sinf(rad), a->dec); return; }
        if (which == 1) { flv(o, cosf(rad), a->dec); return; }
        if (fabsf(cosf(rad)) < 1e-6f) undef();
        { flv(o, tanf(rad), a->dec); return; }
    }
}
#endif

#if PG(3)
static int same(const val *a, const val *b) {
    return a->k == K_EXACT && b->k == K_EXACT && a->n == b->n && a->d == b->d && a->r == b->r;
}
#endif

#if PG(3)
static void atrig(val *o, int which, const val *a) {   /* 0 asin 1 acos 2 atan */
    if (a->k == K_EXACT) {
        int lo = which == 0 ? -90 : which == 1 ? 0 : -75;
        int hi = which == 0 ? 90 : which == 1 ? 180 : 75;
        int deg;
        for (deg = lo; deg <= hi; deg += 15) {
            val v;
            jmp_buf save;
            int bad;
            memcpy(&save, &undef_jb, sizeof(jmp_buf));
            bad = setjmp(undef_jb);
            if (!bad) {
                val dv;

                ex(&dv, deg, 1, 1, 0);
                trig(&v, which, &dv);
            }
            memcpy(&undef_jb, &save, sizeof(jmp_buf));
            if (bad) continue;
            if (same(&v, a)) { ex(o, deg, 1, 1, a->dec); return; }
        }
    }
    {
        float x = fval(a), f;
        if (which < 2 && (x < -1 || x > 1)) undef();
        f = which == 0 ? asinf(x) : which == 1 ? acosf(x) : atanf(x);
        { flv(o, f * 180.0f / 3.14159265358979f, a->dec); return; }
    }
}
#endif

/* integer k in [-30,30] with base^k == x exactly (both positive rationals) */
#if PG(4)
static int ilog(const val *b, const val *x, int32_t *k) {
    int64_t pn = 1, pd = 1;
    int i;
    if (b->n <= 0 || (b->n == b->d) || x->n <= 0) return 0;
    if (x->n == 1 && x->d == 1) { *k = 0; return 1; }
    for (i = 1; i <= 30; i++) {
        int64_t n, d;
        rmul(pn, pd, b->n, b->d, &n, &d);
        if (!fits(n, d)) break;
        pn = n; pd = d;
        if (pn == x->n && pd == x->d) { *k = i; return 1; }
        if (pd == x->n && pn == x->d) { *k = -i; return 1; }
    }
    return 0;
}
#endif

#if PG(4)
CF void vlog(val *o, val *args, int na) {
    val b, x;
    int dec;
    if (na == 1) { ex(&b, 10, 1, 1, 0); x = args[0]; }
    else if (na == 2) { b = args[0]; x = args[1]; }
    else undef();
    dec = b.dec || x.dec;
    if (b.k == K_EXACT && x.k == K_EXACT && b.r == 1 && x.r == 1) {
        int32_t k;
        if (ilog(&b, &x, &k)) { ex(o, k, 1, 1, dec); return; }
    }
    {
        float bv = fval(&b), xv = fval(&x);
        if (bv <= 0 || bv == 1 || xv <= 0) undef();
        { flv(o, logf(xv) / logf(bv), dec); return; }
    }
}
#endif

#if PG(3)
static float erf_as(float x) {
    float s = x >= 0 ? 1.0f : -1.0f, t, y;
    x = fabsf(x);
    t = 1.0f / (1.0f + 0.3275911f * x);
    y = 1.0f - (((((1.061405429f * t - 1.453152027f) * t) + 1.421413741f) * t
                 - 0.284496736f) * t + 0.254829592f) * t * expf(-x * x);
    return s * y;
}
#endif

#if PG(3)
static float phi(float z) { return 0.5f * (1.0f + erf_as(z / 1.41421356237f)); }
#endif

#if PG(2)
CF int32_t need_int(const val *v) {
    if (!(v->k == K_EXACT && v->r == 1 && v->d == 1)) undef();
    return v->n;
}
#endif

/* ---- formatting ------------------------------------------------------------ */
#if PG(1) || PG(3)
static char *put_i64(char *p, int64_t v) {
    char tmp[24];
    int n = 0;
    if (v < 0) { *p++ = '-'; v = -v; }
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) *p++ = tmp[--n];
    *p = 0;
    return p;
}
#endif

#if PG(1)
static char *put_frac3(char *p, int fp) {   /* ".xyz" without trailing zeros */
    char d[3];
    int n = 3;
    d[0] = (char)('0' + fp / 100); d[1] = (char)('0' + fp / 10 % 10); d[2] = (char)('0' + fp % 10);
    while (n > 0 && d[n - 1] == '0') n--;
    if (n) {
        int i;
        *p++ = '.';
        for (i = 0; i < n; i++) *p++ = d[i];
    }
    *p = 0;
    return p;
}
#endif

#if PG(1)
void calc_fmt(float x, char *out) {
    char *p = out;
    int neg;
    float a;
    if (isnan(x) || isinf(x)) { strcpy(out, "undef"); return; }
    neg = x < 0;
    a = fabsf(x);
    if (a >= 1e7f) {
        int e = 0;
        float m = a;
        int32_t t;
        while (m >= 10) { m = m / 10; e++; }
        t = (int32_t)(m * 1000 + 0.5f);
        if (t >= 10000) { t /= 10; e++; }
        if (neg) *p++ = '-';
        p = put_i64(p, t / 1000);
        p = put_frac3(p, (int)(t % 1000));
        *p++ = 'e';
        put_i64(p, e);
        return;
    }
    {
        int64_t t = F2I(a * 1000.0f + 0.5f);
        int64_t ip = t / 1000;
        int fp = (int)(t % 1000);
        if (ip == 0 && fp == 0) neg = 0;
        if (neg) *p++ = '-';
        p = put_i64(p, ip);
        put_frac3(p, fp);
    }
}
#endif

#define fmt_float calc_fmt
#if PG(1)
CF void fmt(const val *v, char *out) {
    char *p = out;
    if (v->k == K_TEXT) { strcpy(out, text_res); return; }
    if (v->k == K_FLOAT) { fmt_float(v->f, out); return; }
    if (v->dec && !(v->r == 1 && v->d == 1)) { fmt_float(fval(v), out); return; }
    if (v->r == 1) {
        p = put_i64(p, v->n);
        if (v->d != 1) { *p++ = '/'; put_i64(p, v->d); }
        return;
    }
    {
        int64_t pn = v->n;
        if (pn < 0) { *p++ = '-'; pn = -pn; }
        if (pn != 1) p = put_i64(p, pn);
        *p++ = (char)CH_SQRT;
        p = put_i64(p, v->r);
        if (v->d != 1) { *p++ = '/'; put_i64(p, v->d); }
    }
}
#endif

/* ---- list functions -------------------------------------------------------- */
#if PG(4)
static void radd(int64_t *n, int64_t *d, int64_t bn, int64_t bd, int sign) {
    int64_t nn = *n * bd + sign * bn * *d, dd = *d * bd, g = gcd64(nn, dd);
    if (nn == 0) { *n = 0; *d = 1; return; }
    nn /= g; dd /= g;
    if (!fits(nn, dd)) undef();
    *n = nn; *d = dd;
}
#endif

#if PG(4)
static int cmpv(const val *a, const val *b) {
    int64_t l = M64(a->n, b->d), r = M64(b->n, a->d);
    return l < r ? -1 : l > r ? 1 : 0;
}
#endif

#if PG(4)
static void sortv(val *v, int n) {
    int i, j;
    for (i = 1; i < n; i++) {
        val t = v[i];
        for (j = i - 1; j >= 0 && cmpv(&v[j], &t) > 0; j--) v[j + 1] = v[j];
        v[j + 1] = t;
    }
}
#endif

#if PG(4)
CF void listfn(val *o, int f, val *a, int n) {
    int i, anydec = 0;
    int64_t sn = 0, sd = 1, mn, md;
    for (i = 0; i < n; i++) {
        if (a[i].k != K_EXACT || a[i].r != 1) undef();
        anydec |= a[i].dec;
    }
    if (n == 0) undef();
    if (f == F_LEN) { ex(o, n, 1, 1, 0); return; }
    if (f == F_MAX || f == F_MIN) {
        val best = a[0];
        int wantmax = f == F_MAX;
        for (i = 1; i < n; i++) {
            int c = cmpv(&a[i], &best);
            if (wantmax ? c > 0 : c < 0) best = a[i];
        }
        best.dec = (uint8_t)anydec;
        { *o = best; return; }
    }
    for (i = 0; i < n; i++) radd(&sn, &sd, a[i].n, a[i].d, 1);
    /* mean = sum / n */
    rmul(sn, sd, 1, n, &mn, &md);
    if (f == F_MEAN) { mk(o, mn, md, 1, 1); return; }
    if (f == F_MED) {
        memcpy(ys, a, sizeof(val) * n);
        sortv(ys, n);
        if (n % 2) { val v = ys[n / 2]; v.dec = 1; { *o = v; return; } }
        {
            int64_t hn = ys[n / 2 - 1].n, hd = ys[n / 2 - 1].d, rn, rd;
            radd(&hn, &hd, ys[n / 2].n, ys[n / 2].d, 1);
            rmul(hn, hd, 1, 2, &rn, &rd);
            { mk(o, rn, rd, 1, 1); return; }
        }
    }
    if (f == F_MODE) {
        int top = 0, j;
        char *p = text_res;
        memcpy(ys, a, sizeof(val) * n);
        sortv(ys, n);
        for (i = 0; i < n; i++) {
            cnt[i] = 0;
            for (j = 0; j < n; j++) if (cmpv(&ys[i], &ys[j]) == 0) cnt[i]++;
            if (cnt[i] > top) top = cnt[i];
        }
        if (top == 1) {
            val v;
            strcpy(text_res, "none");
            v.k = K_TEXT;
            { *o = v; return; }
        }
        text_res[0] = 0;
        for (i = 0; i < n; i++) {
            if (cnt[i] == top && (i == 0 || cmpv(&ys[i], &ys[i - 1]) != 0)) {
                val t = ys[i];
                if (p != text_res) *p++ = ',';
                t.dec = 1;
                fmt(&t, p);
                p += strlen(p);
            }
        }
        {
            val v;
            v.k = K_TEXT;
            { *o = v; return; }
        }
    }
    {
        /* ss = sum (x - mean)^2 */
        int64_t qn = 0, qd = 1;
        for (i = 0; i < n; i++) {
            int64_t dn = a[i].n, dd = a[i].d, pn, pd;
            radd(&dn, &dd, mn, md, -1);
            rmul(dn, dd, dn, dd, &pn, &pd);
            if (!fits(pn, pd)) undef();
            radd(&qn, &qd, pn, pd, 1);
        }
        if (f == F_SS) { mk(o, qn, qd, 1, 1); return; }
        {
            int64_t vn, vd;
            val r;
            int den = f == F_SX ? n - 1 : n;
            if (den < 1) undef();
            rmul(qn, qd, 1, den, &vn, &vd);
            {
                val m;

                mk(&m, vn, vd, 1, 1);
                vsqrt(&r, &m);
            }
            r.dec = 1;
            { *o = r; return; }
        }
    }
    undef();
    { ex(o, 0, 1, 1, 0); return; }
}
#endif

/* ---- parser ------------------------------------------------------------------- */


#if PG(1)
static val *pool_get(void) {
    val *p;
    if (pool_top + MAXL > POOL) undef();
    p = pool + pool_top;
    pool_top += MAXL;
    return p;
}
#endif
static void unary(val *o);
static void power(val *o);
static void primary(val *o);

#if PG(1)
static int peek(void) { return (unsigned char)S[I]; }
#endif

#if PG(1)
static int eat(int c) {
    if (peek() == c) { I++; return 1; }
    return 0;
}
#endif

#if PG(1)
static int args(val *out, int max) {
    int n = 0;
    if (!eat('(')) undef();
    for (;;) {
        if (peek() == 'L' && (S[I + 1] == ')' || S[I + 1] == ',')) {
            int i;
            I++;
            for (i = 0; i < nL; i++) {
                if (n >= max) undef();
                out[n++] = Lst[i];
            }
        } else {
            if (n >= max) undef();
            expr(&out[n++]);
        }
        if (eat(',')) continue;
        if (eat(')')) return n;
        undef();
    }
}
#endif

static const char *const FUNCS[] = {
    "asin", "acos", "atan", "sqrt", "mean", "mode", "pair", "ncdf",
    "sin", "cos", "tan", "log", "exp", "abs", "ncr", "npr", "gcd", "med",
    "max", "min", "sig", "len", "dec", "ln", "ss", "sx", 0
};

#if PG(3)
CF void call(val *o, int f, val *a, int n) {
    switch (f) {
    case F_SQRT: if (n != 1) undef(); { vsqrt(o, &a[0]); return; }
    case F_SIN: case F_COS: case F_TAN: { trig(o, f - F_SIN, &a[0]); return; }
    case F_ASIN: case F_ACOS: case F_ATAN: { atrig(o, f - F_ASIN, &a[0]); return; }
    case F_LOG: { vlog(o, a, n); return; }
    case F_LN: {
        float x;
        if (a[0].k == K_EXACT && a[0].r == 1 && a[0].n == 1 && a[0].d == 1) { ex(o, 0, 1, 1, a[0].dec); return; }
        x = fval(&a[0]);
        if (x <= 0) undef();
        { flv(o, logf(x), a[0].dec); return; }
    }
    case F_EXP:
        if (a[0].k == K_EXACT && a[0].n == 0) { ex(o, 1, 1, 1, a[0].dec); return; }
        { flv(o, expf(fval(&a[0])), a[0].dec); return; }
    case F_ABS:
        if (a[0].k == K_EXACT) { ex(o, a[0].n < 0 ? -a[0].n : a[0].n, a[0].d, a[0].r, a[0].dec); return; }
        { flv(o, fabsf(fval(&a[0])), a[0].dec); return; }
    case F_NCR: case F_NPR: {
        int32_t nn = need_int(&a[0]), k = need_int(&a[1]), i;
        int64_t v = 1;
        float fv = 1;
        int big = 0;
        if (nn < 0 || k < 0 || k > nn || nn > 200) undef();
        if (f == F_NCR) {
            if (k > nn - k) k = nn - k;
            for (i = 1; i <= k; i++) {
                if (!big && v > INT64_MAX / (nn - k + i)) big = 1;
                if (!big) v = v * (nn - k + i) / i;
                fv = fv * (float)(nn - k + i) / (float)i;
            }
        } else {
            for (i = 0; i < k; i++) {
                if (!big && v > INT64_MAX / (nn - i)) big = 1;
                if (!big) v *= nn - i;
                fv *= (float)(nn - i);
            }
        }
        if (!big && v <= LIM) { mk(o, v, 1, 1, 0); return; }
        { flv(o, big ? fv : I2F(v), 0); return; }
    }
    case F_GCD: { ex(o, (int32_t)gcd64(need_int(&a[0]), need_int(&a[1])), 1, 1, 0); return; }
    case F_PAIR: {
        int32_t s = need_int(&a[0]), p = need_int(&a[1]), dd, ap;
        val v;
        v.k = K_TEXT;
        if (p > 1000000 || p < -1000000 || s > 1000000 || s < -1000000) undef();
        if (p == 0) {
            int32_t m = 0, nn = s;
            char *q;
            if (nn < m) { m = s; nn = 0; }
            q = put_i64(text_res, m);
            *q++ = ',';
            put_i64(q, nn);
            { *o = v; return; }
        }
        ap = p < 0 ? -p : p;
        for (dd = 1; M64(dd, dd) <= ap; dd++) {
            int sgn;
            if (p % dd) continue;
            for (sgn = 1; sgn >= -1; sgn -= 2) {
                int32_t m = dd * sgn, nn = p / m;
                if (m + nn == s) {
                    char *q;
                    int32_t lo = m < nn ? m : nn, hi = m < nn ? nn : m;
                    q = put_i64(text_res, lo);
                    *q++ = ',';
                    put_i64(q, hi);
                    { *o = v; return; }
                }
            }
        }
        strcpy(text_res, "none");
        { *o = v; return; }
    }
    case F_DEC: a[0].dec = 1; { *o = a[0]; return; }
    case F_NCDF: { flv(o, phi(fval(&a[1])) - phi(fval(&a[0])), 1); return; }
    default: { listfn(o, f, a, n); return; }   /* mean med mode max min ss sx sig len */
    }
}
#endif

#if PG(1)
static void number(val *o) {
    int64_t n = 0, d = 1;
    int dec = 0, digits = 0, big = 0;
    int j = I;
    while (peek() >= '0' && peek() <= '9') {
        if (n > LIM) big = 1;
        n = n * 10 + (peek() - '0');
        I++; digits++;
    }
    if (peek() == '.') {
        dec = 1;
        I++;
        while (peek() >= '0' && peek() <= '9') {
            if (n > LIM || d > LIM) big = 1;
            n = n * 10 + (peek() - '0');
            d *= 10;
            I++; digits++;
        }
    }
    if (!digits) undef();
    if (big) {   /* very long literal: parse as float */
        float f = 0, scale = 1;
        int seen = 0;
        for (; j < I; j++) {
            if (S[j] == '.') { seen = 1; continue; }
            f = f * 10 + (S[j] - '0');
            if (seen) scale *= 10;
        }
        { flv(o, f / scale, dec); return; }
    }
    {
        int64_t g = gcd64(n, d);
        if (g == 0) g = 1;
        n /= g; d /= g;
        if (!fits(n, d)) { flv(o, I2F(n) / I2F(d), dec); return; }
        { ex(o, (int32_t)n, (int32_t)d, 1, dec); return; }
    }
}
#endif

#if PG(1)
static void primary(val *o) {
    int c = peek();
    if ((c >= '0' && c <= '9') || c == '.') { number(o); return; }
    if (eat('(')) {
        val v;

        expr(&v);
        if (!eat(')')) undef();
        { *o = v; return; }
    }
    if (eat(CH_PI)) { flv(o, 3.14159265358979f, 0); return; }
    if (eat(CH_SQRT)) {
        if (peek() == '(') {
            val *a = pool_get(), r;
            if (args(a, MAXL) != 1) undef();
            vsqrt(&r, &a[0]);
            pool_top -= MAXL;
            { *o = r; return; }
        }
        {
            val p;

            primary(&p);
            { vsqrt(o, &p); return; }
        }
    }
    {
        int i;
        for (i = 0; FUNCS[i]; i++) {
            size_t len = strlen(FUNCS[i]);
            if (!strncmp(S + I, FUNCS[i], len) && S[I + len] == '(') {
                val *a = pool_get(), r;
                int n;
                I += (int)len;
                n = args(a, MAXL);
                call(&r, i, a, n);
                pool_top -= MAXL;
                { *o = r; return; }
            }
        }
    }
    if (eat('e')) { flv(o, 2.718281828459045f, 0); return; }
    undef();
    { ex(o, 0, 1, 1, 0); return; }
}
#endif

#if PG(1)
static void postfix(val *o) {
    val v;

    primary(&v);
    while (eat('!')) {
        int32_t n = need_int(&v), i;
        int64_t f = 1;
        if (n < 0 || n > 20) undef();
        for (i = 2; i <= n; i++) f *= i;
        if (f <= LIM) mk(&v, f, 1, 1, 0);
        else flv(&v, I2F(f), 0);
    }
    { *o = v; return; }
}
#endif

#if PG(1)
static void power(val *o) {
    val v;

    postfix(&v);
    if (eat('^')) {
        val e;

        unary(&e);
        vpow(&v, &v, &e);
    }
    { *o = v; return; }
}
#endif

#if PG(1)
static void unary(val *o) {
    if (eat('-')) {
        val v;

        unary(&v);
        if (v.k == K_EXACT) { ex(o, -v.n, v.d, v.r, v.dec); return; }
        { flv(o, -fval(&v), v.dec); return; }
    }
    if (eat('+')) { unary(o); return; }
    { power(o); return; }
}
#endif

#if PG(1)
static void term(val *o) {
    val v;

    unary(&v);
    for (;;) {
        val t;
        if (eat('*')) { unary(&t); mul(&v, &v, &t); }
        else if (eat('/')) { unary(&t); divv(&v, &v, &t); }
        else if (peek() == CH_SQRT || peek() == CH_PI || peek() == '(') { power(&t); mul(&v, &v, &t); }
        else { *o = v; return; }
    }
}
#endif

#if PG(1)
CF void expr(val *o) {
    val v;

    term(&v);
    for (;;) {
        val t;
        if (eat('+')) { term(&t); add(&v, &v, &t, 1); }
        else if (eat('-')) { term(&t); add(&v, &v, &t, -1); }
        else { *o = v; return; }
    }
}
#endif

/* all numbers in the prompt, in order (mirrors calc.prompt_list) */
#if PG(1)
static void prompt_list(const char *s) {
    int i = 0, len = (int)strlen(s);
    nL = 0;
    while (i < len && nL < MAXL) {
        int neg = 0;
        unsigned char ch = (unsigned char)s[i];
        if (ch == '-' && i + 1 < len && ((s[i + 1] >= '0' && s[i + 1] <= '9') || s[i + 1] == '.')) {
            unsigned char pc = i ? (unsigned char)s[i - 1] : 0;
            int alnum = (pc >= '0' && pc <= '9') || (pc >= 'a' && pc <= 'z') || (pc >= 'A' && pc <= 'Z');
            if (i == 0 || !(alnum || pc == ')' || pc == '.')) {
                neg = 1;
                i++;
                ch = (unsigned char)s[i];
            }
        }
        if ((ch >= '0' && ch <= '9') || (ch == '.' && i + 1 < len && s[i + 1] >= '0' && s[i + 1] <= '9')) {
            int64_t n = 0, d = 1, g;
            int dec = 0;
            while (i < len && s[i] >= '0' && s[i] <= '9') { n = n * 10 + (s[i] - '0'); i++; }
            if (i < len && s[i] == '.' && i + 1 < len && s[i + 1] >= '0' && s[i + 1] <= '9') {
                dec = 1;
                i++;
                while (i < len && s[i] >= '0' && s[i] <= '9') { n = n * 10 + (s[i] - '0'); d *= 10; i++; }
            }
            if (neg) n = -n;
            g = gcd64(n, d);
            if (g == 0) g = 1;
            n /= g; d /= g;
            if (fits(n, d)) ex(&Lst[nL], (int32_t)n, (int32_t)d, 1, dec);
            else flv(&Lst[nL], I2F(n) / I2F(d), 0);
            nL++;
        } else {
            i++;
        }
    }
}
#endif

#if PG(1)
int calc_nums(const char *s, float *out, int max) {
    int i;
    prompt_list(s);
    for (i = 0; i < nL && i < max; i++) out[i] = fval(&Lst[i]);
    return i;
}
#endif

#if PG(1)
void calc_eval(const char *e, const char *prompt, char *out, int outsz) {
    char buf[64];
    (void)outsz;
    if (setjmp(undef_jb)) {
        strcpy(out, "undef");
        return;
    }
    prompt_list(prompt);
    pool_top = 0;
    S = e;
    I = 0;
    {
        val v;

        expr(&v);
        if (S[I] != 0) undef();
        fmt(&v, buf);
    }
    strncpy(out, buf, (size_t)outsz - 1);
    out[outsz - 1] = 0;
}
#endif
