/* Answer check.  After the model answers, test the answer a different way:
 *   equations      put the answer back in and compare both sides
 *   expressions    compare values at a few test points
 *   calculus       numeric derivative / numeric integral
 *   formulas       recompute from the numbers in the problem
 * Word problems are not checked (their wording varies too much to parse). */
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "calc.h"
#include "charset.h"
#include "check.h"
#include "gspec.h"
#include "texts.h"

#define N 112
#define PI_F 3.14159265f
#define D2R (PI_F / 180.0f)

static char P[N], A[N], L[N], R[N], T[N];
static char *how;
static int checks, fails;

/* ---- text ---------------------------------------------------------------------------- */
static float ev(const char *s) { return g_eval(s, 0, 0); }
static int isal(int c) { return c >= 'a' && c <= 'z'; }
static int isdg(int c) { return c >= '0' && c <= '9'; }

/* drop spaces, except between a word and what follows it ("circle r=5", "side a=9") */
static void tidy(char *d, const char *s) {
    int n = 0;
    char prev = 0;
    for (; *s && n < N - 1; s++) {
        if (*s == ' ') {
            const char *q = s;
            while (*q == ' ') q++;
            if (isal(prev) && (isal(*q) || isdg(*q))) d[n++] = ' ';
            continue;
        }
        d[n++] = prev = *s;
    }
    d[n] = 0;
}

static void put(const char *s) {
    size_t n = strlen(how);
    while (*s && n < CK_HOW - 1) how[n++] = *s++;
    how[n] = 0;
}

/* message pair k from the PICOT texts: the "failed" text, then the "passed" one */
static void verdict(int k) { put(tx(TX_HOW + 2 * k + !fails)); }

static void putf(float v) {
    char b[16];
    g_fmt(v, b);
    put(b);
}

/* ---- comparisons --------------------------------------------------------------------- */
/* rounded: the answer was shown to 3 decimals.  Otherwise it is exact (a fraction,
 * a radical, an integer) and only float error is allowed. */
static int near_r(float got, float want, int rounded) {
    float d = fabsf(got - want), m = fabsf(want);
    if (isnan(got) || isnan(want)) return 0;
    if (rounded) return d <= 6e-4f + 1e-6f * m;
    return d <= 1e-6f + 1e-6f * m;
}


static void bad(int failed) {
    checks++;
    if (failed) fails++;
}

static void expect_r(float got, float want, int rounded) {
    bad(!near_r(got, want, rounded));
}

static void expect(float got, float want) { expect_r(got, want, 1); }

/* ---- values -------------------------------------------------------------------------- */
static float num_of(const char *s, int n) {
    int i, k = 0;
    for (i = 0; i < n && k < N - 1; i++) {
        uint8_t c = (uint8_t)s[i];
        if (c == CH_DEG || c == ' ') continue;
        T[k++] = (char)c;
    }
    T[k] = 0;
    return ev(T);
}

/* value text -> number.  With "exact (approx sign) rounded" the rounded part is used,
 * and in the answer the two parts must agree.  approx is set when it was rounded. */
/* only numbers, operators, roots and pi (not "cos(6)" or a label) */
static int plain(const char *s, int n) {
    int i;
    for (i = 0; i < n; i++) {
        uint8_t c = (uint8_t)s[i];
        if (!(isdg(c) || c == '.' || c == '/' || c == '-' || c == '+' || c == '^' || c == CH_SQRT ||
              c == CH_PI || c == CH_DEG))
            return 0;
    }
    return 1;
}

static float val(const char *s, int n, int *approx) {
    const char *q;
    if (approx) *approx = memchr(s, '.', (size_t)n) != 0;
    for (q = s + n - 1; q >= s; q--)
        if ((uint8_t)*q == CH_APPROX) {
            float v = num_of(q + 1, n - (int)(q + 1 - s));
            if (approx) *approx = 1;
            if (q > s && s >= A && s < A + N && plain(s, (int)(q - s)))
                expect(num_of(s, (int)(q - s)), v);
            return v;
        }
    return num_of(s, n);
}

