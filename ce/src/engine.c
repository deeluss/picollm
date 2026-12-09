/* PicoLLM inference engine.
 *
 * Weights are int8 per-row (stored +128 as uint8) and stream straight out of
 * archived AppVars in flash.  Every matrix-vector product is an unsigned
 * 8x8 dot product (dot_u8: eZ80 MLT on the calculator) with the zero-point
 * corrections done once per row.  Attention keys/values are cached as uint8
 * with a fixed scale per layer; softmax uses an exp lookup table.
 * Per-vector scales, norms and residual adds use (soft) floats.
 *
 * Meta layout (written by export.py):
 *   0     "PICO", ver, d, layers, heads, hd, ff(u16), ctx(u16), nchunk, pad -> 16
 *   16    kscale[L], vscale[L]                      (float)
 *   48    g1[L][D], g2[L][D], gf[D]                 (float)
 *   4656  char2tok[256]
 *   4912  per matrix row: scale (float), rowsum (u16)
 *         order: emb, pos, then per layer q k v o up down
 *   24880 token table: len, bytes ...                                      */
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "calc.h"
#include "engine.h"

#define D   PICO_D
#define NL  PICO_LAYERS
#define NH  PICO_HEADS
#define HD  PICO_HD
#define FF  PICO_FF
#define CTX PICO_CTX
#define V   PICO_VOCAB
#define CHUNK PICO_CHUNK

#define OFF_SCALES 16
#define OFF_GAINS  48
#define OFF_C2T    4656
#define OFF_ROWS   4912
#define OFF_TOKENS 24880

#ifdef __TICE__
/* eZ80 assembly kernel (dot.s): sum a[i]*w[i] for n = 32*nblk bytes */
extern unsigned int dot_u8(const uint8_t *a, const uint8_t *w, uint8_t nblk);
typedef int32_t acc_t;
#else
static uint32_t dot_u8(const uint8_t *a, const uint8_t *w, uint8_t nblk) {
    uint32_t s = 0;
    unsigned n = (unsigned)nblk * 32u, i;
    for (i = 0; i < n; i++) s += (uint32_t)a[i] * w[i];
    return s;
}
typedef int32_t acc_t;
#endif

typedef struct {
    uint32_t off;            /* offset in the weight stream */
    uint16_t rows, cols;
    const uint8_t *prm;      /* rows * (float scale, u16 rowsum) */
} mat_t;

static const uint8_t *meta;
static const uint8_t *const *chunks;
static mat_t M_emb, M_pos, M_q[NL], M_k[NL], M_v[NL], M_o[NL], M_up[NL], M_dn[NL];
static float kscale[NL], vscale[NL], g1[NL][D], g2[NL][D], gf[D];
static const uint8_t *toktab[V];
static uint8_t char2tok[256];

/* caches: K[l][t][hd], V transposed[l][hd][t], ksum[l][t] */
static uint8_t *Kc, *Vt;
static uint16_t *Ksum;

/* activations */
static float x[D], buf[FF], qv[D], kv_[HD], vv[HD], att[D];
static uint8_t a8[FF], q8[HD], wts[CTX];
static acc_t sc[CTX];

static uint8_t LUT[256];

static float rdf(const uint8_t *p) {
    float f;
    memcpy(&f, p, 4);
    return f;
}

static const uint8_t *wptr(uint32_t off) {
    return chunks[off / CHUNK] + (off % CHUNK);
}

static void mat_set(mat_t *m, uint32_t *off, const uint8_t **prm, uint16_t rows, uint16_t cols) {
    m->off = *off;
    m->rows = rows;
    m->cols = cols;
    m->prm = *prm;
    *off += (uint32_t)rows * cols;
    *prm += (uint32_t)rows * 6;
}

int pico_init(const uint8_t *m, const uint8_t *const *ch, uint8_t *kv) {
    uint32_t off = 0;
    const uint8_t *prm, *t;
    int l, i;
    meta = m;
    chunks = ch;
    if (memcmp(m, "PICO", 4) != 0 || m[4] != 1) return -1;
    if (m[5] != D || m[6] != NL || m[7] != NH || m[8] != HD || m[13] != PICO_NCHUNK) return -2;
    for (l = 0; l < NL; l++) {
        kscale[l] = rdf(m + OFF_SCALES + 4 * l);
        vscale[l] = rdf(m + OFF_SCALES + 4 * (NL + l));
    }
    for (l = 0; l < NL; l++)
        for (i = 0; i < D; i++) {
            g1[l][i] = rdf(m + OFF_GAINS + 4 * (l * D + i));
            g2[l][i] = rdf(m + OFF_GAINS + 4 * (NL * D + l * D + i));
        }
    for (i = 0; i < D; i++) gf[i] = rdf(m + OFF_GAINS + 4 * (2 * NL * D + i));
    memcpy(char2tok, m + OFF_C2T, 256);
    prm = m + OFF_ROWS;
    mat_set(&M_emb, &off, &prm, V, D);
    mat_set(&M_pos, &off, &prm, CTX, D);
    for (l = 0; l < NL; l++) {
        mat_set(&M_q[l], &off, &prm, NH * HD, D);
        mat_set(&M_k[l], &off, &prm, HD, D);
        mat_set(&M_v[l], &off, &prm, HD, D);
        mat_set(&M_o[l], &off, &prm, D, NH * HD);
        mat_set(&M_up[l], &off, &prm, FF, D);
        mat_set(&M_dn[l], &off, &prm, D, FF);
    }
    t = m + OFF_TOKENS;
    for (i = 0; i < V; i++) {
        toktab[i] = t;
        t += 1 + t[0];
    }
    Kc = kv;
    Vt = kv + NL * CTX * HD;
    Ksum = (uint16_t *)(kv + 2 * NL * CTX * HD);
    for (i = 0; i < 256; i++) LUT[i] = (uint8_t)(255.0f * expf(-(float)i / 16.0f) + 0.5f);
    return 0;
}

