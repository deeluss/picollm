/* Graph specs: turn a problem (and the model's answer) into curves, points
 * and shading.  Includes a small float expression evaluator in x and y with
 * calculator-style implicit multiplication (3x, 2(x+1), 3/2x^4 = (3/2)x^4). */
#include <math.h>
#include <string.h>

#include "charset.h"
#include "gspec.h"

#define PI_F 3.14159265f

/* ---- evaluator ------------------------------------------------------------------ */
typedef struct {
    const char *s;
    int i, err;
    float x, y;
} ev_t;

static float e_expr(ev_t *e);
static float e_unary(ev_t *e);

static int pk(ev_t *e) {
    while (e->s[e->i] == ' ') e->i++;
    return (unsigned char)e->s[e->i];
}

static int eat(ev_t *e, int c) {
    if (pk(e) == c) { e->i++; return 1; }
    return 0;
}

static int starts(ev_t *e, const char *w) {
    size_t n = strlen(w);
    pk(e);
    return strncmp(e->s + e->i, w, n) == 0 && e->s[e->i + n] == '(';
}

static const char *const FN[] = {"asin", "acos", "atan", "sqrt", "sin", "cos", "tan", "log", "exp",
                                 "abs", "ln", 0};

static float call_fn(int f, float a, float b, int nargs) {
    switch (f) {
        case 0: return asinf(a);
        case 1: return acosf(a);
        case 2: return atanf(a);
        case 3: return a < 0 ? NAN : sqrtf(a);
        case 4: return sinf(a);
        case 5: return cosf(a);
        case 6: return tanf(a);
        case 7:
            if (nargs == 2) return (a <= 0 || b <= 0) ? NAN : logf(b) / logf(a);
            return a <= 0 ? NAN : log10f(a);
        case 8: return expf(a);
        case 9: return fabsf(a);
        case 10: return a <= 0 ? NAN : logf(a);
    }
    return NAN;
}

static float e_primary(ev_t *e) {
    int c = pk(e);
    if ((c >= '0' && c <= '9') || c == '.') {
        float v = 0, scale = 0;
        int any = 0;
        while ((c = e->s[e->i]) && ((c >= '0' && c <= '9') || c == '.')) {
            if (c == '.') { if (scale) break; scale = 1; }
            else {
                v = v * 10 + (float)(c - '0');
                if (scale) scale *= 10;
                any = 1;
            }
            e->i++;
        }
        if (!any) e->err = 1;
        return scale ? v / scale : v;
    }
    if (eat(e, '(')) {
        float v = e_expr(e);
        if (!eat(e, ')')) e->err = 1;
        return v;
    }
    if (eat(e, '|')) {
        float v = e_expr(e);
        if (!eat(e, '|')) e->err = 1;
        return fabsf(v);
    }
    if (eat(e, CH_PI)) return PI_F;
    if (eat(e, CH_SQRT)) {
        float v = e_unary(e);
        return v < 0 ? NAN : sqrtf(v);
    }
    {
        int f;
        for (f = 0; FN[f]; f++) {
            if (starts(e, FN[f])) {
                float a, b = 0;
                int n = 1;
                e->i += (int)strlen(FN[f]) + 1;
                a = e_expr(e);
                if (eat(e, ',')) { b = e_expr(e); n = 2; }
                if (!eat(e, ')')) e->err = 1;
                return call_fn(f, a, b, n);
            }
        }
    }
    if (eat(e, 'x')) return e->x;
    if (eat(e, 'y')) return e->y;
    if (eat(e, 'e')) return 2.7182818f;
    e->err = 1;
    return NAN;
}

static float e_power(ev_t *e) {
    float v = e_primary(e);
    if (eat(e, '^')) {
        float p = e_unary(e);
        if (v < 0 && p != floorf(p)) return NAN;
        if (v == 0 && p < 0) return NAN;
        v = powf(v, p);
    }
    return v;
}

static float e_unary(ev_t *e) {
    if (eat(e, '-')) return -e_unary(e);
    if (eat(e, '+')) return e_unary(e);
    return e_power(e);
}

static int implicit_next(ev_t *e) {
    int c = pk(e);
    if (c == 'x' || c == 'y' || c == '(' || c == CH_PI || c == CH_SQRT) return 1;
    if (c >= 'a' && c <= 'z') return 1;   /* function names, e */
    return 0;
}