/* length of the value starting at s: up to a top-level comma (or the end) */
static int vlen(const char *s) {
    int d = 0, i;
    for (i = 0; s[i]; i++) {
        if (s[i] == '(') d++;
        else if (s[i] == ')') d--;
        else if (s[i] == ',' && d <= 0) break;
    }
    return i;
}

/* "key=value" (or key, approx sign, value) in s, the key standing on its own */
static const char *find_key(const char *s, const char *key) {
    size_t n = strlen(key);
    const char *p = s;
    while ((p = strstr(p, key)) != 0) {
        uint8_t nx = (uint8_t)p[n];
        int start = p == s || p[-1] == ',' || p[-1] == ' ' || p[-1] == '(';
        if (start && (nx == '=' || nx == CH_APPROX)) return p + n + (nx == '=');
        p++;
    }
    return 0;
}

static int get(const char *s, const char *key, float *v, int *approx) {
    const char *p = find_key(s, key);
    if (!p) return 0;
    *v = val(p, vlen(p), approx);
    return !isnan(*v);
}

/* all numbers in s, the same list L the model's tool calls see */
#define nums calc_nums

/* (a,b) pairs */
static int pts(const char *s, float *xs, float *ys, int max) {
    int n = 0;
    while (n < max && (s = strchr(s, '(')) != 0) {
        const char *m = strchr(s, ','), *c = strchr(s, ')');
        if (!m || !c || m > c) { s++; continue; }
        xs[n] = val(s + 1, (int)(m - s - 1), 0);
        ys[n] = val(m + 1, (int)(c - m - 1), 0);
        if (!isnan(xs[n]) && !isnan(ys[n])) n++;
        s = c + 1;
    }
    return n;
}

/* split at the top-level relation into L and R; returns the relation */
static int split_rel(const char *s) {
    int d = 0, i;
    for (i = 0; s[i]; i++) {
        uint8_t c = (uint8_t)s[i];
        if (c == '(') d++;
        else if (c == ')') d--;
        else if (!d && (c == '=' || c == '<' || c == '>' || c == CH_LE || c == CH_GE)) {
            memmove(L, s, (size_t)i);
            L[i] = 0;
            memmove(R, s + i + 1, strlen(s + i + 1) + 1);
            return c;
        }
    }
    return 0;
}

/* the k-th top-level comma part of s into d */
static int part(const char *s, int k, char *d) {
    int n;
    while (k--) {
        n = vlen(s);
        if (!s[n]) return 0;
        s += n + 1;
    }
    n = vlen(s);
    memcpy(d, s, (size_t)n);
    d[n] = 0;
    return n > 0;
}

/* the variable v (a single letter standing alone) becomes x */
static void to_x(char *d, const char *s, int v) {
    int i;
    for (i = 0; s[i]; i++) {
        int pv = i ? s[i - 1] : 0;
        d[i] = (s[i] == v && !isal(pv) && !isal(s[i + 1])) ? 'x' : s[i];
    }
    d[i] = 0;
}

static float side(const char *s, float x, float y) { return g_eval(s, x, y); }
static float F(float x, float y) { return side(L, x, y) - side(R, x, y); }

/* L - R as a quadratic a x^2 + b x + c (from its values at 0, 1, -1); returns c */
static float qcoef(float *a, float *b) {
    float c = F(0, 0), f1 = F(1, 0), fm = F(-1, 0);
    *a = (f1 + fm) / 2 - c;
    *b = (f1 - fm) / 2;
    return c;
}

