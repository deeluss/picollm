/* PicoLLM Silver inference engine.
 *
 * The same integer scheme as the CE engine (ce/src/engine.c): int8 per-row weights
 * stored +128, unsigned 8x8 dot products with the zero-point corrections done once
 * per row, uint8 key/value cache with a fixed scale per layer, softmax from an exp
 * table.  Here the weights never sit in RAM: every row is read from the archived
 * model AppVars by the platform (se_rowdot), so the whole engine needs about 22 KB.
 *
 * All working memory is one struct.  On the calculator it sits at a fixed address
 * (SE_MEM_ADDR) so the code reaches it with absolute addressing.                     */
#include <math.h>
#include <stdint.h>
#include <string.h>

#ifdef __Z80
#include "z80compat.h"
#endif
#include "engine_se.h"

#define D   SE_D
#define NL  SE_LAYERS
#define NH  SE_HEADS
#define HD  SE_HD
#define FF  SE_FF
#define CTX SE_CTX
#define V   SE_VOCAB

typedef int32_t acc_t;

enum { M_EMB, M_POS, M_Q, M_K, M_V, M_O, M_UP, M_DN };
#define NMAT (2 + 6 * NL)
#define MAT(kind, l) ((kind) < M_Q ? (kind) : 2 + 6 * (l) + (kind) - M_Q)

/* On the calculator the struct starts at SE_MEM_ADDR ($9D95, user memory) and must put
 * everything the Z80 kernels touch while flash is mapped at $8000-$BFFF (the vectors,
 * the square table, read buffers) at $C000 or above: the keys go first, then padding
 * up to the square table at exactly $C000. */
struct se_mem {
    uint8_t K[NL][CTX][HD];      /* key cache  K[l][t][hd] */
    uint16_t ks[NL][CTX];        /* key sums */
#ifdef SE_MEM_ADDR
    uint8_t pad[0xC000 - SE_MEM_ADDR - NL * CTX * HD - NL * CTX * 2];
    uint8_t qtab[1024];          /* quarter squares for kern.asm, at $C000 */
#endif
    uint8_t Vt[NL][HD][CTX];     /* value cache, transposed */
    /* model header */
    float kscale[NL], vscale[NL];
    uint32_t mat[NMAT];
    uint32_t a_gain, a_toff, a_text;
    uint8_t c2t[256];
    uint8_t a8[FF], q8[HD], wts[CTX];
    uint8_t wtmp[FF];            /* a row that straddles two flash pages */
    uint8_t prm[SE_PRM];
    uint8_t LUT[256];
    char tok[24];
    char expr[160], res[64];
    acc_t asq;                   /* sum of squares of a8 (for se_rowq) */
    int pos;
    /* per-token scratch: the calculator's memory overlays it during a tool call */
    union {
        struct {
            float x[D], buf[FF], qv[NH * HD], kv[HD], vv[HD], att[NH * HD], g[D];
            acc_t sc[CTX];
        } a;
        uint8_t calc[3072];
    } u;
};
#define x   u.a.x
#define buf u.a.buf
#define qv  u.a.qv
#define kv  u.a.kv
#define vv  u.a.vv
#define att u.a.att
#define g   u.a.g
#define sc  u.a.sc

#ifdef SE_MEM_ADDR
#define M (*(struct se_mem *)SE_MEM_ADDR)
#else
static struct se_mem mem_;
#define M mem_
#endif

#ifdef SE_DEBUG
void se_debug(const char *tag, int l, float v);
static float vsum(const float *v, int n) {
    float s = 0;
    int i;
    for (i = 0; i < n; i++) s += v[i] * (float)((i % 7) + 1);
    return s;
}
#define DBG(tag, l, v, n) se_debug(tag, l, vsum(v, n))
#else
#define DBG(tag, l, v, n)
#endif

static float rdf(const uint8_t *p) {
    float f;
    memcpy(&f, p, 4);
    return f;
}

static uint32_t next_row(uint32_t a, uint16_t rl) {
    a += rl;
    if ((uint16_t)a + (uint32_t)rl > SE_CHUNK) a = (a & 0xFFFF0000UL) + 0x10000UL;
    return a;
}