const char *pico_token_text(uint8_t tok, uint8_t *len) {
    *len = toktab[tok][0];
    return (const char *)toktab[tok] + 1;
}

int pico_char_ok(uint8_t c) { return char2tok[c] != 0; }

static int g_pos;
int pico_pos(void) { return g_pos; }

/* ---- quantization helpers ---------------------------------------------------- */

/* signed quantize y[n] to uint8 (+128). returns step size, sum in *asum */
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

/* unsigned quantize (ReLU output, all >= 0) */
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

/* RMSNorm(x)*g, quantized; returns the step size of a[] in normalized units */
static float norm_quant(const float *g, acc_t *asum) {
    float ss = 0, inv, step;
    int i;
    for (i = 0; i < D; i++) ss += x[i] * x[i];
    inv = 1.0f / sqrtf(ss / D + 1e-5f);
    for (i = 0; i < D; i++) buf[i] = x[i] * g[i];
    step = quant_s(buf, D, a8, asum);
    return step * inv;
}

/* out = W a.  uns: activations unsigned (no +128 offset). */
static void matvec(const mat_t *m, const uint8_t *a, acc_t asum, int uns, float step, float *out, int accumulate) {
    uint32_t off = m->off;
    unsigned ci = (unsigned)(off / CHUNK);
    uint32_t within = off % CHUNK;
    const uint8_t *p = chunks[ci] + within;
    const uint8_t *prm = m->prm;
    uint8_t nblk = (uint8_t)(m->cols / 32);
    acc_t base = uns ? -128 * asum : (-128 * asum + 16384 * (acc_t)m->cols);
    unsigned r;
    for (r = 0; r < m->rows; r++) {
        acc_t s = (acc_t)dot_u8(a, p, nblk) + base;
        float y;
        if (!uns) s -= 128 * (acc_t)(prm[4] | (prm[5] << 8));
        y = (float)s * rdf(prm) * step;
        if (accumulate) out[r] += y;
        else out[r] = y;
        prm += 6;
        p += m->cols;
        within += m->cols;
        if (within >= CHUNK) {
            within = 0;
            p = chunks[++ci];
        }
    }
}

static uint8_t q8clamp(float v) {
    float t = v + 128.5f;
    if (t < 0) t = 0;
    if (t > 255.0f) t = 255.0f;
    return (uint8_t)(int)t;
}

