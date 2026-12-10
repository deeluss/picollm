"""Run problems through the C engine, then through the C grapher (gspec.c), and print
what each graph would show.  python test_graph.py [fresh_per_topic]"""
import os
import random
import re
import subprocess
import sys

import gen
from charmap import from_bytes, to_bytes

HERE = os.path.dirname(os.path.abspath(__file__))


def examples():
    src = open(os.path.join(HERE, 'ce', 'texts', 'texts_src.c'), encoding='utf-8').read()
    block = src[src.index('T_topic_hint[27] = {'):]
    block = block[:block.index('};')]
    raw = re.findall(r'"((?:[^"\\]|\\.)*)"', block)
    return [(i, from_bytes(bytes(h, 'latin-1').decode('unicode_escape').encode('latin-1')))
            for i, h in enumerate(raw)]


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    per = int(sys.argv[1]) if len(sys.argv) > 1 else 3
    R = random.Random(9)
    probs = examples()
    for i, t in enumerate(gen.TOPIC_NAMES):
        for _ in range(per):
            probs.append((i, gen.GENS[t](R).prompt))
    payload = b''.join(str(i).encode() + b'\t' + to_bytes(p) + b'\n' for i, p in probs)
    out = subprocess.run([os.path.join(HERE, 'host', 'engine_driver.exe'), os.path.join(HERE, 'out')],
                         input=payload, capture_output=True, check=True).stdout.replace(b'\r\n', b'\n').split(b'\n')
    answers = []
    for line in out[:len(probs)]:
        txt = from_bytes(line.replace(b'\x1f', b'\n'))
        answers.append(txt.rsplit('ans: ', 1)[-1] if 'ans: ' in txt else '')
    payload = b''.join(str(i).encode() + b'\t' + to_bytes(p) + b'\t' + to_bytes(a) + b'\n'
                       for (i, p), a in zip(probs, answers))
    res = subprocess.run([os.path.join(HERE, 'host', 'gspec_driver.exe')], input=payload,
                         capture_output=True, check=True).stdout.decode('latin-1').replace('\r', '').split('\n')
    graphed = 0
    for (i, p), a, r in zip(probs, answers, res):
        if r != 'no graph':
            graphed += 1
        print(f"[{gen.TOPIC_NAMES[i]:6s}] {p[:34]:34s} ans={a[:26]:26s} -> {r}")
    print(f"\n{graphed}/{len(probs)} problems have a graph")


if __name__ == '__main__':
    main()