static float e_term(ev_t *e) {
    float v = e_unary(e);
    for (;;) {
        if (e->err) return NAN;
        if (eat(e, '*')) v *= e_unary(e);
        else if (eat(e, '/')) {
            float d = e_unary(e);
            v = d == 0 ? NAN : v / d;
        } else if (implicit_next(e)) v *= e_power(e);
        else return v;
    }
}

static float e_expr(ev_t *e) {
    float v = e_term(e);
    for (;;) {
        if (e->err) return NAN;
        if (eat(e, '+')) v += e_term(e);
        else if (eat(e, '-')) v -= e_term(e);
        else return v;
    }
}

float g_eval(const char *s, float x, float y) {
    ev_t e;
    float v;
    e.s = s; e.i = 0; e.err = 0; e.x = x; e.y = y;
    v = e_expr(&e);
    if (e.err || pk(&e) != 0) return NAN;
    if (isinf(v)) return NAN;
    return v;
}

float g_curve(const gspec *g, int c, float x) {
    if (!g->implicit[c]) return g_eval(g->cexp[c], x, 0);
    {
        /* "L=R" linear in y:  y = -F(x,0) / (F(x,1) - F(x,0)) */
        const char *s = g->cexp[c];
        const char *eq = strchr(s, '=');
        static char L[G_EXPR];
        float f0, f1;
        size_t n;
        if (!eq) return NAN;
        n = (size_t)(eq - s);
        if (n >= sizeof L) return NAN;
        memcpy(L, s, n);
        L[n] = 0;
        f0 = g_eval(L, x, 0) - g_eval(eq + 1, x, 0);
        f1 = g_eval(L, x, 1) - g_eval(eq + 1, x, 1);
        if (isnan(f0) || isnan(f1) || fabsf(f1 - f0) < 1e-9f) return NAN;
        return -f0 / (f1 - f0);
    }
}

/* ---- text helpers ------------------------------------------------------------------ */
void g_fmt(float v, char *out) {
    char t[16];
    long ip;
    int fp, n = 0, neg;
    if (isnan(v)) { strcpy(out, "?"); return; }
    neg = v < 0;
    if (neg) v = -v;
    if (v >= 100000.0f) {
        ip = (long)(v + 0.5f);
        fp = 0;
    } else {
        long t3 = (long)(v * 1000.0f + 0.5f);
        ip = t3 / 1000;
        fp = (int)(t3 % 1000);
    }
    if (ip == 0 && fp == 0) neg = 0;
    if (neg) *out++ = '-';
    do { t[n++] = (char)('0' + ip % 10); ip /= 10; } while (ip);
    while (n) *out++ = t[--n];
    if (fp) {
        *out++ = '.';
        *out++ = (char)('0' + fp / 100);
        if (fp % 100) {
            *out++ = (char)('0' + fp / 10 % 10);
            if (fp % 10) *out++ = (char)('0' + fp % 10);
        }
    }
    *out = 0;
}

static void cpy(char *d, const char *s, size_t n) {
    strncpy(d, s, n - 1);
    d[n - 1] = 0;
}

/* split at top-level separators (outside parentheses) */
static int split_top(const char *s, char sep, char out[][G_EXPR], int max) {
    int n = 0, depth = 0, k = 0;
    for (;; s++) {
        char c = *s;
        if (c == '(') depth++;
        if (c == ')') depth--;
        if ((c == sep && depth == 0) || c == 0) {
            if (n < max) {
                out[n][k < G_EXPR ? k : G_EXPR - 1] = 0;
                n++;
            }
            k = 0;
            if (!c) break;
            continue;
        }
        if (n < max && k < G_EXPR - 1) out[n][k] = c;
        k++;
    }
    return n;
}

/* top-level relation: returns its char and position, or 0 */
static int find_rel(const char *s, int *pos) {
    int depth = 0, i;
    for (i = 0; s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '(') depth++;
        else if (c == ')') depth--;
        else if (depth == 0 && (c == '=' || c == '<' || c == '>' || c == CH_LE || c == CH_GE)) {
            *pos = i;
            return c;
        }
    }
    return 0;
}

static const char *after_eq(const char *s) {
    const char *p = strrchr(s, '=');
    return p ? p + 1 : s;
}

