"""PicoLLM transformer, sized to run on a TI-84 Plus CE.

d=128, 4 layers, 4 query heads of 32 sharing one key/value head (multi-query
attention keeps the calculator's KV cache at 64 bytes per layer per token),
ReLU MLP of 256, RMSNorm, learned absolute positions, tied embeddings, no biases.
"""
import math
from dataclasses import dataclass

import torch
import torch.nn as nn
import torch.nn.functional as F


@dataclass
class Cfg:
    vocab: int = 256
    ctx: int = 256
    d: int = 128
    layers: int = 4
    heads: int = 4
    hd: int = 32
    ff: int = 256


class RMSNorm(nn.Module):
    def __init__(self, d, eps=1e-5):
        super().__init__()
        self.g = nn.Parameter(torch.ones(d))
        self.eps = eps

    def forward(self, x):
        return x * torch.rsqrt(x.float().pow(2).mean(-1, keepdim=True) + self.eps).to(x.dtype) * self.g


def fq_weight(w):
    """Fake-quantize weights to int8 per output row (for quantization-aware training)."""
    s = w.detach().abs().amax(1, keepdim=True).clamp(min=1e-8) / 127
    return w + ((w / s).round().clamp(-127, 127) * s - w).detach()


def fq_act(x, unsigned=False):
    """Fake-quantize an activation vector per token (8 bits)."""
    top = 255 if unsigned else 127
    s = x.detach().abs().amax(-1, keepdim=True).clamp(min=1e-8) / top
    return x + ((x / s).round() * s - x).detach()


class QLinear(nn.Linear):
    qat = False

    def forward(self, x, unsigned=False):
        if QLinear.qat:
            return F.linear(fq_act(x, unsigned), fq_weight(self.weight))
        return F.linear(x, self.weight)


class Block(nn.Module):
    def __init__(self, c: Cfg):
        super().__init__()
        self.c = c
        self.n1 = RMSNorm(c.d)
        self.q = QLinear(c.d, c.heads * c.hd, bias=False)
        self.k = QLinear(c.d, c.hd, bias=False)
        self.v = QLinear(c.d, c.hd, bias=False)
        self.o = QLinear(c.heads * c.hd, c.d, bias=False)
        self.n2 = RMSNorm(c.d)
        self.up = QLinear(c.d, c.ff, bias=False)
        self.down = QLinear(c.ff, c.d, bias=False)

    def forward(self, x):
        B, T, _ = x.shape
        c = self.c
        h = self.n1(x)
        q = self.q(h).view(B, T, c.heads, c.hd).transpose(1, 2)
        k = self.k(h).view(B, T, 1, c.hd).transpose(1, 2).expand(B, c.heads, T, c.hd)
        v = self.v(h).view(B, T, 1, c.hd).transpose(1, 2).expand(B, c.heads, T, c.hd)
        if QLinear.qat:
            q, k, v = fq_act(q), fq_act(k), fq_act(v)
        a = F.scaled_dot_product_attention(q, k, v, is_causal=True)
        x = x + self.o(a.transpose(1, 2).reshape(B, T, c.heads * c.hd))
        h = torch.relu(self.up(self.n2(x)))
        return x + self.down(h, unsigned=True)


class Pico(nn.Module):
    def __init__(self, c: Cfg = Cfg()):
        super().__init__()
        self.c = c
        self.emb = nn.Embedding(c.vocab, c.d)
        self.pos = nn.Embedding(c.ctx, c.d)
        self.blocks = nn.ModuleList(Block(c) for _ in range(c.layers))
        self.norm = RMSNorm(c.d)
        self.apply(self._init)
        for b in self.blocks:
            nn.init.normal_(b.o.weight, std=0.02 / math.sqrt(2 * c.layers))
            nn.init.normal_(b.down.weight, std=0.02 / math.sqrt(2 * c.layers))

    @staticmethod
    def _init(m):
        if isinstance(m, (nn.Linear, nn.Embedding)):
            nn.init.normal_(m.weight, std=0.02)

    def forward(self, idx):
        B, T = idx.shape
        x = self.emb(idx) + self.pos(torch.arange(T, device=idx.device))
        for b in self.blocks:
            x = b(x)
        h = self.norm(x)
        w = self.emb.weight
        if QLinear.qat:
            h, w = fq_act(h), fq_weight(w)
        return h @ w.t()

    def nparams(self):
        return sum(p.numel() for p in self.parameters())