/* address of row j of a matrix (rows restart at offset 0 of a chunk when one would not fit) */
static uint32_t row_addr(int m, uint16_t j, uint16_t cols) {
    uint32_t a = M.mat[m];
    uint16_t rl = cols + SE_PRM, w0 = (uint16_t)a;
    uint16_t n0 = (uint16_t)((SE_CHUNK - w0) / rl), nf;
    if (j < n0) return a + (uint32_t)j * rl;
    j -= n0;
    nf = (uint16_t)(SE_CHUNK / rl);
    return (a & 0xFFFF0000UL) + ((uint32_t)(1 + j / nf) << 16) + (uint32_t)(j % nf) * rl;
}

int se_init(void) {
    uint8_t h[16];
    int i;
    se_read(0, h, 16);
    if (memcmp(h, "PSIL", 4) != 0 || h[4] != 1) return -1;
    if (h[5] != D || h[6] != NL || h[7] != NH || h[8] != HD) return -2;
    se_read(16, M.kscale, 4 * NL);
    se_read(16 + 4 * NL, M.vscale, 4 * NL);
    se_read(16 + 8 * NL, M.mat, 4 * NMAT);
    {
        uint32_t a[4];
        se_read(16 + 8 * NL + 4 * NMAT, a, 16);
        M.a_gain = a[0];
        se_read(a[1], M.c2t, 256);
        M.a_toff = a[2];
        M.a_text = a[3];
    }
    for (i = 0; i < 256; i++) M.LUT[i] = (uint8_t)(255.0f * expf(-(float)i / 16.0f) + 0.5f);
    return 0;
}

const char *se_token_text(uint8_t tok, uint8_t *len) {
    uint16_t off;
    se_read(M.a_toff + 2u * tok, &off, 2);
    se_read(M.a_text + off, M.tok, 1);
    *len = (uint8_t)M.tok[0];
    if (*len > sizeof M.tok - 1) *len = sizeof M.tok - 1;
    se_read(M.a_text + off + 1, M.tok + 1, *len);
    return M.tok + 1;
}

int se_char_ok(uint8_t c) { return M.c2t[c] != 0; }

#ifdef SE_MEM_ADDR
uint8_t *se_qtab(void) { return M.qtab; }
uint8_t *se_wtmp(void) { return M.wtmp; }
uint8_t *se_calc_ram(void) { return M.u.calc; }
#endif
int se_pos(void) { return M.pos; }

/* ---- quantization helpers (as ce/src/engine.c) ---------------------------------- */
static float quant_s(const float *y, int n, uint8_t *a, acc_t *asum) {
    float mx = 0, qs;
    acc_t s = 0;
    int i;
    for (i = 0; i < n; i++) {
        float v = fabsf(y[i]);
        if (v > mx) mx = v;
    }
    if (mx == 0) {
        memset(a, 128, (size_t)n);
        *asum = 128 * (acc_t)n;
        return 0;
    }
    qs = 127.0f / mx;
    for (i = 0; i < n; i++) {
        uint8_t q = (uint8_t)(int)(y[i] * qs + 128.5f);
        a[i] = q;
        s += q;
    }
    *asum = s;
    return mx / 127.0f;
}

static float quant_u(const float *y, int n, uint8_t *a, acc_t *asum) {
    float mx = 0, qs;
    acc_t s = 0;
    int i;
    for (i = 0; i < n; i++)
        if (y[i] > mx) mx = y[i];
    if (mx == 0) {
        memset(a, 0, (size_t)n);
        *asum = 0;
        return 0;
    }
    qs = 255.0f / mx;
    for (i = 0; i < n; i++) {
        uint8_t q = (uint8_t)(int)(y[i] * qs + 0.5f);
        a[i] = q;
        s += q;
    }
    *asum = s;
    return mx / 255.0f;
}

/* RMSNorm(x) * gains[gi], quantized into a8; returns the step size in normalized units */
static float norm_quant(int gi, acc_t *asum) {
    float ss = 0, inv, step;
    int i;
    se_read(M.a_gain + (uint32_t)gi * D * 4, M.g, D * 4);
    for (i = 0; i < D; i++) ss += M.x[i] * M.x[i];
    inv = 1.0f / sqrtf(ss / D + 1e-5f);
    for (i = 0; i < D; i++) M.buf[i] = M.x[i] * M.g[i];
    step = quant_s(M.buf, D, M.a8, asum);
    return step * inv;
}

/* sum of squares of a8, needed by rowdot */
static void set_asq(int n) {
    acc_t s = 0;
    int i;
    for (i = 0; i < n; i++) s += (acc_t)M.a8[i] * M.a8[i];
    M.asq = s;
}

