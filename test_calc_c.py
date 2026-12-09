"""Differential test: the C tool evaluator must match calc.py exactly.

Feeds every tool call from freshly generated problems (plus random fuzz
expressions) to host/calc_driver.exe and compares results with calc.py.
"""
import os
import random
import subprocess
import sys

import calc
import gen
from charmap import from_bytes, to_bytes


def collect(n_problems, seed=99):
    R = random.Random(seed)
    calls = []
    for i in range(n_problems):
        t = gen.TOPIC_NAMES[i % len(gen.TOPIC_NAMES)]
        S = gen.GENS[t](R)
        for s in S.seg:
            if s[0] == 'c':
                calls.append((s[1], S.prompt))
    return calls


def fuzz(n, seed=5):
    R = random.Random(seed)
    atoms = ['2', '3', '7', '12', '0', '1', '0.5', '1.08', '45', '30', '90', '√2', '√(12)', 'π', 'e',
             '(-4)', '1/3', '100', '360', '2147483647', '99999', '0.001']
    fns = ['sin', 'cos', 'tan', 'asin', 'acos', 'atan', 'ln', 'log', 'abs', 'dec', '√', 'exp']
    ops = ['+', '-', '*', '/', '^']
    out = []

    def ex(d):
        if d <= 0 or R.random() < 0.3:
            return R.choice(atoms)
        k = R.random()
        if k < 0.5:
            return ex(d - 1) + R.choice(ops) + ex(d - 1)
        if k < 0.7:
            return '(' + ex(d - 1) + ')'
        if k < 0.85:
            return R.choice(fns) + '(' + ex(d - 1) + ')'
        return R.choice(['log', 'gcd', 'ncr', 'npr', 'pair']) + f'({R.randint(-20, 30)},{R.randint(-50, 80)})'
    for _ in range(n):
        out.append((ex(3), '2,4,4,5,7'))
    for _ in range(n // 10):
        lst = ','.join(str(R.choice([R.randint(-20, 99), round(R.uniform(0, 50), 1)])) for _ in range(R.randint(1, 9)))
        out.append((R.choice(['mean(L)', 'med(L)', 'mode(L)', 'sx(L)', 'sig(L)', 'ss(L)', 'max(L)-min(L)', 'len(L)']), lst))
    return out


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
    cases = collect(n) + fuzz(n)
    payload = b''.join(to_bytes(e) + b'\t' + to_bytes(p) + b'\n' for e, p in cases)
    res = subprocess.run([os.path.join(os.path.dirname(os.path.abspath(__file__)), 'host', 'calc_driver.exe')], input=payload, capture_output=True, check=True).stdout
    outs = [from_bytes(l) for l in res.replace(b'\r', b'').split(b'\n')[:-1]]
    assert len(outs) == len(cases), (len(outs), len(cases))
    bad = []
    gen_calls = len(cases) - len(fuzz(n))
    for i, ((e, p), c_out) in enumerate(zip(cases, outs)):
        py = calc.evaluate(e, p)
        if py != c_out:
            bad.append((i < gen_calls, e, p, py, c_out))
    real = [b for b in bad if b[0]]
    print(f"tool calls from problems: {gen_calls}, mismatches {len(real)}")
    print(f"fuzz expressions: {len(cases) - gen_calls}, mismatches {len(bad) - len(real)}")
    for b in (real[:15] + [b for b in bad if not b[0]][:25]):
        print(f"  {'GEN ' if b[0] else 'FUZZ'} {b[1]!r} L=[{b[2][:30]}]  python={b[3]!r}  C={b[4]!r}")


if __name__ == '__main__':
    main()