/* does x (and y) satisfy L = R?  approx: x was rounded, so look for a sign change */
static int sat(float x, float y, int approx) {
    float l = side(L, x, y), r = side(R, x, y), f = l - r;
    if (isnan(f)) return 0;
    if (fabsf(f) <= 2e-5f * (1 + fabsf(l) + fabsf(r))) return 1;
    if (approx) {
        float h = 6e-4f + 1e-5f * fabsf(x);
        float a = F(x - h, y), b = F(x + h, y);
        return !isnan(a) && !isnan(b) && (a <= 0) != (b <= 0);
    }
    return 0;
}

static void expect_sat(float x, float y, int approx) {
    bad(!sat(x, y, approx));
}

static float deriv(const char *f, float x) {
    float h = 0.01f;
    float a = g_eval(f, x + h, 0), b = g_eval(f, x - h, 0);
    float c = g_eval(f, x + 2 * h, 0), d = g_eval(f, x - 2 * h, 0);
    return (8 * (a - b) - (c - d)) / (12 * h);
}

static void expect_d(float got, const char *f, float x) {
    float d = deriv(f, x), tol = 6e-4f + 2e-4f * fabsf(d) + 1e-5f * fabsf(g_eval(f, x, 0));
    bad(isnan(got) || isnan(d) || fabsf(got - d) > tol);
}

static const float tpt[3] = {0.37f, 1.13f, 2.29f};
static const float tpt_neg[3] = {-0.61f, 0.37f, 1.13f};

/* two expressions in x agree at the test points (points where both are undefined are skipped) */
static void same_fn(const char *f, const char *g, int pos_only) {
    int i;
    for (i = 0; i < 3; i++) {
        float x = pos_only ? tpt[i] : tpt_neg[i], a = g_eval(f, x, 0), b = g_eval(g, x, 0);
        if (isnan(a) && isnan(b)) continue;
        bad(!(fabsf(a - b) <= 1e-4f * (1 + fabsf(b))));
    }
}

static int has(const char *s, const char *w) { return strstr(s, w) != 0; }
static int starts(const char *s, const char *w) { return strncmp(s, w, strlen(w)) == 0; }

/* the part of the answer after its last = */
static const char *after_eq(const char *s) {
    const char *p = strrchr(s, '=');
    return p ? p + 1 : s;
}

static float answer(int *approx) {
    const char *p = after_eq(A);
    return val(p, (int)strlen(p), approx);
}

/* ---- topics -------------------------------------------------------------------------- */
/* answer "v=value" (or v approx value) for an equation in v */
static void t_equation(void) {
    int v = A[0], ap;
    float x, l;
    char b[3];
    if (!isal(v) || (A[1] != '=' && (uint8_t)A[1] != CH_APPROX)) return;
    x = val(A + 2, (int)strlen(A + 2), &ap);
    ap |= (uint8_t)A[1] == CH_APPROX;
    to_x(T, P, v);
    if (split_rel(T) != '=') return;
    expect_sat(x, 0, ap);
    l = side(L, x, 0);
    b[0] = (char)v; b[1] = '='; b[2] = 0;
    put(b);
    putf(x);
    if (fails) {
        put(" gives ");
        putf(l);
        put(" and ");
        putf(side(R, x, 0));
    } else {
        put(": both sides = ");
        putf(l);
    }
}

static int holds(int rel, float l, float r) {
    switch (rel) {
        case '<': return l < r;
        case '>': return l > r;
        case CH_LE: return l <= r;
        case CH_GE: return l >= r;
    }
    return 0;
}

static void t_ineq(void) {
    int v = A[0], rel, rel2 = (uint8_t)A[1], up;
    float b, t;
    char nm[2];
    nm[0] = (char)v; nm[1] = 0;
    to_x(T, P, v);
    rel = split_rel(T);
    if (!rel || rel == '=' || !isal(v)) return;
    b = val(A + 2, (int)strlen(A + 2), 0);
    up = rel2 == '>' || rel2 == CH_GE;
    expect_sat(b, 0, 0);
    t = up ? b + 1 : b - 1;
    bad(!holds(rel, side(L, t, 0), side(R, t, 0)));
    bad(holds(rel, side(L, 2 * b - t, 0), side(R, 2 * b - t, 0)));
    bad((rel == CH_LE || rel == CH_GE) != (rel2 == CH_LE || rel2 == CH_GE));
    put(nm); put("="); putf(b); put(" is the edge, "); put(nm); put("="); putf(t);
    verdict(0);
}