static int has_x(const char *s) {
    const char *p;
    for (p = s; *p; p++) {
        if (*p == 'x') {
            /* "exp(" contains an x that is not the variable */
            if (p > s && p[-1] == 'e' && p[1] == 'p') continue;
            return 1;
        }
    }
    return 0;
}

/* word problems contain real words; math prompts only contain these names */
static int has_words(const char *s) {
    static const char *const known[] = {"sin", "cos", "tan", "asin", "acos", "atan", "log", "exp",
                                        "abs", "sqrt", "vertex", "inverse", "rad", "deg", "ncr",
                                        "npr", "unit", "dot", "angle", "inf", "mean", "find", "side",
                                        "hyp", "opp", "adj", "area", 0};
    int words = 0;
    while (*s) {
        if (*s >= 'a' && *s <= 'z') {
            const char *w = s;
            size_t n;
            int i, ok = 0;
            while (*s >= 'a' && *s <= 'z') s++;
            n = (size_t)(s - w);
            if (n < 3) continue;
            for (i = 0; known[i]; i++)
                if (strlen(known[i]) == n && !strncmp(known[i], w, n)) ok = 1;
            if (!ok) words++;
        } else {
            s++;
        }
    }
    return words >= 2;
}

static int add_curve(gspec *g, const char *expr, int implicit, int col, const char *label) {
    int c = g->ncurve;
    if (c >= G_MAXC || !*expr) return -1;
    cpy(g->cexp[c], expr, G_EXPR);
    g->implicit[c] = (uint8_t)implicit;
    g->ccol[c] = (uint8_t)col;
    cpy(g->clabel[c], label ? label : expr, sizeof g->clabel[c]);
    g->ncurve++;
    return c;
}

static void add_pt(gspec *g, float x, float y, int open) {
    if (g->npts >= G_MAXP || isnan(x) || isnan(y)) return;
    g->px[g->npts] = x;
    g->py[g->npts] = y;
    g->popen[g->npts] = (uint8_t)open;
    g->npts++;
}

static void add_seg(gspec *g, float x0, float y0, float x1, float y1, int arrow) {
    if (g->nseg >= G_MAXSEG) return;
    g->sx0[g->nseg] = x0; g->sy0[g->nseg] = y0;
    g->sx1[g->nseg] = x1; g->sy1[g->nseg] = y1;
    g->sarrow[g->nseg] = (uint8_t)arrow;
    g->nseg++;
}

/* parse "(a,b)" pairs anywhere in s */
static int parse_points(const char *s, float *xs, float *ys, int max) {
    int n = 0;
    while (*s && n < max) {
        const char *o = strchr(s, '('), *c, *m;
        static char a[G_EXPR], b[G_EXPR];
        size_t la, lb;
        if (!o) break;
        c = strchr(o, ')');
        m = strchr(o, ',');
        if (!c || !m || m > c) { s = o + 1; continue; }
        la = (size_t)(m - o - 1);
        lb = (size_t)(c - m - 1);
        if (la >= sizeof a || lb >= sizeof b) break;
        memcpy(a, o + 1, la); a[la] = 0;
        memcpy(b, m + 1, lb); b[lb] = 0;
        xs[n] = g_eval(a, 0, 0);
        ys[n] = g_eval(b, 0, 0);
        if (!isnan(xs[n]) && !isnan(ys[n])) n++;
        s = c + 1;
    }
    return n;
}

static void strip_c(char *s) {
    size_t n = strlen(s);
    if (n > 2 && s[n - 2] == '+' && s[n - 1] == 'c') s[n - 2] = 0;
}

/* an equation in t, a, n, ... becomes an equation in x (single-letter variables only) */
static void norm_var(char *s) {
    int i, v = 0;
    if (has_x(s)) return;
    for (i = 0; s[i]; i++) {
        int c = s[i], prev = i ? s[i - 1] : 0, next = s[i + 1];
        int isol = c >= 'a' && c <= 'z' && !(prev >= 'a' && prev <= 'z') && !(next >= 'a' && next <= 'z');
        if (isol && c != 'e') {
            if (v && v != c) return;      /* two different variables: leave it */
            v = c;
        }
    }
    if (!v) return;
    for (i = 0; s[i]; i++) {
        int prev = i ? s[i - 1] : 0, next = s[i + 1];
        if (s[i] == v && !(prev >= 'a' && prev <= 'z') && !(next >= 'a' && next <= 'z')) s[i] = 'x';
    }
}

