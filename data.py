"""Tokenizer and dataset builder for PicoLLM.

Vocabulary (256 ids, one byte each):
  0 PAD  1 EOS  2 SEP  3 CALL («)  4 RET (»)
  5..31   one token per topic
  32..    single characters (prompts and tool results are always per-char)
  rest    BPE merges, learned on model-written text, never containing digits

Sequence: [TOPIC] prompt-chars [SEP] solution... [EOS]
Loss is on everything after SEP except tool results (the calculator writes those).
"""
import json
import multiprocessing as mp
import os
import random
import sys
from collections import Counter

import numpy as np

import gen

PAD, EOS, SEP, CALL, RET = 0, 1, 2, 3, 4
TOPIC0 = 5
CHARS = ("\n !%'()*+,-./0123456789:;<=>?^abcdefghijklmnopqrstuvwxyz|"
         "πθσ√°±≈≤≥→L")
CHAR0 = TOPIC0 + len(gen.TOPIC_NAMES)
VOCAB = 256
CTX = 256
NMERGE = VOCAB - CHAR0 - len(CHARS)


class Tok:
    def __init__(self, merges):
        self.merges = [tuple(m) for m in merges]          # pairs of token ids
        self.rank = {m: i for i, m in enumerate(self.merges)}
        self.text = {CHAR0 + i: c for i, c in enumerate(CHARS)}
        for i, (a, b) in enumerate(self.merges):
            self.text[CHAR0 + len(CHARS) + i] = self.text[a] + self.text[b]
        self.cid = {c: CHAR0 + i for i, c in enumerate(CHARS)}

    def chars(self, s):
        return [self.cid[c] for c in s]

    def bpe(self, s):
        ids = self.chars(s)
        while len(ids) > 1:
            best, bi = None, -1
            for i in range(len(ids) - 1):
                r = self.rank.get((ids[i], ids[i + 1]))
                if r is not None and (best is None or r < best):
                    best, bi = r, i
            if best is None:
                break
            ids[bi:bi + 2] = [CHAR0 + len(CHARS) + best]
        return ids

    def encode(self, topic, prompt, seg):
        """Returns (ids, loss_mask)."""
        ids = [TOPIC0 + gen.TOPIC_NAMES.index(topic)] + self.chars(prompt) + [SEP]
        mask = [0] * len(ids)
        for s in seg:
            if s[0] == 't':
                t = self.bpe(s[1])
                ids += t
                mask += [1] * len(t)
            else:
                t = [CALL] + self.bpe(s[1]) + [RET]
                ids += t
                mask += [1] * len(t)
                r = self.chars(s[2])
                ids += r
                mask += [0] * len(r)
        ids.append(EOS)
        mask.append(1)
        return ids, mask

    def decode(self, ids):
        out = []
        for i in ids:
            if i == CALL:
                out.append('«')
            elif i == RET:
                out.append('»')
            elif i == SEP:
                out.append(' ⟶ ')
            elif i == EOS:
                out.append('⟂')
            elif TOPIC0 <= i < CHAR0:
                out.append(f"[{gen.TOPIC_NAMES[i - TOPIC0]}]")
            else:
                out.append(self.text.get(i, '?'))
        return ''.join(out)


def learn_merges(texts, n):
    """BPE over text written by the model; digits never merge."""
    cid = {c: CHAR0 + i for i, c in enumerate(CHARS)}
    digit_ids = {cid[d] for d in '0123456789'}
    words = Counter()
    for t in texts:
        cur = ''
        for ch in t:
            if ch.isdigit():
                if cur:
                    words[cur] += 1
                cur = ''
            else:
                cur += ch
        if cur:
            words[cur] += 1
    seqs = {w: [cid[c] for c in w] for w in words}
    merges = []
    nxt = CHAR0 + len(CHARS)
    for _ in range(n):
        pairs = Counter()
        for w, s in seqs.items():
            f = words[w]
            for a, b in zip(s, s[1:]):
                pairs[(a, b)] += f
        if not pairs:
            break
        (a, b), _ = pairs.most_common(1)[0]
        merges.append((a, b))
        for w, s in seqs.items():
            i, out = 0, []
            while i < len(s):
                if i + 1 < len(s) and s[i] == a and s[i + 1] == b:
                    out.append(nxt)
                    i += 2
                else:
                    out.append(s[i])
                    i += 1
            seqs[w] = out
        nxt += 1
    assert not any(a in digit_ids or b in digit_ids for a, b in merges)
    return merges