static void t_sys(void) {
    float x, y;
    int k, ax, ay;
    if (!get(A, "x", &x, &ax) || !get(A, "y", &y, &ay)) return;
    for (k = 0; k < 2; k++) {
        if (!part(P, k, T) || split_rel(T) != '=') return;
        expect_sat(x, y, ax || ay);
    }
    verdict(1);
}

static void t_slope(void) {
    float xs[2], ys[2], m;
    int i, vert = starts(A, "x=");
    const char *line = A + 2;
    float xv = vert ? val(line, (int)strlen(line), 0) : 0;
    if (!vert && !starts(A, "y=")) return;
#define LINE(x) (vert ? NAN : g_eval(line, (x), 0))
    if (starts(P, "m=")) {
        int n = vlen(P + 2);
        m = val(P + 2, n, 0);
        if (pts(P + 2 + n, xs, ys, 1) != 1 || vert) return;
        expect(LINE(xs[0]), ys[0]);
        expect(LINE(xs[0] + 1) - LINE(xs[0]), m);
        verdict(2);
        if (!fails) putf(m);
    } else if (P[0] == '(') {
        if (pts(P, xs, ys, 2) != 2) return;
        for (i = 0; i < 2; i++) {
            if (vert) expect(xs[i], xv);
            else expect(LINE(xs[i]), ys[i]);
        }
        verdict(3);
    } else {
        strcpy(T, P);
        if (split_rel(T) != '=' || vert) return;
        for (i = 0; i < 2; i++) expect_sat((float)i, LINE((float)i), 0);
        verdict(4);
    }
#undef LINE
}

static void t_same(int pos_only) {
    if (has(A, "prime")) return;
    same_fn(P, A, pos_only);
    verdict(5);
}

static void t_quad(void) {
    float xs[1], ys[1];
    if (starts(P, "vertex")) {
        const char *f = P + 6;
        float h, k;
        if (pts(A, xs, ys, 1) != 1) return;
        h = xs[0];
        k = ys[0];
        expect(g_eval(f, h, 0), k);
        expect(g_eval(f, h - 1, 0), g_eval(f, h + 1, 0));
        verdict(6);
        return;
    }
    if (split_rel(P) != '=') return;
    if (has(A, "no real")) {
        float a, b, c = qcoef(&a, &b);
        bad(!(b * b - 4 * a * c < 0));
        verdict(7);
        return;
    }
    {
        int k, n = 0, round = 0;
        float x[2];
        for (k = 0; k < 2; k++) {
            int ap;
            if (!part(A, k, T)) break;
            if (!isal(T[0]) || (T[1] != '=' && (uint8_t)T[1] != CH_APPROX)) return;
            x[k] = val(T + 2, (int)strlen(T + 2), &ap);
            ap |= (uint8_t)T[1] == CH_APPROX;
            round |= ap;
            expect_sat(x[k], 0, ap);
            n++;
        }
        if (n == 2) {
            /* the roots must also add up to -b/a (so one root twice is caught) */
            float a, b;
            qcoef(&a, &b);
            if (a != 0) bad(fabsf(x[0] + x[1] + b / a) > (round ? 2e-3f : 1e-4f) * (1 + fabsf(b / a)));
        }
        verdict(17);
        if (!fails && n < 2) strcpy(how, "the root gives 0");
    }
}

static void t_expo(void) {
    if (strchr(P, '=')) { t_equation(); return; }
    if (has(P, "x")) { t_same(1); return; }
    {
        int ap;
        float want = ev(P);
        { float got_ = answer(&ap); expect_r(got_, want, ap); }
        put("recomputed: ");
        putf(want);
    }
}