/* equation / inequality / plain expression in x */
static int build_eq(gspec *g, const char *p0) {
    static char p[G_EXPR], L[G_EXPR], R[G_EXPR], lab[24];
    int pos, rel;
    cpy(p, p0, sizeof p);
    norm_var(p);
    rel = find_rel(p, &pos);
    if (!has_x(p)) return 0;
    if (!rel) {
        add_curve(g, p, 0, GC_INK, 0);
        g->mark_roots = 1;
        return 1;
    }
    if (pos >= G_EXPR) return 0;
    memcpy(L, p, (size_t)pos);
    L[pos] = 0;
    cpy(R, p + pos + 1, sizeof R);
    if (rel == '=' && !has_x(R) && g_eval(R, 0, 0) == 0) {
        add_curve(g, L, 0, GC_INK, 0);
        g->mark_roots = 1;
        return 1;
    }
    strcpy(lab, "y=");
    cpy(lab + 2, L, sizeof lab - 2);
    add_curve(g, L, 0, GC_INK, lab);
    cpy(lab + 2, R, sizeof lab - 2);
    add_curve(g, R, 0, GC_ACCENT, lab);
    g->mark_roots = 1;
    if (rel != '=') g->ineq_rel = rel;
    return 1;
}

static int is_list(const char *p) {
    int digits = 0;
    for (; *p; p++) {
        if ((*p >= '0' && *p <= '9') || *p == '.') digits = 1;
        else if (*p != ',' && *p != '-' && *p != ' ') return 0;
    }
    return digits;
}

