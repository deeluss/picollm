/* Topic classifier: hashed character 2/3-grams (digits folded to '0') and words,
 * a linear layer with int8 weights.  Mirrors classify.py exactly. */
#include <math.h>
#include <string.h>

#include "classify.h"
#include "texts.h"

#define NB 1024
#define NT 27

static const uint8_t *W;      /* int8 [NB][NT] */
static float bias[NT], scale[NT];

int cls_init(const uint8_t *blob) {
    int i;
    if (!blob || memcmp(blob, "PCLS", 4) != 0) return -1;
    if ((blob[4] | (blob[5] << 8)) != NB || blob[6] != NT) return -2;
    for (i = 0; i < NT; i++) {
        memcpy(&bias[i], blob + 8 + 4 * i, 4);
        memcpy(&scale[i], blob + 8 + 4 * NT + 4 * i, 4);
    }
    W = blob + 8 + 8 * NT;
    return 0;
}

static uint32_t fnv(const uint8_t *s, int n, uint8_t tag) {
    uint32_t h = 2166136261UL;
    int i;
    h ^= tag;
    h *= 16777619UL;
    for (i = 0; i < n; i++) {
        h ^= s[i];
        h *= 16777619UL;
    }
    return h;
}

static uint16_t counts[NB];

void cls_top3(const char *text, int *topic, int *pct) {
    static uint8_t s[160];
    float logit[NT], norm = 0, mx = -1e30f, sum = 0;
    int n = 0, i, t, k;
    memset(counts, 0, sizeof counts);
    s[n++] = '^';
    for (i = 0; text[i] && n < 157; i++) {
        uint8_t c = (uint8_t)text[i];
        s[n++] = (c >= '0' && c <= '9') ? '0' : c;
    }
    s[n++] = '$';
    for (i = 0; i + 2 <= n; i++) counts[fnv(s + i, 2, 2) % NB]++;
    for (i = 0; i + 3 <= n; i++) counts[fnv(s + i, 3, 3) % NB]++;
    /* words (2+ letters) inside s[1..n-2] */
    for (i = 1; i < n - 1;) {
        if (s[i] >= 'a' && s[i] <= 'z') {
            int j = i;
            while (j < n - 1 && s[j] >= 'a' && s[j] <= 'z') j++;
            if (j - i >= 2) counts[fnv(s + i, j - i, 1) % NB]++;
            i = j;
        } else {
            i++;
        }
    }
    for (i = 0; i < NB; i++) norm += (float)counts[i] * (float)counts[i];
    norm = norm > 0 ? 1.0f / sqrtf(norm) : 0;
    for (t = 0; t < NT; t++) logit[t] = 0;
    for (i = 0; i < NB; i++) {
        if (!counts[i]) continue;
        {
            const int8_t *row = (const int8_t *)(W + (uint32_t)i * NT);
            for (t = 0; t < NT; t++) logit[t] += (float)(counts[i] * row[t]);
        }
    }
    for (t = 0; t < NT; t++) {
        logit[t] = bias[t] + logit[t] * scale[t] * norm;
        if (logit[t] > mx) mx = logit[t];
    }
    for (t = 0; t < NT; t++) {
        logit[t] = expf(logit[t] - mx);
        sum += logit[t];
    }
    for (k = 0; k < 3; k++) {
        int best = 0;
        for (t = 1; t < NT; t++)
            if (logit[t] > logit[best]) best = t;
        topic[k] = best;
        pct[k] = (int)(100.0f * logit[best] / sum + 0.5f);
        logit[best] = -1;
    }
}

static int unknown_words(const char *s) {
    int n = 0, i = 0, k;
    while (s[i]) {
        if (s[i] >= 'a' && s[i] <= 'z') {
            int j = i, known = 0;
            while (s[j] >= 'a' && s[j] <= 'z') j++;
            if (j - i >= 3) {
                for (k = 0; k < TX_KNOWN_N; k++) {
                    const char *w = tx(TX_KNOWN + k);
                    if ((int)strlen(w) == j - i && !strncmp(w, s + i, (size_t)(j - i))) known = 1;
                }
                if (!known) n++;
            }
            i = j;
        } else {
            i++;
        }
    }
    return n;
}

void cls_strip(const char *text, char *out, int outsz) {
    const char *t = text;
    int changed = 1, k;
    while (changed) {
        changed = 0;
        for (k = 0; k < TX_STRIP_N; k++) {
            const char *w = tx(TX_STRIP + k);
            size_t n = strlen(w);
            if (!strncmp(t, w, n) && (t[n] == 0 || t[n] == ' ' || t[n] == ':')) {
                t += n;
                while (*t == ' ' || *t == ':') t++;
                changed = 1;
                break;
            }
        }
    }
    if (!*t || unknown_words(t) != 0) t = text;
    strncpy(out, t, (size_t)outsz - 1);
    out[outsz - 1] = 0;
}
