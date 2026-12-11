"""Solve fresh problems with greedy decoding + live tool calls; score final answers.

python evaluate.py ckpt/pico.pt [per_topic]
"""
import json
import random
import sys
from collections import defaultdict

import torch

import calc
import gen
from data import CALL, CHAR0, CTX, EOS, RET, SEP, TOPIC0, Tok


def fresh_problems(per_topic, seed=777):
    R = random.Random(seed)
    out = []
    for t in gen.TOPIC_NAMES:
        for _ in range(per_topic):
            S = gen.GENS[t](R)
            out.append((t, S.prompt, S.render(), S.answer()))
    return out


def run_tool(tok, seq, start, prompt):
    expr = ''.join(tok.text.get(i, '?') for i in seq[start:])
    return calc.evaluate(expr, prompt)


LIMIT = CTX   # set to the model's context when it is shorter


@torch.no_grad()
def solve_batch(step_fn, tok, items, max_len=None):
    """step_fn(list of token lists) -> list of next-token ids (greedy)."""
    max_len = max_len or LIMIT
    seqs = [[TOPIC0 + gen.TOPIC_NAMES.index(t)] + tok.chars(p) + [SEP] for t, p in items]
    done = [False] * len(seqs)
    cstart = [None] * len(seqs)
    while not all(done):
        act = [i for i, d in enumerate(done) if not d]
        nxt = step_fn([seqs[i] for i in act])
        for i, n in zip(act, nxt):
            s = seqs[i]
            s.append(n)
            if n == CALL:
                cstart[i] = len(s)
            elif n == RET and cstart[i] is not None:
                r = run_tool(tok, s[:-1], cstart[i], items[i][1])
                s.extend(tok.chars(r))
                cstart[i] = None
                if len(s) >= max_len - 1:
                    del s[max_len - 1:]   # past the context: stop here
            if n == EOS or len(s) >= max_len - 1:
                done[i] = True
    return seqs


def render(tok, seq):
    i = seq.index(SEP)
    body = seq[i + 1:]
    if body and body[-1] == EOS:
        body = body[:-1]
    return tok.decode(body)


def torch_stepper(model, dev='cuda'):
    def step(batch):
        T = max(len(s) for s in batch)
        x = torch.zeros(len(batch), T, dtype=torch.long, device=dev)
        for j, s in enumerate(batch):
            x[j, :len(s)] = torch.tensor(s, device=dev)
        with torch.autocast('cuda', dtype=torch.bfloat16):
            lg = model(x)
        last = torch.tensor([len(s) - 1 for s in batch], device=dev)
        return lg[torch.arange(len(batch), device=dev), last].argmax(-1).tolist()
    return step


def score(tok, step_fn, per_topic=40, bs=256, show=0, seed=777):
    probs = fresh_problems(per_topic, seed)
    res = defaultdict(lambda: [0, 0, 0])
    examples = []
    for i in range(0, len(probs), bs):
        chunk = probs[i:i + bs]
        seqs = solve_batch(step_fn, tok, [(t, p) for t, p, _, _ in chunk])
        for (t, p, ref_txt, ref_ans), s in zip(chunk, seqs):
            out = render(tok, s)
            ans = out.rsplit('ans: ', 1)[-1] if 'ans: ' in out else None
            r = res[t]
            r[0] += 1
            r[1] += ans == ref_ans
            r[2] += out == ref_txt
            if ans != ref_ans:
                examples.append((t, p, out, ref_txt))
    return res, examples


def report(res):
    tot = [0, 0, 0]
    lines = []
    for t in gen.TOPIC_NAMES:
        n, a, f = res[t]
        tot = [tot[0] + n, tot[1] + a, tot[2] + f]
        lines.append(f"{t:7s} answer {a:3d}/{n}  ({100 * a / n:5.1f}%)   identical steps {100 * f / n:5.1f}%")
    lines.append(f"OVERALL answer {100 * tot[1] / tot[0]:.1f}%   identical steps {100 * tot[2] / tot[0]:.1f}%")
    return '\n'.join(lines), tot[1] / tot[0]


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    from model import Cfg, Pico
    ck = torch.load(sys.argv[1], map_location='cuda')
    cfg = Cfg(**ck.get('cfg', {}))
    globals()['LIMIT'] = cfg.ctx
    model = Pico(cfg).cuda().eval()   # the checkpoint's own size
    model.load_state_dict(ck['model'])
    per = int(sys.argv[2]) if len(sys.argv) > 2 else 40
    tok = Tok(json.load(open('data/merges.json')))
    res, bad = score(tok, torch_stepper(model), per)
    txt, acc = report(res)
    print(txt)
    random.Random(0).shuffle(bad)
    for t, p, out, ref in bad[:12]:
        print(f"\n--- [{t}] {p}\nMODEL:\n{out}\nREF:\n{ref}")
