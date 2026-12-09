"""Check the C classifier against the Python one, and try some typed questions."""
import os
import struct
import subprocess
import sys

import numpy as np

import classify as C
import gen
from charmap import from_bytes, to_bytes

HERE = os.path.dirname(os.path.abspath(__file__))


def py_top(text, Wq, scale, bias):
    f = C.features(to_bytes(text))
    cnt = np.bincount(f, minlength=C.NB).astype(np.float32)
    norm = 1 / np.sqrt((cnt ** 2).sum()) if cnt.any() else 0
    logit = bias + (cnt @ Wq.astype(np.float32)) * scale * norm
    return list(np.argsort(-logit)[:3])


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    blob = open(os.path.join(HERE, 'out', 'classifier.bin'), 'rb').read()
    nb, nt = struct.unpack('<HB', blob[4:7])
    bias = np.frombuffer(blob[8:8 + 4 * nt], np.float32)
    scale = np.frombuffer(blob[8 + 4 * nt:8 + 8 * nt], np.float32)
    Wq = np.frombuffer(blob[8 + 8 * nt:], np.int8).reshape(nb, nt)
    texts, labels = C.make_data(60, 7)
    asks = ["derivative of 3x^4-2x^2", "factor x^2+5x+6", "solve 3x-7=11", "distance between (1,2),(4,6)",
            "integrate 3x^2+2x", "area of circle r=5", "slope of (1,2),(3,8)", "mean of 2,4,4,5,7",
            "standard deviation of 2,4,4,5,7", "sin(30)", "expand (x+3)(x-5)", "x^2-5x+6=0",
            "tangent line x^2-3x,x=2", "a 13 ft ladder leans on a wall. the base is 5 ft from the wall. how high does it reach?",
            "limit x=2,(x^2-4)/(x-2)", "ncr 10,3", "volume of sphere r=3", "2,5,8,a20"]
    allt = texts + asks
    payload = b''.join(to_bytes(t) + b'\n' for t in allt)
    res = subprocess.run([os.path.join(HERE, 'host', 'classify_driver.exe'), os.path.join(HERE, 'out', 'classifier.bin')],
                         input=payload, capture_output=True, check=True).stdout.replace(b'\r\n', b'\n').split(b'\n')
    agree = right = 0
    for t, y, line in zip(texts, labels, res):
        head = line.split(b'|')[0].split()
        ct = [int(v) for v in head[:3]]
        if ct == py_top(t, Wq, scale, bias):
            agree += 1
        right += ct[0] == y
    print(f"C vs Python top-3 identical: {agree}/{len(texts)};  C top-1 correct {right}/{len(texts)}")
    for t, line in zip(asks, res[len(texts):]):
        head, stripped = line.split(b'|', 1)
        v = [int(x) for x in head.split()]
        tops = ', '.join(f"{gen.TOPIC_NAMES[v[i]]} {v[3 + i]}%" for i in range(3))
        print(f"  {t[:44]:44s} -> {tops:34s} model gets: {from_bytes(stripped)[:40]}")


if __name__ == '__main__':
    main()