/* f(x)=..,g(x)=..,query */
static char defs[2][N];
static char names[2];
static float fq(const char *q, int n) {
    int i;
    if (n > 3 && q[1] == '(' && q[n - 1] == ')')
        for (i = 0; i < 2; i++)
            if (names[i] == q[0]) return g_eval(defs[i], fq(q + 2, n - 3), 0);
    if (n >= N) return NAN;
    memcpy(T, q, (size_t)n);
    T[n] = 0;
    return ev(T);
}

static void t_func(void) {
    int k, nd = 0;
    static char q[N];
    q[0] = 0;
    for (k = 0; k < 4 && part(P, k, L); k++) {
        if (L[1] == '(' && L[2] == 'x' && L[3] == ')' && L[4] == '=' && nd < 2) {
            names[nd] = L[0];
            strcpy(defs[nd++], L + 5);
        } else {
            strcpy(q, L);
        }
    }
    if (!nd || !q[0]) return;
    if (!strcmp(q, "inverse")) {
        const char *inv = after_eq(A);
        float t;
        bad(!starts(A, "f^-1(x)="));
        for (t = -1; t < 3; t += 1.5f) expect(g_eval(defs[0], g_eval(inv, t, 0), 0), t);
        verdict(8);
        return;
    }
    {
        int ap;
        float want = fq(q, (int)strlen(q));
        /* "f(3)=..." must name the same input */
        if (strchr(A, '=')) {
            bad(strncmp(A, q, strlen(q)) || A[strlen(q)] != '=');
        }
        { float got_ = answer(&ap); expect_r(got_, want, ap); }
        put("recomputed: ");
        put(q);
        put(" = ");
        putf(want);
    }
}

/* ---- formula rules ---------------------------------------------------------------------
 * For a problem that matches `match` ('^' = starts with, else contains; 0 = any), the
 * answer's `key` (0: the part after the last '=') must equal `f`.  A..F in f are the
 * numbers in the problem in order (vars "#"), the values of the named keys ("a,hyp"),
 * or the value after the first n characters ("@3").  A rule is skipped when a value it
 * needs is missing, so each problem form picks out its own rules. */
#define R_LOOSE 1   /* the answer came from acos in float: allow 0.003 */
#define R_ROUND 2   /* the answer is always rounded */
#define R_CALC  4   /* f is for the exact calculator (L = the numbers in the problem) */


/* the exact calculator (the same one the model's tool calls use), L = the problem's numbers */
static char cbuf[48];
static float calc(const char *expr) {
    calc_eval(expr, P, cbuf, sizeof cbuf);
    return ev(cbuf);
}

static int load_vars(const char *spec) {
    float v[6];
    int k = 0, n;
    if (!spec) return 1;
    if (*spec == '#') {
        n = nums(P, v, 6);
        for (k = 0; k < 6; k++) g_var[k] = k < n ? v[k] : 0;
        return n > 0;
    }
    if (*spec == '@') {
        const char *q = P + (spec[1] - '0');
        g_var[0] = val(q, (int)strlen(q), 0);
        return !isnan(g_var[0]);
    }
    while (*spec) {
        char key[16];
        int i = 0;
        while (*spec && *spec != ',' && i < 15) key[i++] = *spec++;
        key[i] = 0;
        if (*spec) spec++;
        if (!get(P, key, &g_var[k++], 0)) return 0;
    }
    return 1;
}