int g_build(gspec *g, int topic, const char *prompt0, const char *answer) {
    static char clean[128];
    static char part[4][G_EXPR], tmp[G_EXPR];
    const char *prompt = prompt0;
    int np;
    memset(g, 0, sizeof *g);
    g->kind = GK_XY;
    g->xmax = -1;
    if (has_words(prompt0)) {
        /* word problems: only lists of numbers ("test scores: ...") get a plot */
        if (!(topic == 24 && strchr(prompt0, ':'))) return 0;
    } else {
        /* "f(x) = 2x+1 , f(3)" -> "f(x)=2x+1,f(3)"; keep the one space in "vertex ..." */
        int i, k = 0;
        for (i = 0; prompt0[i] && k < (int)sizeof clean - 1; i++) {
            char c = prompt0[i], nx = prompt0[i + 1];
            if (c == ' ') {
                /* keep it only after a word of 2+ letters and before a letter or digit */
                int word = k >= 2 && clean[k - 1] >= 'a' && clean[k - 1] <= 'z' &&
                           clean[k - 2] >= 'a' && clean[k - 2] <= 'z';
                int alnum = (nx >= 'a' && nx <= 'z') || (nx >= '0' && nx <= '9') || nx == '(' ||
                            nx == '-' || (unsigned char)nx >= 0x80;
                if (!(word && alnum)) continue;
            }
            clean[k++] = c;
        }
        clean[k] = 0;
        prompt = clean;
    }
    np = split_top(prompt, ',', part, 4);
    switch (topic) {
        case 0: case 1: case 4: case 5: case 7: case 14:
            return build_eq(g, prompt);
        case 6:   /* quadratics */
            if (!strncmp(prompt, "vertex ", 7)) {
                add_curve(g, prompt + 7, 0, GC_INK, 0);
                g->mark_extremum = 1;
                return 1;
            }
            return build_eq(g, prompt);
        case 2:   /* systems */
            if (np != 2) return 0;
            add_curve(g, part[0], 1, GC_INK, 0);
            add_curve(g, part[1], 1, GC_ACCENT, 0);
            g->mark_roots = 1;
            return 1;
        case 3: { /* slope & lines */
            float xs[2], ys[2];
            if (prompt[0] == '(' || !strncmp(prompt, "m=", 2)) {
                int n = parse_points(prompt, xs, ys, 2), i;
                for (i = 0; i < n; i++) add_pt(g, xs[i], ys[i], 0);
                if (answer && !strncmp(answer, "x=", 2)) {
                    float k = g_eval(answer + 2, 0, 0);
                    add_seg(g, k, -1e4f, k, 1e4f, 0);
                } else if (answer && !strncmp(answer, "y=", 2)) {
                    add_curve(g, answer + 2, 0, GC_INK, answer);
                }
                return g->npts > 0;
            }
            if (!strchr(prompt, 'y')) return 0;
            add_curve(g, prompt, 1, GC_INK, 0);
            return 1;
        }
        case 8: { /* functions */
            if (strncmp(part[0], "f(x)=", 5)) return 0;
            add_curve(g, part[0] + 5, 0, GC_INK, part[0]);
            if (np == 2 && !strcmp(part[1], "inverse")) {
                if (answer && strchr(answer, '='))
                    add_curve(g, after_eq(answer), 0, GC_ACCENT, answer);
                add_curve(g, "x", 0, GC_DIM, "y=x");
                g->equal_aspect = 1;
            } else if (np == 2 && !strncmp(part[1], "f(", 2)) {
                float a;
                cpy(tmp, part[1] + 2, sizeof tmp);
                if (strchr(tmp, ')')) *strchr(tmp, ')') = 0;
                a = g_eval(tmp, 0, 0);
                add_pt(g, a, g_eval(part[0] + 5, a, 0), 0);
            } else if (np == 3 && !strncmp(part[1], "g(x)=", 5)) {
                add_curve(g, part[1] + 5, 0, GC_ACCENT, part[1]);
            }
            return 1;
        }
        case 12: { /* distance & midpoint */
            float xs[2], ys[2];
            if (parse_points(prompt, xs, ys, 2) != 2) return 0;
            add_pt(g, xs[0], ys[0], 0);
            add_pt(g, xs[1], ys[1], 0);
            add_pt(g, (xs[0] + xs[1]) / 2, (ys[0] + ys[1]) / 2, 1);
            add_seg(g, xs[0], ys[0], xs[1], ys[1], 0);
            g->equal_aspect = 1;
            return 1;
        }
        case 16: { /* unit circle */
            const char *o = strchr(prompt, '(');
            float deg = NAN;
            if (!strncmp(prompt, "rad ", 4)) deg = g_eval(prompt + 4, 0, 0);
            else if (!strncmp(prompt, "deg ", 4)) deg = g_eval(prompt + 4, 0, 0) * 180.0f / PI_F;
            else if (o) {
                cpy(tmp, o + 1, sizeof tmp);
                if (strchr(tmp, ')')) *strchr(tmp, ')') = 0;
                deg = g_eval(tmp, 0, 0);
            }
            if (isnan(deg)) return 0;
            g->kind = GK_UNIT;
            g->angle = deg;
            return 1;
        }
        case 17: { /* sequences: plot the terms */
            float t0, t1, t2, d, r;
            int k, n, geo;
            if (np != 4 || (part[3][0] != 'a' && part[3][0] != 's')) return 0;
            t0 = g_eval(part[0], 0, 0); t1 = g_eval(part[1], 0, 0); t2 = g_eval(part[2], 0, 0);
            k = (int)g_eval(part[3] + 1, 0, 0);
            if (isnan(t0) || isnan(t1) || isnan(t2) || k < 1) return 0;
            d = t1 - t0;
            geo = fabsf((t2 - t1) - d) > 1e-6f && t0 != 0;
            r = geo ? t1 / t0 : 0;
            for (n = 1; n <= k && n <= G_MAXP; n++)
                add_pt(g, (float)n, geo ? t0 * powf(r, (float)(n - 1)) : t0 + (n - 1) * d, n == k);
            g->xmin = 0;
            g->xmax = (float)(k < G_MAXP ? k : G_MAXP) + 1;
            return 1;
        }
        case 19: { /* vectors */
            float xs[2], ys[2];
            int n = parse_points(prompt, xs, ys, 2);
            if (n < 1) return 0;
            add_seg(g, 0, 0, xs[0], ys[0], 1);
            if (n == 2) {
                add_seg(g, 0, 0, xs[1], ys[1], 1);
                if (strchr(prompt, '+') || (strchr(prompt, ')') && strchr(prompt, ')')[1] == '-')) {
                    float s = strchr(prompt, '+') ? 1.0f : -1.0f;
                    add_seg(g, 0, 0, xs[0] + s * xs[1], ys[0] + s * ys[1], 1);
                }
            } else if (prompt[0] != '(' && prompt[0] != '|' && strncmp(prompt, "unit", 4)) {
                cpy(tmp, prompt, sizeof tmp);
                if (strchr(tmp, '(')) *strchr(tmp, '(') = 0;
                {
                    float k = g_eval(tmp, 0, 0);
                    if (!isnan(k)) add_seg(g, 0, 0, k * xs[0], k * ys[0], 1);
                }
            } else if (!strncmp(prompt, "unit", 4)) {
                float m = sqrtf(xs[0] * xs[0] + ys[0] * ys[0]);
                if (m > 0) add_seg(g, 0, 0, xs[0] / m, ys[0] / m, 1);
            }
            g->equal_aspect = 1;
            return 1;
        }
        case 20: { /* limits */
            float a, L;
            if (np < 2 || strncmp(part[0], "x=", 2)) return 0;
            cpy(tmp, prompt + strlen(part[0]) + 1, sizeof tmp);
            add_curve(g, tmp, 0, GC_INK, 0);
            if (!strcmp(part[0] + 2, "inf")) return 1;
            a = g_eval(part[0] + 2, 0, 0);
            if (isnan(a)) return 1;
            L = answer ? g_eval(answer, 0, 0) : NAN;
            if (isnan(L)) L = (g_eval(tmp, a - 1e-3f, 0) + g_eval(tmp, a + 1e-3f, 0)) / 2;
            add_pt(g, a, L, 1);
            g->xmin = a - 6;
            g->xmax = a + 6;
            return 1;
        }
        case 21: { /* derivatives */
            add_curve(g, part[0], 0, GC_INK, "f");
            if (np == 2 && !strncmp(part[1], "x=", 2)) {
                float a = g_eval(part[1] + 2, 0, 0);
                add_pt(g, a, g_eval(part[0], a, 0), 0);
            } else if (answer && *answer) {
                add_curve(g, strchr(answer, '=') ? after_eq(answer) : answer, 0, GC_ACCENT, "f'");
            }
            return has_x(part[0]);
        }
        case 22: { /* integrals */
            if (!has_x(part[0])) return 0;
            add_curve(g, part[0], 0, GC_INK, "f");
            if (np == 3) {
                g->shade = 1;
                g->sa = g_eval(part[1], 0, 0);
                g->sb = g_eval(part[2], 0, 0);
                if (answer) {
                    strcpy(g->info, "area = ");
                    cpy(g->info + 7, answer, sizeof g->info - 7);
                }
                g->xmin = g->sa - 2;
                g->xmax = g->sb + 2;
            } else if (answer && *answer) {
                cpy(tmp, answer, sizeof tmp);
                strip_c(tmp);
                add_curve(g, tmp, 0, GC_ACCENT, "F");
            }
            return 1;
        }
        case 23: { /* tangent lines */
            float a;
            if (np != 2 || strncmp(part[1], "x=", 2)) return 0;
            a = g_eval(part[1] + 2, 0, 0);
            add_curve(g, part[0], 0, GC_INK, "f");
            if (answer && !strncmp(answer, "y=", 2)) add_curve(g, answer + 2, 0, GC_ACCENT, answer);
            add_pt(g, a, g_eval(part[0], a, 0), 0);
            g->xmin = a - 6;
            g->xmax = a + 6;
            return 1;
        }
        case 24: case 25: { /* data lists -> dot plot; z-scores -> normal curve */
            const char *lst = strchr(prompt, ':') ? strchr(prompt, ':') + 1 : prompt;
            if (topic == 25 && !strncmp(prompt, "x=", 2) && np == 3) {
                float X = g_eval(part[0] + 2, 0, 0);
                float M = g_eval(part[1] + 5, 0, 0);
                float S = g_eval(part[2] + 3, 0, 0);
                static char m[16], s[16];
                if (isnan(X) || isnan(M) || isnan(S) || S <= 0) return 0;
                g_fmt(M, m);
                g_fmt(S, s);
                strcpy(tmp, "e^(-((x-");
                strcat(tmp, m);
                strcat(tmp, ")/");
                strcat(tmp, s);
                strcat(tmp, ")^2/2)");
                add_curve(g, tmp, 0, GC_INK, "normal");
                g->shade = 1;
                g->sa = M - 4 * S;
                g->sb = X;
                g->xmin = M - 4 * S;
                g->xmax = M + 4 * S;
                add_seg(g, X, 0, X, 1, 0);
                if (answer) cpy(g->info, answer, sizeof g->info);
                return 1;
            }
            {
                static char vals[24][G_EXPR];
                int n, i;
                cpy(tmp, lst, sizeof tmp);
                {
                    char *dot = strstr(tmp, ". ");
                    /* drop a trailing sentence like ". find the mean" */
                    if (dot) *dot = 0;
                }
                if (!is_list(tmp)) return 0;
                n = split_top(tmp, ',', vals, 24);
                g->kind = GK_DOTS;
                for (i = 0; i < n; i++) {
                    float v = g_eval(vals[i], 0, 0);
                    if (!isnan(v)) g->vals[g->nvals++] = v;
                }
                return g->nvals > 0;
            }
        }
    }
    return 0;
}