/* Run one token at position pos.  Returns argmax next token if want, else 0. */
static int forward(uint8_t tok, int pos, int want) {
    int l, i, h;
    acc_t asum;
    float step;
    g_pos = pos + 1;
    {
        const uint8_t *e = wptr(M_emb.off + (uint32_t)tok * D);
        const uint8_t *p = wptr(M_pos.off + (uint32_t)pos * D);
        float es = rdf(M_emb.prm + 6 * tok), ps = rdf(M_pos.prm + 6 * pos);
        for (i = 0; i < D; i++) x[i] = ((int)e[i] - 128) * es + ((int)p[i] - 128) * ps;
    }
    for (l = 0; l < NL; l++) {
        uint8_t *K = Kc + (uint32_t)l * CTX * HD;
        uint8_t *Vl = Vt + (uint32_t)l * HD * CTX;
        uint16_t *ks = Ksum + l * CTX;
        int npad = ((pos + 1) + 31) & ~31;
        float ik = 1.0f / kscale[l], iv = 1.0f / vscale[l];

        step = norm_quant(g1[l], &asum);
        matvec(&M_q[l], a8, asum, 0, step, qv, 0);
        matvec(&M_k[l], a8, asum, 0, step, kv_, 0);
        matvec(&M_v[l], a8, asum, 0, step, vv, 0);
        {
            uint16_t s = 0;
            uint8_t *kr = K + (uint32_t)pos * HD;
            for (i = 0; i < HD; i++) {
                kr[i] = q8clamp(kv_[i] * ik);
                s += kr[i];
                Vl[(uint32_t)i * CTX + pos] = q8clamp(vv[i] * iv);
            }
            ks[pos] = s;
        }
        for (h = 0; h < NH; h++) {
            acc_t qsum, best = -2147483647L, lim, wsum = 0;
            float qstep = quant_s(qv + h * HD, HD, q8, &qsum);
            float c = qstep * kscale[l] * 0.17677669529f * 16.0f;   /* logit units -> LUT index */
            int t;
            for (t = 0; t <= pos; t++) {
                acc_t s = (acc_t)dot_u8(q8, K + (uint32_t)t * HD, 1)
                          - 128 * qsum - 128 * (acc_t)ks[t] + 16384 * HD;
                sc[t] = s;
                if (s > best) best = s;
            }
            lim = c > 1e-4f ? (acc_t)(256.0f / c) + 1 : 2147483647L;
            for (t = 0; t <= pos; t++) {
                acc_t diff = best - sc[t];
                uint8_t w = 0;
                if (diff <= lim) {
                    int idx = (int)((float)diff * c + 0.5f);
                    if (idx < 256) w = LUT[idx];
                }
                wts[t] = w;
                wsum += w;
            }
            for (; t < npad; t++) wts[t] = 0;
            {
                float f = vscale[l] / (float)wsum;
                for (i = 0; i < HD; i++) {
                    acc_t s = (acc_t)dot_u8(wts, Vl + (uint32_t)i * CTX, (uint8_t)(npad / 32)) - 128 * wsum;
                    att[h * HD + i] = (float)s * f;
                }
            }
        }
        step = quant_s(att, D, a8, &asum);
        matvec(&M_o[l], a8, asum, 0, step, x, 1);

        step = norm_quant(g2[l], &asum);
        matvec(&M_up[l], a8, asum, 0, step, buf, 0);
        for (i = 0; i < FF; i++)
            if (buf[i] < 0) buf[i] = 0;
        step = quant_u(buf, FF, a8, &asum);
        if (step > 0) matvec(&M_dn[l], a8, asum, 1, step, x, 1);
    }
    if (!want) return 0;
    {
        /* logits = emb . norm(x); the common activation step is dropped (argmax only) */
        const uint8_t *prm = M_emb.prm;
        acc_t base;
        float bestv = -1e30f;
        int best = TOK_EOS, j;
        norm_quant(gf, &asum);
        base = -128 * asum + 16384 * D;
        for (j = 0; j < V; j++, prm += 6) {
            acc_t s;
            float v;
            if (j == 0 || j == TOK_SEP || (j >= TOK_TOPIC0 && j < TOK_TOPIC0 + PICO_NTOPIC)) continue;
            s = (acc_t)dot_u8(a8, wptr(M_emb.off + (uint32_t)j * D), D / 32) + base
                - 128 * (acc_t)(prm[4] | (prm[5] << 8));
            v = (float)s * rdf(prm);
            if (v > bestv) {
                bestv = v;
                best = j;
            }
        }
        return best;
    }
}

int pico_generate(uint8_t topic, const char *prompt, pico_emit_fn emit) {
    int pos = 0, nxt, n = 0, total = 0, incall = 0;
    char expr[240], res[64];
    int elen = 0;
    const char *p;
    for (p = prompt; *p; p++)
        if (char2tok[(uint8_t)*p]) total++;
    total += 2;
    forward((uint8_t)(TOK_TOPIC0 + topic), pos++, 0);
    if (emit(EV_PREFILL, 0, 1, total)) return 0;
    for (p = prompt; *p && pos < CTX - 2; p++) {
        uint8_t t = char2tok[(uint8_t)*p];
        if (!t) continue;
        forward(t, pos++, 0);
        if (emit(EV_PREFILL, 0, pos, total)) return 0;
    }
    nxt = forward(TOK_SEP, pos++, 1);
    if (emit(EV_PREFILL, 0, total, total)) return 0;
    while (pos < CTX && nxt != TOK_EOS) {
        n++;
        if (nxt == TOK_CALL) {
            incall = 1;
            elen = 0;
        } else if (nxt == TOK_RET && incall) {
            int i, rl;
            incall = 0;
            expr[elen] = 0;
            calc_eval(expr, prompt, res, sizeof res);
            rl = (int)strlen(res);
            if (emit(EV_RESULT, res, rl, 0)) return n;
            nxt = forward(TOK_RET, pos++, rl == 0);
            for (i = 0; i < rl && pos < CTX; i++) {
                uint8_t t = char2tok[(uint8_t)res[i]];
                if (!t) continue;
                nxt = forward(t, pos++, i == rl - 1);
            }
            continue;
        } else {
            uint8_t len;
            const char *txt = pico_token_text((uint8_t)nxt, &len);
            if (incall) {
                if (elen + len < (int)sizeof expr - 1) {
                    memcpy(expr + elen, txt, len);
                    elen += len;
                }
                if (emit(EV_EXPR, txt, len, 0)) return n;
            } else if (emit(EV_TEXT, txt, len, 0)) {
                return n;
            }
        }
        nxt = forward((uint8_t)nxt, pos++, 1);
    }
    emit(EV_DONE, 0, 0, 0);
    return n;
}
