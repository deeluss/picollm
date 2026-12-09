"""Solve every topic's on-screen example (the EXAMPLE button) with the C engine."""
import os
import re
import subprocess
import sys

import gen
from charmap import from_bytes

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    src = open(os.path.join(HERE, 'ce', 'src', 'main.c'), encoding='utf-8').read()
    block = src[src.index('topic_hint[PICO_NTOPIC] = {'):]
    block = block[:block.index('};')]
    raw = re.findall(r'"((?:[^"\\]|\\.)*)"', block)
    hints = [bytes(h, 'latin-1').decode('unicode_escape').encode('latin-1') for h in raw]
    assert len(hints) == 27, len(hints)
    payload = b''.join(str(i).encode() + b'\t' + h + b'\n' for i, h in enumerate(hints))
    exe = os.path.join(HERE, 'host', 'engine_driver.exe')
    out = subprocess.run([exe, os.path.join(HERE, 'out')], input=payload, capture_output=True,
                         check=True).stdout.replace(b'\r\n', b'\n').split(b'\n')
    for i, (h, line) in enumerate(zip(hints, out)):
        txt = from_bytes(line.replace(b'\x1f', b'\n'))
        ans = txt.rsplit('ans: ', 1)[-1] if 'ans: ' in txt else '(no answer)'
        print(f"{gen.TOPIC_NAMES[i]:7s} {from_bytes(h):30s} -> {ans}")


if __name__ == '__main__':
    main()