static void t_rules(int topic) {
    int i;
    float want = NAN;
    for (i = TX_RULES; i < TX_RULES + TX_RULES_N; i += 5) {
        /* head: topic + 'A', flags + '0'; then match, vars, key, formula ("" = none) */
        const char *h = tx(i), *m = tx(i + 1), *vars = tx(i + 2), *key = tx(i + 3), *f = tx(i + 4), *p;
        int fl = h[1] - '0', ap, ok;
        float got, w;
        if (h[0] - 'A' != topic) continue;
        if (*m && !(*m == '^' ? starts(P, m + 1) : has(P, m))) continue;
        p = *key ? find_key(A, key) : after_eq(A);
        if (!p || !load_vars(*vars ? vars : 0)) continue;
        w = fl & R_CALC ? calc(f) : ev(f);
        if (isnan(w) || (topic == 16 && fabsf(w) > 1e5f)) continue;   /* tan 90 */
        got = val(p, *key ? vlen(p) : (int)strlen(p), &ap);
        ok = fl & R_LOOSE ? fabsf(got - w) < 3e-3f : near_r(got, w, ap || (fl & R_ROUND));
        bad(!ok);
        want = w;
    }
    if (checks) {
        put(fails ? "the formula gives " : "recomputed: ");
        putf(want);
    }
}

static void t_pyth(const char *raw) {
    float v[3], t;
    if (has(raw, "right triangle?")) {
        int right;
        if (nums(P, v, 3) != 3) return;
        if (v[0] > v[2]) { t = v[0]; v[0] = v[2]; v[2] = t; }
        if (v[1] > v[2]) { t = v[1]; v[1] = v[2]; v[2] = t; }
        right = fabsf(v[0] * v[0] + v[1] * v[1] - v[2] * v[2]) < 1e-3f * v[2] * v[2];
        bad(right != starts(A, "yes"));
        put("a^2+b^2 vs c^2: ");
        put(right ? "equal" : "not equal");
        return;
    }
    if (!g_wordy(raw)) t_rules(9);
}

static void t_dist(void) {
    float xs[2], ys[2], mx[1], my[1];
    const char *m;
    if (pts(P, xs, ys, 2) != 2) return;
    {
        const char *d = find_key(A, "d");
        int ap;
        if (d) {
            float got = val(d, vlen(d), &ap);
            expect_r(got, sqrtf((xs[1] - xs[0]) * (xs[1] - xs[0]) + (ys[1] - ys[0]) * (ys[1] - ys[0])), ap);
        }
    }
    if ((m = strstr(A, "midpoint")) != 0) {
        if (pts(m, mx, my, 1) != 1) mx[0] = my[0] = NAN;
        expect(mx[0], (xs[0] + xs[1]) / 2);
        expect(my[0], (ys[0] + ys[1]) / 2);
    }
    verdict(10);
}



static void t_seq(void) {
    float t[3], d, r, want, got;
    int k, nt, ap;
    static char last[N];
    for (k = 0; k < 3; k++) {
        if (!part(P, k, T)) return;
        t[k] = ev(T);
        if (isnan(t[k])) return;
    }
    if (!part(P, 3, last) || (last[0] != 'a' && last[0] != 's')) return;
    nt = (int)ev(last + 1);
    if (nt < 1) return;
    d = t[1] - t[0];
    r = t[0] != 0 ? t[1] / t[0] : 0;
    if (fabsf(t[2] - t[1] - d) < 1e-4f * (1 + fabsf(d))) {
        want = last[0] == 'a' ? t[0] + (float)(nt - 1) * d : (float)nt * (2 * t[0] + (float)(nt - 1) * d) / 2;
        put("arithmetic, d=");
        putf(d);
    } else {
        float rn = powf(r, (float)nt);
        want = last[0] == 'a' ? t[0] * powf(r, (float)(nt - 1)) : t[0] * (1 - rn) / (1 - r);
        put("geometric, r=");
        putf(r);
    }
    if (!get(A, last, &got, &ap)) got = NAN;   /* answered a different term */
    expect_r(got, want, ap);
    put(": ");
    putf(want);
}


