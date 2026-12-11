"""Train PicoLLM on the generated dataset.

python train.py --steps 40000 --out ckpt/pico.pt
python train.py --resume ckpt/pico.pt --qat --steps 4000 --lr 3e-4 --out ckpt/pico_qat.pt
"""
import argparse
import math
import os
import sys
import time

import numpy as np
import torch
import torch.nn.functional as F

from model import Cfg, Pico, QLinear


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--data', default='data')
    ap.add_argument('--steps', type=int, default=40000)
    ap.add_argument('--bs', type=int, default=128)
    ap.add_argument('--lr', type=float, default=2e-3)
    ap.add_argument('--warmup', type=int, default=600)
    ap.add_argument('--wd', type=float, default=0.05)
    ap.add_argument('--resume', default=None)
    ap.add_argument('--qat', action='store_true')
    ap.add_argument('--out', default='ckpt/pico.pt')
    ap.add_argument('--seed', type=int, default=0)
    # model size (defaults = the CE model); the Silver Edition model is smaller
    ap.add_argument('--d', type=int, default=128)
    ap.add_argument('--layers', type=int, default=4)
    ap.add_argument('--heads', type=int, default=4)
    ap.add_argument('--hd', type=int, default=32)
    ap.add_argument('--ff', type=int, default=256)
    ap.add_argument('--ctx', type=int, default=256)
    a = ap.parse_args()
    sys.stdout.reconfigure(line_buffering=True)
    torch.manual_seed(a.seed)
    dev = 'cuda'

    X = torch.from_numpy(np.load(os.path.join(a.data, 'X1.npy'))).to(dev)
    M = torch.from_numpy(np.load(os.path.join(a.data, 'M1.npy'))).to(dev)
    Xv = torch.from_numpy(np.load(os.path.join(a.data, 'X2.npy'))[:4096]).to(dev)
    Mv = torch.from_numpy(np.load(os.path.join(a.data, 'M2.npy'))[:4096]).to(dev)
    if a.ctx < X.shape[1]:
        # a shorter context: keep only problems whose whole solution fits
        keep = (X != 0).sum(1) <= a.ctx
        X, M = X[keep][:, :a.ctx].contiguous(), M[keep][:, :a.ctx].contiguous()
        keep = (Xv != 0).sum(1) <= a.ctx
        Xv, Mv = Xv[keep][:, :a.ctx].contiguous(), Mv[keep][:, :a.ctx].contiguous()
    lens = (X != 0).sum(1)
    print(f"train {len(X):,} seqs, {int(lens.sum()):,} tokens")

    cfg = Cfg(ctx=a.ctx, d=a.d, layers=a.layers, heads=a.heads, hd=a.hd, ff=a.ff)
    model = Pico(cfg).to(dev)
    if a.resume:
        model.load_state_dict(torch.load(a.resume, map_location=dev)['model'])
    QLinear.qat = a.qat
    print(f"params {model.nparams():,}  qat={a.qat}")

    decay = [p for n, p in model.named_parameters() if p.dim() >= 2]
    nodecay = [p for n, p in model.named_parameters() if p.dim() < 2]
    opt = torch.optim.AdamW([{'params': decay, 'weight_decay': a.wd},
                             {'params': nodecay, 'weight_decay': 0.0}],
                            lr=a.lr, betas=(0.9, 0.95), fused=True)

    def lr_at(s):
        if s < a.warmup:
            return a.lr * (s + 1) / a.warmup
        p = (s - a.warmup) / max(1, a.steps - a.warmup)
        return a.lr * (0.05 + 0.95 * 0.5 * (1 + math.cos(math.pi * p)))

    def loss_on(xb, mb):
        T = int((xb != 0).sum(1).max())
        xb, mb = xb[:, :T].long(), mb[:, :T]
        with torch.autocast('cuda', dtype=torch.bfloat16):
            logits = model(xb[:, :-1])
        tgt = xb[:, 1:]
        m = mb[:, 1:].bool()
        return F.cross_entropy(logits.float()[m], tgt[m])

    @torch.no_grad()
    def val_loss():
        model.eval()
        tot = 0.0
        for i in range(0, len(Xv), 512):
            tot += loss_on(Xv[i:i + 512], Mv[i:i + 512]).item()
        model.train()
        return tot / math.ceil(len(Xv) / 512)

    os.makedirs(os.path.dirname(a.out) or '.', exist_ok=True)
    t0 = time.time()
    ema = None
    for step in range(a.steps):
        for g in opt.param_groups:
            g['lr'] = lr_at(step)
        idx = torch.randint(0, len(X), (a.bs,), device=dev)
        loss = loss_on(X[idx], M[idx])
        opt.zero_grad(set_to_none=True)
        loss.backward()
        torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
        opt.step()
        ema = loss.item() if ema is None else 0.98 * ema + 0.02 * loss.item()
        if step % 500 == 0 or step == a.steps - 1:
            vl = val_loss() if step % 2000 == 0 or step == a.steps - 1 else float('nan')
            el = time.time() - t0
            print(f"step {step:6d}  loss {ema:.4f}  val {vl:.4f}  lr {lr_at(step):.2e}  "
                  f"{el / 60:.1f} min  ({(step + 1) / el:.1f} it/s)")
        if (step + 1) % 5000 == 0 or step == a.steps - 1:
            torch.save({'model': model.state_dict(), 'cfg': cfg.__dict__, 'step': step + 1}, a.out)
    print("saved", a.out)


if __name__ == '__main__':
    main()
