"""Quantize a checkpoint and pack it for the calculator.

python export.py ckpt/pico.pt out/
  -> out/meta.bin (PICOM), out/w0.bin..w7.bin (PICOW0..7)
     and, if CEdev's convbin is found, archived .8xv AppVars.
Layout must match ce/src/engine.c.
"""
import json
import os
import struct
import subprocess
import sys

import numpy as np
import torch

from charmap import to_bytes
from data import CHAR0, CHARS, Tok
from model import Cfg, Pico

CHUNK = 64512
NCHUNK = 8
CONVBIN = r"C:\CEdev\bin\convbin.exe"


def quant_rows(w):
    """int8 per-row symmetric. returns (uint8 rows (+128), scales, rowsums)."""
    w = w.astype(np.float32)
    s = np.abs(w).max(1) / 127.0
    s[s == 0] = 1e-8
    q = np.clip(np.round(w / s[:, None]), -127, 127).astype(np.int32)
    u = (q + 128).astype(np.uint8)
    return u, s.astype(np.float32), u.astype(np.int64).sum(1)


@torch.no_grad()
def calibrate(model, X, n=3000):
    """Largest |k| and |v| per layer over real training sequences."""
    mk = [0.0] * model.c.layers
    mv = [0.0] * model.c.layers
    hooks = []
    for i, b in enumerate(model.blocks):
        hooks.append(b.k.register_forward_hook(lambda m, a, o, i=i: mk.__setitem__(i, max(mk[i], o.abs().max().item()))))
        hooks.append(b.v.register_forward_hook(lambda m, a, o, i=i: mv.__setitem__(i, max(mv[i], o.abs().max().item()))))
    for j in range(0, n, 250):
        xb = torch.from_numpy(X[j:j + 250].astype(np.int64)).cuda()
        T = int((xb != 0).sum(1).max())
        model(xb[:, :T])
    for h in hooks:
        h.remove()
    return [m / 127 for m in mk], [m / 127 for m in mv]


def main():
    ck_path = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else 'out'
    os.makedirs(out, exist_ok=True)
    c = Cfg()
    model = Pico(c).cuda().eval()
    model.load_state_dict(torch.load(ck_path, map_location='cuda')['model'])
    sd = {k: v.float().cpu().numpy() for k, v in model.state_dict().items()}
    X = np.load('data/X2.npy', mmap_mode='r')
    ks, vs = calibrate(model, np.asarray(X[:3000]))
    print("kscale", [f"{v:.4f}" for v in ks], "vscale", [f"{v:.4f}" for v in vs])

    mats = [sd['emb.weight'], sd['pos.weight']]
    for l in range(c.layers):
        p = f'blocks.{l}.'
        mats += [sd[p + 'q.weight'], sd[p + 'k.weight'], sd[p + 'v.weight'],
                 sd[p + 'o.weight'], sd[p + 'up.weight'], sd[p + 'down.weight']]

    meta = bytearray(b'PICO')
    meta += bytes([1, c.d, c.layers, c.heads, c.hd]) + struct.pack('<HH', c.ff, c.ctx) + bytes([NCHUNK, 0, 0])
    assert len(meta) == 16
    meta += struct.pack(f'<{c.layers}f', *ks) + struct.pack(f'<{c.layers}f', *vs)
    assert len(meta) == 48
    for l in range(c.layers):
        meta += struct.pack(f'<{c.d}f', *sd[f'blocks.{l}.n1.g'])
    for l in range(c.layers):
        meta += struct.pack(f'<{c.d}f', *sd[f'blocks.{l}.n2.g'])
    meta += struct.pack(f'<{c.d}f', *sd['norm.g'])
    assert len(meta) == 4656
    c2t = bytearray(256)
    for i, ch in enumerate(CHARS):
        c2t[to_bytes(ch)[0]] = CHAR0 + i
    meta += c2t
    assert len(meta) == 4912
    stream = bytearray()
    for w in mats:
        u, s, rs = quant_rows(w)
        assert rs.max() < 65536
        for j in range(len(u)):
            meta += struct.pack('<fH', float(s[j]), int(rs[j]))
        stream += u.tobytes()
    assert len(meta) == 24880, len(meta)
    tok = Tok(json.load(open('data/merges.json')))
    for i in range(256):
        txt = to_bytes(tok.text[i]) if i in tok.text else b''
        meta += bytes([len(txt)]) + txt
    print(f"meta {len(meta):,} bytes, weights {len(stream):,} bytes")
    assert len(meta) <= CHUNK

    open(os.path.join(out, 'meta.bin'), 'wb').write(meta)
    chunks = [stream[i:i + CHUNK] for i in range(0, len(stream), CHUNK)]
    assert len(chunks) == NCHUNK
    for i, ch in enumerate(chunks):
        open(os.path.join(out, f'w{i}.bin'), 'wb').write(ch)
    if os.path.exists(CONVBIN):
        names = [('meta.bin', 'PICOM')] + [(f'w{i}.bin', f'PICOW{i}') for i in range(NCHUNK)]
        for fn, name in names:
            subprocess.run([CONVBIN, '-j', 'bin', '-k', '8xv', '-r', '-n', name,
                            '-i', os.path.join(out, fn), '-o', os.path.join(out, name + '.8xv')],
                           check=True, capture_output=True)
        print("wrote", ', '.join(n + '.8xv' for _, n in names))


if __name__ == '__main__':
    main()
