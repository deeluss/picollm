"""Score the real C engine (quantized weights, integer kernels, C tool) end to end.

python eval_engine.py out/ [per_topic]
"""
import os
import random
import subprocess
import sys

import gen
from charmap import from_bytes, to_bytes
from evaluate import fresh_problems, report
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    out = sys.argv[1]
    per = int(sys.argv[2]) if len(sys.argv) > 2 else 40
    probs = fresh_problems(per)
    payload = b''.join(str(gen.TOPIC_NAMES.index(t)).encode() + b'\t' + to_bytes(p) + b'\n'
                       for t, p, _, _ in probs)
    exe = os.path.join(HERE, 'host', 'engine_driver.exe')
    res = subprocess.run([exe, out], input=payload, capture_output=True, check=True).stdout
    lines = res.replace(b'\r\n', b'\n').split(b'\n')[:-1]
    assert len(lines) == len(probs), (len(lines), len(probs))
    stats = defaultdict(lambda: [0, 0, 0])
    bad = []
    for (t, p, ref, ref_ans), ln in zip(probs, lines):
        txt = from_bytes(ln.replace(b'\x1f', b'\n'))   # 0xAB/0xBB decode to « »
        ans = txt.rsplit('ans: ', 1)[-1] if 'ans: ' in txt else None
        s = stats[t]
        s[0] += 1
        s[1] += ans == ref_ans
        s[2] += txt == ref
        if ans != ref_ans:
            bad.append((t, p, txt, ref))
    txt, acc = report(stats)
    print(txt)
    random.Random(1).shuffle(bad)
    for t, p, o, r in bad[:10]:
        print(f"\n--- [{t}] {p}\nENGINE:\n{o}\nREF:\n{r}")


if __name__ == '__main__':
    main()