/* ---- analysis: intersections, vertex, auto window ---------------------------------- */
static float g_diff(const gspec *g, float x) {
    float a = g_curve(g, 0, x);
    if (g->ncurve > 1 && g->ccol[1] != GC_DIM && !g->mark_extremum) return a - g_curve(g, 1, x);
    return a;
}

int g_roots(const gspec *g, float x0, float x1, float *out, int max) {
    const int N = 240;
    int i, n = 0;
    float px = x0, ph = g_diff(g, x0);
    if (!g->mark_roots || g->ncurve < 1) return 0;
    for (i = 1; i <= N && n < max; i++) {
        float x = x0 + (x1 - x0) * i / N, h = g_diff(g, x);
        if (!isnan(h) && !isnan(ph)) {
            if (h == 0) {
                out[n++] = x;
            } else if ((h < 0) != (ph < 0) && ph != 0) {
                float a = px, b = x, ha = ph;
                int k;
                for (k = 0; k < 40; k++) {
                    float m = (a + b) / 2, hm = g_diff(g, m);
                    if (isnan(hm)) break;
                    if ((hm < 0) == (ha < 0)) { a = m; ha = hm; } else b = m;
                }
                {
                    float m = (a + b) / 2, hm = g_diff(g, m), y = g_curve(g, 0, m);
                    /* reject sign flips across an asymptote */
                    if (!isnan(hm) && fabsf(hm) < 1e-2f * (1 + fabsf(y))) {
                        /* snap near-integers so labels read cleanly */
                        float r = floorf(m + 0.5f);
                        if (fabsf(m - r) < 2e-4f) m = r;
                        out[n++] = m;
                    }
                }
            }
        }
        px = x;
        ph = h;
    }
    return n;
}

