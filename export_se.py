"""Quantize the small checkpoint and pack it for PicoLLM Silver (TI-84 Plus Silver Edition).

python export_se.py ckpt_se/pico_se.pt out_se/
  -> out_se/psil0.bin .. psilN.bin (archived AppVars PSIL0..PSILN on the calculator)
     and, if CEdev's convbin is found, PSIL0.8xv .. (TI-83+/84+ AppVars).

The model is one logical stream split into AppVars of at most CHUNK bytes.  An
"address" is (chunk << 16) | offset-in-chunk; nothing a reader fetches at once
straddles two chunks.  Layout must match silver/src/engine_se.c.

chunk 0 begins with the header:
  0    "PSIL", ver=1, d, layers, heads, hd, ff(u16), ctx(u16), nchunk, 0, 0     16 bytes
  16   kscale[L], vscale[L]                                       (float)
       addr of: emb, pos, then per layer q k v o up down           (u32 each)
       addr of gains (g1[L][D], g2[L][D], gf[D] float), char2tok[256],
       token offsets (u16[256], relative to the token text), token text
Each matrix row is: scale (float), rowsum (u16), sum of squares of the stored bytes (u32),
then cols bytes (int8 + 128).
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
from export import calibrate, quant_rows
from model import Cfg, Pico

CHUNK = 60000
CONVBIN = r"C:\CEdev\bin\convbin.exe"


class Stream:
    def __init__(self):
        self.chunks = [bytearray()]

    def place(self, blob):
        """append blob whole inside one chunk; return its address"""
        if len(self.chunks[-1]) + len(blob) > CHUNK:
            self.chunks.append(bytearray())
        c = self.chunks[-1]
        addr = (len(self.chunks) - 1) << 16 | len(c)
        c += blob
        return addr


def main():
    ck_path = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else 'out_se'
    data_dir = sys.argv[3] if len(sys.argv) > 3 else 'data_ft'
    os.makedirs(out, exist_ok=True)
    ck = torch.load(ck_path, map_location='cuda')
    c = Cfg(**ck['cfg'])
    model = Pico(c).cuda().eval()
    model.load_state_dict(ck['model'])
    sd = {k: v.float().cpu().numpy() for k, v in model.state_dict().items()}
    X = np.load(os.path.join(data_dir, 'X2.npy'), mmap_mode='r')
    Xs = np.asarray(X[:20000])
    Xs = Xs[(Xs != 0).sum(1) <= c.ctx][:3000, :c.ctx]    # only sequences that fit the context
    ks, vs = calibrate(model, Xs)
    print("kscale", [f"{v:.4f}" for v in ks], "vscale", [f"{v:.4f}" for v in vs])

    L = c.layers
    nmats = 2 + 6 * L
    hdr_len = 16 + 8 * L + 4 * nmats + 4 * 4
    s = Stream()
    s.place(bytes(hdr_len))                      # filled in at the end

    names = ['emb.weight', 'pos.weight']
    for l in range(L):
        p = f'blocks.{l}.'
        names += [p + 'q.weight', p + 'k.weight', p + 'v.weight', p + 'o.weight', p + 'up.weight', p + 'down.weight']
    mat_addr = []
    for n in names:
        u, sc, rs = quant_rows(sd[n])
        assert rs.max() < 65536 and u.shape[1] % 16 == 0
        first = None
        for j in range(len(u)):
            sq = int((u[j].astype(np.int64) ** 2).sum())
            a = s.place(struct.pack('<fHI', float(sc[j]), int(rs[j]), sq) + u[j].tobytes())
            if first is None:
                first = a
            else:  # rows of a matrix are contiguous within their chunk, or restart a chunk
                pass
        mat_addr.append(first)
    # rows may restart in a new chunk part way through a matrix: the reader steps row by row
    # and moves to the next chunk when a row would not fit, exactly as place() did.

    gains = b''
    for l in range(L):
        gains += struct.pack(f'<{c.d}f', *sd[f'blocks.{l}.n1.g'])
    for l in range(L):
        gains += struct.pack(f'<{c.d}f', *sd[f'blocks.{l}.n2.g'])
    gains += struct.pack(f'<{c.d}f', *sd['norm.g'])
    a_gains = s.place(gains)

    c2t = bytearray(256)
    for i, ch in enumerate(CHARS):
        c2t[to_bytes(ch)[0]] = CHAR0 + i
    a_c2t = s.place(bytes(c2t))

    tok = Tok(json.load(open(os.path.join(data_dir, 'merges.json'))))
    text, offs = bytearray(), []
    for i in range(256):
        t = to_bytes(tok.text[i]) if i in tok.text else b''
        offs.append(len(text))
        text += bytes([len(t)]) + t
    a_toff = s.place(struct.pack('<256H', *offs))
    a_text = s.place(bytes(text))

    hdr = bytearray(b'PSIL') + bytes([1, c.d, L, c.heads, c.hd]) + struct.pack('<HH', c.ff, c.ctx) \
        + bytes([len(s.chunks), 0, 0])
    hdr += struct.pack(f'<{L}f', *ks) + struct.pack(f'<{L}f', *vs)
    hdr += struct.pack(f'<{nmats}I', *mat_addr)
    hdr += struct.pack('<4I', a_gains, a_c2t, a_toff, a_text)
    assert len(hdr) == hdr_len
    s.chunks[0][:hdr_len] = hdr

    total = sum(len(ch) for ch in s.chunks)
    print(f"{len(s.chunks)} chunks, {total:,} bytes:", [len(ch) for ch in s.chunks])
    for i, ch in enumerate(s.chunks):
        open(os.path.join(out, f'psil{i}.bin'), 'wb').write(ch)
    if os.path.exists(CONVBIN):
        for i in range(len(s.chunks)):
            name = f'PSIL{i}'
            subprocess.run([CONVBIN, '-j', 'bin', '-k', '8xv', '-r', '-n', name,
                            '-i', os.path.join(out, f'psil{i}.bin'), '-o', os.path.join(out, name + '.8xv')],
                           check=True, capture_output=True)
        print("wrote", ', '.join(f'PSIL{i}.8xv' for i in range(len(s.chunks))))


if __name__ == '__main__':
    main()