/* sum a8[i] * w[i] for the row at addr: from sum (a+w)^2 = 4 q + (number of odd a+w),
 * the odd count taken as n/2 (off by a few units at most, see silver/README) */
static acc_t rowdot(uint32_t addr, uint8_t n) {
    acc_t q = (acc_t)se_rowq(M.a8, addr, n, M.prm), sw;
    memcpy(&sw, M.prm + 6, 4);
    return (4 * q + n / 2 - M.asq - sw) >> 1;
}

/* out = W a.  uns: activations unsigned (no +128 offset). */
static void matvec(int m, uint16_t rows, uint8_t cols, acc_t asum, int uns, float step, float *out, int accumulate) {
    uint32_t a = M.mat[m];
    acc_t base = uns ? -128 * asum : (-128 * asum + 16384 * (acc_t)cols);
    uint16_t r;
    set_asq(cols);
    for (r = 0; r < rows; r++) {
        acc_t s = rowdot(a, cols) + base;
        float y;
        if (!uns) s -= 128 * (acc_t)(M.prm[4] | (M.prm[5] << 8));
        y = (float)s * rdf(M.prm) * step;
        if (accumulate) out[r] += y;
        else out[r] = y;
        a = next_row(a, (uint16_t)cols + SE_PRM);
    }
}

static uint8_t q8clamp(float v) {
    float t = v + 128.5f;
    if (t < 0) t = 0;
    if (t > 255.0f) t = 255.0f;
    return (uint8_t)(int)t;
}

/* Run one token at position pos.  Returns the argmax next token if want, else 0. */
static int forward(uint8_t tok, int pos, int want) {
    int l, i, h;
    acc_t asum;
    float step;
    M.pos = pos + 1;
    se_read(row_addr(M_EMB, tok, D), M.prm, SE_PRM);
    se_read(row_addr(M_EMB, tok, D) + SE_PRM, M.a8, D);
    {
        float es = rdf(M.prm);
        for (i = 0; i < D; i++) M.x[i] = ((int)M.a8[i] - 128) * es;
    }
    se_read(row_addr(M_POS, (uint16_t)pos, D), M.prm, SE_PRM);
    se_read(row_addr(M_POS, (uint16_t)pos, D) + SE_PRM, M.a8, D);
    {
        float ps = rdf(M.prm);
        for (i = 0; i < D; i++) M.x[i] += ((int)M.a8[i] - 128) * ps;
    }
    DBG("emb", 0, M.x, D);
    for (l = 0; l < NL; l++) {
        uint16_t *ks = M.ks[l];
        int npad = ((pos + 1) + 15) & ~15;
        float ik = 1.0f / M.kscale[l], iv = 1.0f / M.vscale[l];

        step = norm_quant(l, &asum);
        matvec(MAT(M_Q, l), NH * HD, D, asum, 0, step, M.qv, 0);
        matvec(MAT(M_K, l), HD, D, asum, 0, step, M.kv, 0);
        matvec(MAT(M_V, l), HD, D, asum, 0, step, M.vv, 0);
        DBG("q", l, M.qv, NH * HD);
        DBG("k", l, M.kv, HD);
        {
            uint16_t s = 0;
            uint8_t *kr = M.K[l][pos];
            for (i = 0; i < HD; i++) {
                kr[i] = q8clamp(M.kv[i] * ik);
                s += kr[i];
                M.Vt[l][i][pos] = q8clamp(M.vv[i] * iv);
            }
            ks[pos] = s;
        }
        for (h = 0; h < NH; h++) {
            acc_t qsum, best = -2147483647L, lim, wsum = 0, s;
            float qstep = quant_s(M.qv + h * HD, HD, M.q8, &qsum);
            float c = qstep * M.kscale[l] * 0.25f * 16.0f;   /* 1/sqrt(hd): logit units -> LUT index */
            int t;
            for (t = 0; t <= pos; t++) {
                s = (acc_t)se_dot(M.q8, M.K[l][t], HD) - 128 * qsum - 128 * (acc_t)ks[t];
                M.sc[t] = s;
                if (s > best) best = s;
            }
            lim = c > 1e-4f ? (acc_t)(256.0f / c) + 1 : 2147483647L;
            for (t = 0; t <= pos; t++) {
                acc_t diff;
                uint8_t w = 0;
                diff = best - M.sc[t];
                if (diff <= lim) {
                    int idx = (int)((float)diff * c + 0.5f);
                    if (idx < 256) w = M.LUT[idx];
                }
                M.wts[t] = w;
                wsum += w;
            }
            for (; t < npad; t++) M.wts[t] = 0;
            {
                float f = M.vscale[l] / (float)wsum;
                for (i = 0; i < HD; i++) {
                    s = (acc_t)se_dot(M.wts, M.Vt[l][i], (uint8_t)npad) - 128 * wsum;
                    M.att[h * HD + i] = (float)s * f;
                }
            }
        }
        DBG("att", l, M.att, NH * HD);
        step = quant_s(M.att, NH * HD, M.a8, &asum);
        matvec(MAT(M_O, l), D, NH * HD, asum, 0, step, M.x, 1);

        step = norm_quant(NL + l, &asum);
        matvec(MAT(M_UP, l), FF, D, asum, 0, step, M.buf, 0);
        for (i = 0; i < FF; i++)
            if (M.buf[i] < 0) M.buf[i] = 0;
        step = quant_u(M.buf, FF, M.a8, &asum);
        if (step > 0) matvec(MAT(M_DN, l), D, FF, asum, 1, step, M.x, 1);
        DBG("x", l, M.x, D);
    }
    if (!want) return 0;
    {
        /* logits = emb . norm(x); the common activation step is dropped (argmax only) */
        acc_t base;
        float bestv = -1e30f;
        int best = TOK_EOS, j;
        uint32_t a = M.mat[M_EMB];
        norm_quant(2 * NL, &asum);
        set_asq(D);
        base = -128 * asum + 16384L * D;
        for (j = 0; j < V; j++, a = next_row(a, D + SE_PRM)) {
            acc_t s;
            float v;
            if (j == 0 || j == TOK_SEP || (j >= TOK_TOPIC0 && j < TOK_TOPIC0 + SE_NTOPIC)) continue;
            s = rowdot(a, D) + base - 128 * (acc_t)(M.prm[4] | (M.prm[5] << 8));
            v = (float)s * rdf(M.prm);
            if (v > bestv) {
                bestv = v;
                best = j;
            }
        }
#ifdef SE_DEBUG
        se_debug("best", best % 10, bestv);
        se_debug("tok", 0, (float)best);
#endif
        return best;
    }
}