int g_extremum(const gspec *g, float x0, float x1, float *xe) {
    const int N = 240;
    int i, imin = -1, imax = -1, best;
    float vmin = 1e30f, vmax = -1e30f, a, b;
    for (i = 0; i <= N; i++) {
        float x = x0 + (x1 - x0) * i / N, y = g_curve(g, 0, x);
        if (isnan(y)) continue;
        if (y < vmin) { vmin = y; imin = i; }
        if (y > vmax) { vmax = y; imax = i; }
    }
    if (imin > 0 && imin < N) best = imin;
    else if (imax > 0 && imax < N) best = imax;
    else return 0;
    a = x0 + (x1 - x0) * (best - 1) / N;
    b = x0 + (x1 - x0) * (best + 1) / N;
    for (i = 0; i < 40; i++) {
        float m1 = a + (b - a) / 3, m2 = b - (b - a) / 3;
        float f1 = g_curve(g, 0, m1), f2 = g_curve(g, 0, m2);
        if ((best == imin) ? (f1 < f2) : (f1 > f2)) b = m2; else a = m1;
    }
    *xe = (a + b) / 2;
    {
        float r = floorf(*xe + 0.5f);
        if (fabsf(*xe - r) < 2e-3f) *xe = r;
    }
    return 1;
}

static float kth(float *v, int n, int k) {
    int lo = 0, hi = n - 1;
    while (lo < hi) {
        float piv = v[(lo + hi) / 2];
        int i = lo, j = hi;
        while (i <= j) {
            while (v[i] < piv) i++;
            while (v[j] > piv) j--;
            if (i <= j) { float t = v[i]; v[i] = v[j]; v[j] = t; i++; j--; }
        }
        if (k <= j) hi = j;
        else if (k >= i) lo = i;
        else break;
    }
    return v[k];
}

