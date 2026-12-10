"""Topic classifier for "Ask anything": text -> one of the 27 topics.

A linear model over hashed features (character 2/3-grams with digits folded to
'0', plus whole words).  Trained on generated problems, half of them wrapped in
the phrases people type ("derivative of ...", "factor ...").  Exported as the
PICOC AppVar; ce/src/classify.c computes the same features.

python classify.py            -> train, report accuracy, write out/classifier.bin
"""
import os
import random
import struct
import subprocess
import sys

import numpy as np
import torch

import gen
import wordbank
from charmap import to_bytes

NB = 1024            # hash buckets
NT = len(gen.TOPIC_NAMES)

PHRASES = {
    'lin': ["solve ", "solve for x ", "find x ", "solve: "],
    'ineq': ["solve ", "solve the inequality ", "inequality "],
    'sys': ["solve the system ", "solve ", "system "],
    'slope': ["line through ", "equation of the line through ", "slope of ", "find the slope ",
              "slope ", "slope intercept form "],
    'expand': ["expand ", "multiply ", "simplify ", "foil "],
    'fac': ["factor ", "factorise ", "factorize ", "factor completely "],
    'quad': ["solve ", "roots of ", "quadratic ", "find the roots ", "zeros of "],
    'expo': ["solve ", "evaluate ", "simplify ", "compute "],
    'func': ["evaluate ", "find ", "function "],
    'pyth': ["pythagorean ", "hypotenuse ", "find the hypotenuse ", "pythagorean theorem "],
    'area': ["area of ", "find the area of ", "perimeter of ", "area "],
    'vol': ["volume of ", "surface area of ", "find the volume of ", "volume "],
    'dist': ["distance between ", "midpoint of ", "distance ", "midpoint ", "distance and midpoint "],
    'angle': ["missing angle ", "angles ", "find the angle "],
    'sim': ["solve the proportion ", "proportion ", "similar "],
    'rtrig': ["trig ", "find the side ", "right triangle trig ", "soh cah toa "],
    'unit': ["evaluate ", "exact value of ", "find ", "unit circle "],
    'seq': ["sequence ", "find the term ", "series ", "find the sum "],
    'laws': ["law of cosines ", "law of sines ", "triangle "],
    'vec': ["vector ", "magnitude of ", "vectors ", "find "],
    'lim': ["limit ", "lim ", "find the limit ", "limit as "],
    'deriv': ["derivative of ", "d/dx ", "differentiate ", "find the derivative of ", "derivative "],
    'integ': ["integrate ", "integral of ", "antiderivative of ", "area under ", "integral "],
    'tang': ["tangent line to ", "tangent line ", "tangent ", "equation of the tangent line "],
    'desc': ["mean of ", "median of ", "mean median mode ", "average of ", "find the mean "],
    'sd': ["standard deviation of ", "std dev ", "z score ", "sd of ", "standard deviation "],
    'prob': ["probability ", "compute ", "how many ways ", "find "],
}

# leading command words removed before the model sees the problem (mirrored in classify.c)
STRIP = sorted({p.strip() for v in PHRASES.values() for p in v} |
               {"what is", "please", "the", "of", "find the", "calculate", "compute"},
               key=len, reverse=True)
KEEP = {"vertex", "rad", "deg", "ncr", "npr", "dot", "angle", "unit", "triangle", "circle",
        "rectangle", "square", "trapezoid", "parallelogram", "cylinder", "sphere", "cone", "prism",
        "cube", "pyramid", "polygon", "supp", "comp", "arc", "binomial", "area"}
STRIP = [s for s in STRIP if s not in KEEP]


def norm(s):
    s = s.lower()
    out, sp = [], False
    for ch in s:
        if ch == ' ':
            if not sp and out:
                out.append(' ')
            sp = True
        else:
            out.append(ch)
            sp = False
    return ''.join(out).strip()


def fnv(bs):
    h = 2166136261
    for b in bs:
        h ^= b
        h = (h * 16777619) & 0xFFFFFFFF
    return h


def features(text):
    """Bucket ids (with repeats).  text is PicoLLM-charset bytes."""
    t = bytes(48 if 48 <= b <= 57 else b for b in text)
    s = b'^' + t + b'$'
    out = []
    for n, tag in ((2, 2), (3, 3)):
        for i in range(len(s) - n + 1):
            out.append(fnv(bytes([tag]) + s[i:i + n]) % NB)
    i = 0
    while i < len(t):
        if 97 <= t[i] <= 122:
            j = i
            while j < len(t) and 97 <= t[j] <= 122:
                j += 1
            if j - i >= 2:
                out.append(fnv(b'\x01' + t[i:j]) % NB)
            i = j
        else:
            i += 1
    return out


def make_data(n_per_topic, seed, n_word=0):
    """generator problems (half with a command phrase in front) plus n_word
    questions per topic in other wordings (wordbank.py)"""
    R = random.Random(seed)
    X, Y = [], []
    for ti, t in enumerate(gen.TOPIC_NAMES):
        for _ in range(n_per_topic):
            p = gen.GENS[t](R).prompt
            if R.random() < 0.5:
                p = R.choice(PHRASES[t]) + p
            if R.random() < 0.1:
                p = p.upper()
            X.append(norm(p))
            Y.append(ti)
        for _ in range(n_word):
            X.append(norm(wordbank.sample(t, R)))
            Y.append(ti)
    return X, Y