int se_generate(uint8_t topic, const char *prompt) {
    int pos = 0, nxt, n = 0, total = 0, incall = 0;
    char *expr = M.expr, *res = M.res;
    int elen = 0;
    const char *p;
    for (p = prompt; *p; p++)
        if (M.c2t[(uint8_t)*p]) total++;
    total += 2;
    forward((uint8_t)(TOK_TOPIC0 + topic), pos++, 0);
    if (se_emit(EV_PREFILL, 0, 1, total)) return 0;
    for (p = prompt; *p && pos < CTX - 2; p++) {
        uint8_t t = M.c2t[(uint8_t)*p];
        if (!t) continue;
        forward(t, pos++, 0);
        if (se_emit(EV_PREFILL, 0, pos, total)) return 0;
    }
    nxt = forward(TOK_SEP, pos++, 1);
    if (se_emit(EV_PREFILL, 0, total, total)) return 0;
    while (pos < CTX && nxt != TOK_EOS) {
        n++;
        if (nxt == TOK_CALL) {
            incall = 1;
            elen = 0;
        } else if (nxt == TOK_RET && incall) {
            int i, rl;
            incall = 0;
            expr[elen] = 0;
            se_tool(expr, prompt, res, sizeof M.res);
            rl = (int)strlen(res);
            if (se_emit(EV_RESULT, res, rl, 0)) return n;
            nxt = forward(TOK_RET, pos++, rl == 0);
            for (i = 0; i < rl && pos < CTX; i++) {
                uint8_t t = M.c2t[(uint8_t)res[i]];
                if (!t) continue;
                nxt = forward(t, pos++, i == rl - 1);
            }
            continue;
        } else {
            uint8_t len;
            const char *txt = se_token_text((uint8_t)nxt, &len);
            if (incall) {
                if (elen + len < (int)sizeof M.expr - 1) {
                    memcpy(expr + elen, txt, len);
                    elen += len;
                }
                if (se_emit(EV_EXPR, txt, len, 0)) return n;
            } else if (se_emit(EV_TEXT, txt, len, 0)) {
                return n;
            }
        }
        nxt = forward((uint8_t)nxt, pos++, 1);
    }
    se_emit(EV_DONE, 0, 0, 0);
    return n;
}