void g_window(const gspec *g, float *xmin, float *xmax, float *ymin, float *ymax) {
    static float ys[400], keys[48], r[8];
    float lo, hi, span, c;
    int nk = 0, i, n = 0, j;
    if (g->kind == GK_DOTS) {
        lo = 1e30f; hi = -1e30f;
        for (i = 0; i < g->nvals; i++) {
            if (g->vals[i] < lo) lo = g->vals[i];
            if (g->vals[i] > hi) hi = g->vals[i];
        }
        span = hi - lo;
        if (span < 1) span = 1;
        *xmin = lo - span * 0.1f;
        *xmax = hi + span * 0.1f;
        *ymin = 0; *ymax = 1;
        return;
    }
    if (g->xmax > g->xmin) {
        *xmin = g->xmin;
        *xmax = g->xmax;
    } else {
        float xe;
        int nr = g_roots(g, -10, 10, r, 8);
        if (!nr) nr = g_roots(g, -100, 100, r, 8);
        for (i = 0; i < nr; i++) keys[nk++] = r[i];
        if (g->mark_extremum && g_extremum(g, -50, 50, &xe)) keys[nk++] = xe;
        for (i = 0; i < g->npts && nk < 40; i++) keys[nk++] = g->px[i];
        for (i = 0; i < g->nseg && nk < 44; i++) {
            if (fabsf(g->sx0[i]) < 1e3f) keys[nk++] = g->sx0[i];
            if (fabsf(g->sx1[i]) < 1e3f) keys[nk++] = g->sx1[i];
        }
        if (nk) {
            lo = hi = keys[0];
            for (i = 1; i < nk; i++) {
                if (keys[i] < lo) lo = keys[i];
                if (keys[i] > hi) hi = keys[i];
            }
            if (g->nseg && lo > 0) lo = 0;      /* vectors start at the origin */
            if (g->nseg && hi < 0) hi = 0;
            span = (hi - lo) * 1.5f;
            if (span < 10) span = 10;
            c = (lo + hi) / 2;
            *xmin = c - span / 2;
            *xmax = c + span / 2;
        } else {
            *xmin = -5;
            *xmax = 5;
        }
    }
    /* y range from samples (trimmed), points and segments */
    for (j = 0; j < g->ncurve; j++)
        for (i = 0; i <= 120 && n < 400; i++) {
            float y = g_curve(g, j, *xmin + (*xmax - *xmin) * i / 120);
            if (!isnan(y) && fabsf(y) < 1e7f) ys[n++] = y;
        }
    for (i = 0; i < g->npts && n < 400; i++) ys[n++] = g->py[i];
    for (i = 0; i < g->nseg && n < 398; i++) {
        if (fabsf(g->sy0[i]) < 1e3f) ys[n++] = g->sy0[i];
        if (fabsf(g->sy1[i]) < 1e3f) ys[n++] = g->sy1[i];
    }
    if (!n) {
        *ymin = -10; *ymax = 10;
    } else {
        lo = kth(ys, n, n / 12);
        hi = kth(ys, n, n - 1 - n / 12);
        for (i = 0; i < g->npts; i++) {
            if (g->py[i] < lo) lo = g->py[i];
            if (g->py[i] > hi) hi = g->py[i];
        }
        if (g->nseg) {
            if (lo > 0) lo = 0;
            if (hi < 0) hi = 0;
        }
        span = hi - lo;
        if (span < 1e-3f) span = 2;
        /* show the x-axis when it is close */
        if (lo > 0 && lo < span * 0.6f) lo = 0;
        if (hi < 0 && -hi < span * 0.6f) hi = 0;
        span = hi - lo;
        if (span < 1e-3f) span = 2;
        *ymin = lo - span * 0.12f;
        *ymax = hi + span * 0.12f;
    }
    if (g->equal_aspect) {
        /* plot area is 308 x 168 pixels */
        float xr = *xmax - *xmin, yr = *ymax - *ymin, want = xr * 168.0f / 308.0f;
        if (want >= yr) {
            c = (*ymin + *ymax) / 2;
            *ymin = c - want / 2;
            *ymax = c + want / 2;
        } else {
            float wx = yr * 308.0f / 168.0f;
            c = (*xmin + *xmax) / 2;
            *xmin = c - wx / 2;
            *xmax = c + wx / 2;
        }
    }
}