static void t_vec(void) {
    float xs[2], ys[2], m0;
    int n = pts(P, xs, ys, 2);
    if (n < 1) return;
    m0 = sqrtf(xs[0] * xs[0] + ys[0] * ys[0]);
    if (starts(P, "dot") || P[0] == '|' || starts(P, "angle")) { t_rules(19); return; }
    {
        float wx, wy, gx[1], gy[1];
        if (starts(P, "unit")) { wx = xs[0] / m0; wy = ys[0] / m0; }
        else if (n == 2 && has(P, ")+(")) { wx = xs[0] + xs[1]; wy = ys[0] + ys[1]; }
        else if (n == 2 && has(P, ")-(")) { wx = xs[0] - xs[1]; wy = ys[0] - ys[1]; }
        else if (n == 1 && P[0] != '(') {
            float k = val(P, (int)(strchr(P, '(') - P), 0);
            if (strchr(P, '(') == P + 1 && P[0] == '-') k = -1;
            wx = k * xs[0];
            wy = k * ys[0];
        } else return;
        if (pts(A, gx, gy, 1) != 1) gx[0] = gy[0] = NAN;
        expect(gx[0], wx);
        expect(gy[0], wy);
        put("recomputed: (");
        putf(wx);
        put(",");
        putf(wy);
        put(")");
    }
}

static void t_lim(void) {
    float a = 0, got, want;
    int ap, inf = 0;
    const char *f;
    if (!part(P, 0, L) || L[0] != 'x' || L[1] != '=') return;
    f = P + strlen(L) + 1;
    if (!strcmp(L + 2, "inf")) inf = 1;
    else a = ev(L + 2);
    if (!strcmp(A, "inf") || !strcmp(A, "-inf")) {
        float s = A[0] == '-' ? -1.0f : 1.0f;
        float f3 = g_eval(f, 1e3f, 0) * s, f4 = g_eval(f, 1e4f, 0) * s;
        bad(!inf || !(f4 > 100 && f4 > 2 * f3));
        verdict(11);
        return;
    }
    if (has(A, "not exist")) {
        float l = g_eval(f, a - 1e-3f, 0), r = g_eval(f, a + 1e-3f, 0);
        bad(inf || !(fabsf(l) > 300 || fabsf(r) > 300));
        verdict(12);
        if (!fails) putf(a);
        return;
    }
    got = answer(&ap);
    if (inf) {
        want = g_eval(f, 1e4f, 0);
        bad(!(fabsf(got - want) < 5e-3f + 1e-3f * fabsf(got)));
        put("f(10000) = ");
    } else {
        const float h = 0.004f;
        want = (g_eval(f, a - h, 0) + g_eval(f, a + h, 0)) / 2;
        bad(!(fabsf(got - want) < 2e-3f + 1e-3f * fabsf(got)));
        put("near x=");
        putf(a);
        put(", f -> ");
    }
    putf(want);
}

static const char *fn_part(const char *d) {
    if (starts(d, "y=")) return d + 2;
    if (d[0] && d[1] == '(' && d[2] && d[3] == ')' && d[4] == '=') return d + 5;
    return d;
}

static void t_deriv(void) {
    static char at[N];
    const char *f;
    if (!part(P, 0, R)) return;
    f = fn_part(R);
    if (part(P, 1, at)) {
        int ap;
        float x0;
        if (at[0] != 'x' || at[1] != '=') return;
        x0 = ev(at + 2);
        expect_d(answer(&ap), f, x0);
        verdict(13);
        putf(deriv(f, x0));
        return;
    }
    {
        const char *d = after_eq(A);
        int i, pos = has(f, "ln(") || has(f, "log(") || has(f, "sqrt") || strchr(f, CH_SQRT);
        for (i = 0; i < 3; i++) {
            float x = pos ? tpt[i] : tpt_neg[i];
            float g = g_eval(d, x, 0);
            if (isnan(g) && isnan(deriv(f, x))) continue;
            expect_d(g, f, x);
        }
        verdict(14);
    }
}