def to_matrix(texts):
    M = np.zeros((len(texts), NB), np.float32)
    for i, t in enumerate(texts):
        for b in features(to_bytes(t)):
            M[i, b] += 1
    M /= np.maximum(1, np.sqrt((M ** 2).sum(1, keepdims=True)))   # L2 normalise
    return M


def train():
    Xt, Yt = make_data(3000, 1, 2000)
    Xv, Yv = make_data(300, 2)
    A, Av = torch.tensor(to_matrix(Xt)), torch.tensor(to_matrix(Xv))
    y, yv = torch.tensor(Yt), torch.tensor(Yv)
    W = torch.zeros(NB, NT, requires_grad=True)
    b = torch.zeros(NT, requires_grad=True)
    opt = torch.optim.Adam([W, b], lr=0.05)
    for step in range(600):
        idx = torch.randint(0, len(A), (4096,))
        loss = torch.nn.functional.cross_entropy(A[idx] @ W + b, y[idx]) + 1e-5 * (W ** 2).sum()
        opt.zero_grad()
        loss.backward()
        opt.step()
    with torch.no_grad():
        lv = Av @ W + b
        top1 = (lv.argmax(1) == yv).float().mean().item()
        top3 = (lv.topk(3, 1).indices == yv[:, None]).any(1).float().mean().item()
    return W.detach().numpy(), b.detach().numpy(), top1, top3, (Xv, Yv, lv)


def export(W, b, path):
    """PICOC layout: 'PCLS', NB (u16), NT (u8), pad, bias f32[NT], scale f32[NT], int8 W[NB][NT]."""
    scale = np.abs(W).max(0) / 127
    q = np.clip(np.round(W / scale), -127, 127).astype(np.int8)
    blob = b'PCLS' + struct.pack('<HBB', NB, NT, 0) + struct.pack(f'<{NT}f', *b) + \
        struct.pack(f'<{NT}f', *scale) + q.tobytes()
    open(path, 'wb').write(blob)
    return q, scale


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    W, b, top1, top3, (Xv, Yv, lv) = train()
    print(f"held-out problems: top-1 {100 * top1:.1f}%   top-3 {100 * top3:.1f}%")
    import word_test
    word_test.evaluate(W, b, verbose=False)
    pred = lv.argmax(1).numpy()
    conf = {}
    for t, p in zip(Yv, pred):
        if t != p:
            k = (gen.TOPIC_NAMES[t], gen.TOPIC_NAMES[p])
            conf[k] = conf.get(k, 0) + 1
    print("most common confusions:", sorted(conf.items(), key=lambda kv: -kv[1])[:8])
    os.makedirs('out', exist_ok=True)
    export(W, b, 'out/classifier.bin')
    subprocess.run([r"C:\CEdev\bin\convbin.exe", '-j', 'bin', '-k', '8xv', '-r', '-n', 'PICOC',
                    '-i', 'out/classifier.bin', '-o', 'out/PICOC.8xv'], check=True, capture_output=True)
    print("wrote out/PICOC.8xv,", os.path.getsize('out/classifier.bin'), "bytes")
    write_header('ce/texts/strip_phrases.inc')
    print("strip phrases:", len(STRIP), "-> ce/texts/strip_phrases.inc (run make_texts.py)")
    for q in ["derivative of 3x^4", "factor x^2+5x+6", "solve 3x-7=11", "distance between (1,2),(4,6)",
              "the sum of two consecutive integers is 15. find them.", "vertex x^2-4x+3", "mean of 2,4,4,5,7"]:
        print(f"  strip: {q!r} -> {strip_cmd(q)!r}")



# ---- shared with the calculator -------------------------------------------------------
KNOWN_WORDS = sorted(KEEP | {"sin", "cos", "tan", "asin", "acos", "atan", "log", "exp", "abs", "sqrt",
                             "inverse", "inf", "mean", "find", "side", "hyp", "opp", "adj", "mode",
                             "median", "ncr", "npr"})


def unknown_words(s):
    n, i = 0, 0
    while i < len(s):
        if 'a' <= s[i] <= 'z':
            j = i
            while j < len(s) and 'a' <= s[j] <= 'z':
                j += 1
            if j - i >= 3 and s[i:j] not in KNOWN_WORDS:
                n += 1
            i = j
        else:
            i += 1
    return n


def strip_cmd(s):
    """Drop leading command phrases ("derivative of", "factor") when what is left is pure math."""
    t = s
    changed = True
    while changed:
        changed = False
        for ph in STRIP:
            if t.startswith(ph) and (len(t) == len(ph) or t[len(ph)] in ' :'):
                t = t[len(ph):].lstrip(' :')
                changed = True
                break
    return t if t and unknown_words(t) == 0 else s


def write_header(path):
    """the phrase lists go into the PICOT texts (run make_texts.py afterwards)"""
    with open(path, 'w', encoding='ascii') as f:
        f.write("/* generated by classify.py -- do not edit; packed into PICOT */\n")
        f.write("static const char *const T_strip[] = {\n")
        for s in STRIP:
            f.write(f'    "{s}",\n')
        f.write("};\nstatic const char *const T_known[] = {\n")
        for s in KNOWN_WORDS:
            f.write(f'    "{s}",\n')
        f.write("};\n")


if __name__ == '__main__':
    main()