# topic sampling weights (harder recipes get more data)
WEIGHTS = {t: 1.0 for t in gen.TOPIC_NAMES}
WEIGHTS.update({'fac': 1.8, 'quad': 1.8, 'sys': 1.4, 'deriv': 1.5, 'integ': 1.5, 'tang': 1.4,
                'lim': 1.4, 'seq': 1.4, 'lin': 1.4, 'expo': 1.5, 'func': 1.2, 'slope': 1.3,
                'unit': 1.2, 'rtrig': 1.2, 'laws': 1.1, 'vec': 1.1, 'prob': 1.2})


def make_examples(args):
    seed, count = args
    R = random.Random(seed)
    topics = gen.TOPIC_NAMES
    w = [WEIGHTS[t] for t in topics]
    out = []
    for _ in range(count):
        t = R.choices(topics, w)[0]
        S = gen.GENS[t](R)
        out.append((t, S.prompt, S.seg))
    return out


def build(n_examples, out_dir, seed=0, procs=None):
    os.makedirs(out_dir, exist_ok=True)
    procs = procs or max(1, os.cpu_count() - 1)
    chunk = 5000
    jobs = [(seed * 1_000_003 + i, min(chunk, n_examples - i * chunk))
            for i in range((n_examples + chunk - 1) // chunk)]
    with mp.Pool(procs) as pool:
        exs = [e for part in pool.imap(make_examples, jobs) for e in part]
    # check the character set
    bad = set()
    for t, p, seg in exs:
        for ch in p + ''.join(s[1] + (s[2] if s[0] == 'c' else '') for s in seg):
            if ch not in CHARS:
                bad.add(ch)
    assert not bad, f"characters missing from CHARS: {bad!r}"
    merges_path = os.path.join(out_dir, 'merges.json')
    if os.path.exists(merges_path):
        merges = json.load(open(merges_path))
    else:
        texts = [s[1] for _, _, seg in exs[:60000] for s in seg]
        merges = learn_merges(texts, NMERGE)
        json.dump(merges, open(merges_path, 'w'))
    tok = Tok(merges)
    X = np.zeros((len(exs), CTX), np.uint8)
    M = np.zeros((len(exs), CTX), np.uint8)
    T = np.zeros(len(exs), np.uint8)
    keep = 0
    lens = []
    for t, p, seg in exs:
        ids, mask = tok.encode(t, p, seg)
        if len(ids) > CTX:
            continue
        X[keep, :len(ids)] = ids
        M[keep, :len(ids)] = mask
        T[keep] = gen.TOPIC_NAMES.index(t)
        lens.append(len(ids))
        keep += 1
    X, M, T = X[:keep], M[:keep], T[:keep]
    return tok, X, M, T, lens, len(exs) - keep


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
    out = sys.argv[2] if len(sys.argv) > 2 else 'data'
    seed = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    tok, X, M, T, lens, dropped = build(n, out, seed)
    np.save(os.path.join(out, f'X{seed}.npy'), X)
    np.save(os.path.join(out, f'M{seed}.npy'), M)
    np.save(os.path.join(out, f'T{seed}.npy'), T)
    L = np.array(lens)
    print(f"examples {len(X)}  dropped(>ctx) {dropped}  tokens {L.sum():,}  "
          f"mean len {L.mean():.1f}  p99 {np.percentile(L, 99):.0f}  max {L.max()}")
    print("merges:", len(tok.merges))
    print("sample merged tokens:", [tok.text[CHAR0 + len(CHARS) + i] for i in range(0, len(tok.merges), 6)])
    for i in range(3):
        ids = [int(v) for v in X[i] if v]
        print(len(ids), tok.decode(ids))