static void t_integ(void) {
    static char sa[N], sb[N];
    const char *f;
    if (!part(P, 0, R)) return;
    f = R;
    if (part(P, 1, sa) && part(P, 2, sb)) {
        float a = ev(sa), b = ev(sb), h, s, got;
        int i, ap;
        const int n = 64;
        if (isnan(a) || isnan(b)) return;
        got = answer(&ap);
        h = (b - a) / n;
        s = g_eval(f, a, 0) + g_eval(f, b, 0);
        for (i = 1; i < n; i++) s += (float)(i & 1 ? 4 : 2) * g_eval(f, a + h * (float)i, 0);
        s *= h / 3;
        bad(!(fabsf(got - s) <= 2e-3f + 2e-5f * fabsf(s)));
        put("numeric area = ");
        putf(s);
        return;
    }
    {
        size_t n;
        int i;
        strcpy(L, A);
        n = strlen(L);
        if (n > 2 && L[n - 2] == '+' && L[n - 1] == 'c') L[n - 2] = 0;
        for (i = 0; i < 3; i++) expect_d(g_eval(f, tpt_neg[i], 0), L, tpt_neg[i]);
        verdict(15);
    }
}

static void t_tang(void) {
    static char at[N];
    float a, fa, m;
    const char *line;
    if (!part(P, 0, R) || !part(P, 1, at) || at[0] != 'x' || at[1] != '=' || !starts(A, "y=")) return;
    a = ev(at + 2);
    line = A + 2;
    fa = g_eval(R, a, 0);
    m = deriv(R, a);
    expect(g_eval(line, a, 0), fa);
    expect_d(g_eval(line, a + 1, 0) - g_eval(line, a, 0), R, a);
    put("touches at (");
    putf(a);
    put(",");
    putf(fa);
    put("), slope ");
    putf(m);
}


static void t_desc(void) {
    const char *m;
    t_rules(24);
    how[0] = 0;
    if ((m = find_key(A, "mode")) != 0) {
        /* the mode list runs up to the next "key=" */
        const char *e = m;
        size_t n;
        for (; *e; e++) {
            const char *q = e + 1;
            if (*e != ',') continue;
            while (isal(*q)) q++;
            if (q > e + 1 && *q == '=') break;
        }
        n = (size_t)(e - m);
        calc_eval("mode(L)", P, cbuf, sizeof cbuf);
        bad(n != strlen(cbuf) || strncmp(m, cbuf, n));
    }
    verdict(16);
}



int chk_answer(int topic, const char *prompt, const char *ans, char *how_out) {
    how = how_out;
    how[0] = 0;
    checks = fails = 0;
    tidy(P, prompt);
    tidy(A, ans);
    if (!A[0]) return CK_SKIP;
    if (topic != 9 && topic != 24 && topic != 26 && g_wordy(prompt)) return CK_SKIP;
    if (topic == 26 && strchr(P, '?')) return CK_SKIP;
    switch (topic) {
        case 0: case 14: t_equation(); break;
        case 1: t_ineq(); break;
        case 2: t_sys(); break;
        case 3: t_slope(); break;
        case 4: case 5: t_same(0); break;
        case 6: t_quad(); break;
        case 7: t_expo(); break;
        case 8: t_func(); break;
        case 9: t_pyth(prompt); break;
        case 10: case 11: case 13: t_rules(topic); break;
        case 12: t_dist(); break;
        case 15: case 25: case 26: t_rules(topic); break;
        case 16: {   /* "cos(194)~0.97": the part before ~ must be the question itself */
            const char *q = strchr(A, (char)CH_APPROX);
            t_rules(16);
            if (q && q != A) {
                bad((size_t)(q - A) != strlen(P) || strncmp(A, P, strlen(P)));
            }
            break;
        }
        case 17: t_seq(); break;
        case 18: t_rules(18); break;
        case 19: t_vec(); break;
        case 20: t_lim(); break;
        case 21: t_deriv(); break;
        case 22: t_integ(); break;
        case 23: t_tang(); break;
        case 24: t_desc(); break;
    }
    if (!checks) { how[0] = 0; return CK_SKIP; }
    return fails ? CK_BAD : CK_OK;
}
