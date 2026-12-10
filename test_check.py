"""Test the answer check (ce/src/check.c) on generated problems.

Correct answers must pass (or be skipped); answers with one digit changed
must be caught.   python test_check.py [problems per topic]"""
import random
import re
import subprocess
import sys
from collections import Counter

import gen
from charmap import to_bytes, from_bytes

EXE = 'host\\check_driver.exe'


def run(rows):
    data = b''.join(b'%d\t%s\t%s\n' % (t, to_bytes(p), to_bytes(a)) for t, p, a in rows)
    out = subprocess.run([EXE], input=data, capture_output=True, check=True).stdout
    res = []
    for ln in out.split(b'\n')[:len(rows)]:
        c, h = ln.rstrip(b'\r').split(b'\t', 1)
        res.append((int(c), from_bytes(h)))
    return res


def corrupt(a, R):
    """change one digit of the answer (not inside x^2 style exponents)"""
    spots = [m.start() for m in re.finditer(r'\d', a) if not (m.start() and a[m.start() - 1] == '^')]
    if not spots:
        return None
    i = R.choice(spots)
    d = str((int(a[i]) + R.randint(1, 8)) % 10)
    if i == 0 and d == '0':
        d = '7'
    return a[:i] + d + a[i + 1:]


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 300
    R = random.Random(2026)
    rows, bad_rows = [], []
    for ti, t in enumerate(gen.TOPIC_NAMES):
        for _ in range(n):
            p, S = gen.generate(t, R)
            a = S.answer()
            rows.append((ti, p, a))
            c = corrupt(a, R)
            if c and c != a:
                bad_rows.append((ti, p, c))
    good = run(rows)
    bad = run(bad_rows)
    stat = {t: Counter() for t in gen.TOPIC_NAMES}
    shown = Counter()
    for (ti, p, a), (c, h) in zip(rows, good):
        t = gen.TOPIC_NAMES[ti]
        stat[t]['ok' if c == 1 else 'skip' if c == 0 else 'FALSE ALARM'] += 1
        if c == 2 and shown[t] < 3:
            shown[t] += 1
            print(f'  false alarm [{t}] {p} -> {a}   ({h})')
    for (ti, p, a), (c, h) in zip(bad_rows, bad):
        t = gen.TOPIC_NAMES[ti]
        stat[t]['caught' if c == 2 else 'missed' if c == 1 else 'bad-skip'] += 1
        if c == 1 and shown['m' + t] < 3:
            shown['m' + t] += 1
            print(f'  missed [{t}] {p} -> {a}   ({h})')
    tot = Counter()
    print(f"\n{'topic':7} {'ok':>5} {'skip':>5} {'alarm':>6} | {'caught':>6} {'missed':>6}")
    for t in gen.TOPIC_NAMES:
        s = stat[t]
        tot.update(s)
        print(f"{t:7} {s['ok']:5} {s['skip']:5} {s['FALSE ALARM']:6} | {s['caught']:6} {s['missed']:6}")
    print(f"{'total':7} {tot['ok']:5} {tot['skip']:5} {tot['FALSE ALARM']:6} | {tot['caught']:6} {tot['missed']:6}")
    for (ti, p, a), (c, h) in list(zip(rows, good))[::n][:27]:
        print(f'  e.g. [{gen.TOPIC_NAMES[ti]}] {p} -> {a}: {h}')


if __name__ == '__main__':
    main()
