"""PicoLLM tool evaluator.

The model writes  «expr»  and the calculator evaluates expr and appends the
result text.  This module is the reference implementation used to build the
training data; ce/src/calc.c mirrors it rule for rule so the calculator
produces the same strings the model saw during training.

Values are exact (Fraction coefficient * sqrt(squarefree radical)) whenever
possible, and fall back to floating point otherwise.
"""
import math
import struct
from fractions import Fraction

LIM = 2**31 - 1          # exact numerators/denominators must fit in int32
RADMAX = 1_000_000       # largest radicand we simplify exactly
MAXPOW = 64              # largest integer exponent done exactly


class Undef(Exception):
    pass


def f32(x):
    """Round a Python float to IEEE single precision (the calculator's float)."""
    try:
        return struct.unpack('f', struct.pack('f', x))[0]
    except OverflowError:
        return math.inf if x > 0 else -math.inf


class V:
    """c*sqrt(r) exact (f is None) or float f.  d: prefer decimal output.
    s: a text result (pair/mode) that cannot be used in arithmetic."""
    __slots__ = ('c', 'r', 'f', 'd', 's')

    def __init__(self, c=None, r=1, f=None, d=False, s=None):
        self.c, self.r, self.f, self.d, self.s = c, r, f, d, s

    @property
    def exact(self):
        return self.f is None and self.s is None

    def val(self):
        if self.s is not None:
            raise Undef
        if self.f is not None:
            return self.f
        q = f32(f32(float(self.c.numerator)) / f32(float(self.c.denominator)))
        return q if self.r == 1 else f32(q * f32(math.sqrt(self.r)))


def fits(fr):
    return abs(fr.numerator) <= LIM and fr.denominator <= LIM


def mk(c, r=1, d=False):
    """Build an exact value, simplifying the radical; float on overflow."""
    c = Fraction(c)
    if c == 0 or r == 0:
        return V(Fraction(0), 1, d=d)
    if not fits(c):
        return V(f=rf(c, r), d=d)
    if r > 1:
        if r > RADMAX:
            return V(f=rf(c, r), d=d)
        k, n = sqfree(r)
        c = c * k
        r = n
    if not fits(c):
        return V(f=rf(c, r), d=d)
    return V(c, r, d=d)


def rf(c, r):
    """float value of c*sqrt(r), rounded the way the calculator does it."""
    q = f32(f32(float(c.numerator)) / f32(float(c.denominator)))
    return q if r == 1 else f32(q * f32(math.sqrt(r)))


def sqfree(n):
    """n = k*k*m with m squarefree.  Returns (k, m)."""
    k, i = 1, 2
    while i * i <= n:
        while n % (i * i) == 0:
            n //= i * i
            k *= i
        i += 1
    return k, n


def fl(x, d=False):
    x = f32(x)
    if math.isnan(x) or math.isinf(x):
        raise Undef
    return V(f=x, d=d)


def add(a, b, sign=1):
    d = a.d or b.d
    if a.exact and b.exact:
        if b.c == 0:
            return V(a.c, a.r, d=d)
        if a.c == 0:
            return V(b.c * sign, b.r, d=d) if fits(b.c * sign) else fl(sign * b.val(), d)
        if a.r == b.r:
            return mk(a.c + sign * b.c, a.r, d)
    return fl(f32(a.val() + sign * b.val()), d)


def mul(a, b):
    d = a.d or b.d
    if a.exact and b.exact:
        r = a.r * b.r
        if r > RADMAX:
            return fl(f32(a.val() * b.val()), d)
        return mk(a.c * b.c, r, d)
    return fl(f32(a.val() * b.val()), d)


def div(a, b):
    d = a.d or b.d
    if b.exact and b.c == 0:
        raise Undef
    if a.exact and b.exact:
        # (a.c sqrt a.r)/(b.c sqrt b.r) = a.c/(b.c*b.r) * sqrt(a.r*b.r)
        r = a.r * b.r
        if r > RADMAX:
            return fl(f32(a.val() / b.val()), d)
        return mk(a.c / (b.c * b.r), r, d)
    bv = b.val()
    if bv == 0:
        raise Undef
    return fl(f32(a.val() / bv), d)


def vsqrt(a):
    if a.exact and a.r == 1:
        if a.c < 0:
            raise Undef
        # sqrt(p/q) = sqrt(p*q)/q
        p, q = a.c.numerator, a.c.denominator
        n = p * q
        if n > RADMAX:
            return fl(math.sqrt(a.val()), a.d)
        return mk(Fraction(1, q), n, a.d)
    v = a.val()
    if v < 0:
        raise Undef
    return fl(math.sqrt(v), a.d)


def vpow(a, b):
    d = a.d or b.d
    if b.exact and b.r == 1 and b.c.denominator == 1:
        n = b.c.numerator
        if a.exact and abs(n) <= MAXPOW:
            if a.c == 0:
                if n < 0:
                    raise Undef
                return V(Fraction(1 if n == 0 else 0), 1, d=d)
            res = V(Fraction(1), 1, d=d)
            base = V(a.c, a.r, d=d)
            m = abs(n)
            while m:
                if m & 1:
                    res = mul(res, base)
                m >>= 1
                if m:
                    base = mul(base, base)
            if n < 0:
                res = div(V(Fraction(1), 1, d=d), res)
            return res
        x = a.val()
        if x == 0 and n < 0:
            raise Undef
        try:
            return fl(f32(x ** n), d)
        except OverflowError:
            raise Undef
    if b.exact and b.r == 1 and b.c == Fraction(1, 2):
        r = vsqrt(a)
        r.d = d
        return r
    x, y = a.val(), b.val()
    if x < 0:
        raise Undef
    if x == 0:
        if y <= 0:
            raise Undef
        return V(Fraction(0), 1, d=d)
    try:
        return fl(f32(math.exp(f32(y * f32(math.log(x))))), d)
    except OverflowError:
        raise Undef


# ---- exact trig table (degrees) -------------------------------------------
H = Fraction(1, 2)
SIN_TAB = {0: (0, 1), 30: (H, 1), 45: (H, 2), 60: (H, 3), 90: (1, 1)}


def sin_exact(deg):
    a = deg % 360
    sign = 1
    if a >= 180:
        a -= 180
        sign = -1
    if a > 90:
        a = 180 - a
    if a in SIN_TAB:
        c, r = SIN_TAB[a]
        return mk(Fraction(c) * sign, r)
    return None


def is_int_deg(a):
    return a.exact and a.r == 1 and a.c.denominator == 1


def trig(name, a):
    if name in ('sin', 'cos', 'tan') and is_int_deg(a):
        deg = a.c.numerator
        s = sin_exact(deg)
        c = sin_exact(deg + 90)
        if s is not None and c is not None:
            if name == 'sin':
                s.d = a.d
                return s
            if name == 'cos':
                c.d = a.d
                return c
            if c.c == 0:
                raise Undef
            r = div(s, c)
            r.d = a.d
            return r
    x = a.val()
    rad = f32(x * f32(0.017453292519943295))     # single precision, like the calculator
    if name == 'sin':
        return fl(math.sin(rad), a.d)
    if name == 'cos':
        return fl(math.cos(rad), a.d)
    c = f32(math.cos(rad))
    if abs(c) < 1e-6:
        raise Undef
    return fl(math.tan(rad), a.d)


def same(a, b):
    return a.exact and b.exact and a.c == b.c and a.r == b.r


def atrig(name, a):
    if a.exact:
        if name == 'asin':
            rng = range(-90, 91, 15)
        elif name == 'acos':
            rng = range(0, 181, 15)
        else:
            rng = range(-75, 76, 15)
        for deg in rng:
            t = V(Fraction(deg), 1)
            try:
                v = trig({'asin': 'sin', 'acos': 'cos', 'atan': 'tan'}[name], t)
            except Undef:
                continue
            if v.exact and same(v, a):
                return V(Fraction(deg), 1, d=a.d)
    x = a.val()
    if name in ('asin', 'acos') and (x < -1 or x > 1):
        raise Undef
    f = {'asin': math.asin, 'acos': math.acos, 'atan': math.atan}[name](x)
    return fl(f32(f32(f32(f) * 180) / f32(math.pi)), a.d)


def ilog(base, x):
    """Integer k with base^k == x (exact rationals), else None."""
    if base <= 0 or base == 1 or x <= 0:
        return None
    for k in range(-30, 31):
        try:
            p = base ** k
        except (OverflowError, ZeroDivisionError):
            continue
        if not fits(p) and abs(k) > 1:
            continue
        if p == x:
            return k
    return None


def vlog(args):
    if len(args) == 1:
        b, x = V(Fraction(10), 1), args[0]
    elif len(args) == 2:
        b, x = args
    else:
        raise Undef
    d = b.d or x.d
    if b.exact and x.exact and b.r == 1 and x.r == 1:
        k = ilog(b.c, x.c)
        if k is not None:
            return V(Fraction(k), 1, d=d)
    bv, xv = b.val(), x.val()
    if bv <= 0 or bv == 1 or xv <= 0:
        raise Undef
    return fl(f32(math.log(xv)) / f32(math.log(bv)), d)


def erf(x):
    # Abramowitz & Stegun 7.1.26 (same formula on the calculator)
    s = 1 if x >= 0 else -1
    x = abs(x)
    t = 1 / (1 + 0.3275911 * x)
    y = 1 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t
              - 0.284496736) * t + 0.254829592) * t * math.exp(-x * x)
    return s * y


def phi(z):
    return 0.5 * (1 + erf(z / math.sqrt(2)))


def need_int(v):
    if not (v.exact and v.r == 1 and v.c.denominator == 1):
        raise Undef
    return v.c.numerator


def exact_list(args):
    if not args or not all(a.exact and a.r == 1 for a in args):
        raise Undef
    return [a.c for a in args]


def mean_of(xs):
    return Fraction(sum(xs), len(xs))


def call(name, args):
    if name in ('√', 'sqrt'):
        if len(args) != 1:
            raise Undef
        return vsqrt(args[0])
    if name in ('sin', 'cos', 'tan'):
        return trig(name, args[0])
    if name in ('asin', 'acos', 'atan'):
        return atrig(name, args[0])
    if name == 'log':
        return vlog(args)
    if name == 'ln':
        a = args[0]
        if a.exact and a.r == 1 and a.c == 1:
            return V(Fraction(0), 1, d=a.d)
        x = a.val()
        if x <= 0:
            raise Undef
        return fl(math.log(x), a.d)
    if name == 'exp':
        a = args[0]
        if a.exact and a.c == 0:
            return V(Fraction(1), 1, d=a.d)
        return fl(math.exp(a.val()), a.d)
    if name == 'abs':
        a = args[0]
        if a.exact:
            return V(abs(a.c), a.r, d=a.d)
        return fl(abs(a.val()), a.d)
    if name in ('ncr', 'npr'):
        n, k = need_int(args[0]), need_int(args[1])
        if n < 0 or k < 0 or k > n or n > 200:
            raise Undef
        v = math.comb(n, k) if name == 'ncr' else math.perm(n, k)
        return mk(Fraction(v)) if v <= LIM else fl(float(v))
    if name == 'gcd':
        a, b = need_int(args[0]), need_int(args[1])
        return V(Fraction(math.gcd(a, b)), 1)
    if name == 'pair':
        s, p = need_int(args[0]), need_int(args[1])
        if abs(p) > 1_000_000 or abs(s) > 1_000_000:
            raise Undef
        if p == 0:
            m, n = sorted((0, s))
            return V(s=f"{m},{n}")
        for dd in range(1, int(math.isqrt(abs(p))) + 1):
            if p % dd:
                continue
            for m in (dd, -dd):
                n = p // m
                if m + n == s:
                    m2, n2 = sorted((m, n))
                    return V(s=f"{m2},{n2}")
        return V(s="none")
    if name in ('mean', 'med', 'mode', 'max', 'min', 'ss', 'sx', 'sig', 'len'):
        if any(not a.exact or a.r != 1 for a in args):
            raise Undef
        xs = exact_list(args)
        n = len(xs)
        if name == 'len':
            return V(Fraction(n), 1)
        if name == 'max':
            return V(max(xs), 1, d=any(a.d for a in args))
        if name == 'min':
            return V(min(xs), 1, d=any(a.d for a in args))
        if name == 'mean':
            return mk(mean_of(xs), 1, True)
        if name == 'med':
            ys = sorted(xs)
            if n % 2:
                return V(ys[n // 2], 1, d=True)
            return mk((ys[n // 2 - 1] + ys[n // 2]) / 2, 1, True)
        if name == 'mode':
            cnt = {}
            for x in xs:
                cnt[x] = cnt.get(x, 0) + 1
            top = max(cnt.values())
            if top == 1:
                return V(s="none")
            vals = sorted(x for x, c in cnt.items() if c == top)
            return V(s=",".join(fmt(V(x, 1, d=True)) for x in vals))
        m = mean_of(xs)
        ss = sum((x - m) ** 2 for x in xs)
        if not fits(ss):
            raise Undef
        if name == 'ss':
            return mk(ss, 1, True)
        if name == 'sx':
            if n < 2:
                raise Undef
            r = vsqrt(mk(ss / (n - 1), 1, True))
            r.d = True
            return r
        if name == 'sig':
            r = vsqrt(mk(ss / n, 1, True))
            r.d = True
            return r
    if name == 'dec':
        a = args[0]
        return V(a.c, a.r, a.f, True, a.s)
    if name == 'ncdf':
        lo, hi = args[0].val(), args[1].val()
        return fl(phi(hi) - phi(lo), True)
    raise Undef


# ---- parser -----------------------------------------------------------------
FUNCS = ('sqrt', 'sin', 'cos', 'tan', 'asin', 'acos', 'atan', 'log', 'ln',
         'exp', 'abs', 'ncr', 'npr', 'gcd', 'pair', 'mean', 'med', 'mode',
         'max', 'min', 'ss', 'sx', 'sig', 'len', 'dec', 'ncdf')


class P:
    def __init__(self, s, L):
        self.s, self.i, self.L = s, 0, L

    def peek(self):
        return self.s[self.i] if self.i < len(self.s) else ''

    def eat(self, ch):
        if self.peek() == ch:
            self.i += 1
            return True
        return False

    def expr(self):
        v = self.term()
        while True:
            if self.eat('+'):
                v = add(v, self.term())
            elif self.eat('-'):
                v = add(v, self.term(), -1)
            else:
                return v

    def term(self):
        v = self.unary()
        while True:
            if self.eat('*'):
                v = mul(v, self.unary())
            elif self.eat('/'):
                v = div(v, self.unary())
            elif self.peek() in ('√', 'π', '('):
                v = mul(v, self.power())      # implicit: 2√3, 3π, 2(5)
            else:
                return v

    def unary(self):
        if self.eat('-'):
            v = self.unary()
            if v.exact:
                return V(-v.c, v.r, d=v.d)
            return fl(-v.val(), v.d)
        if self.eat('+'):
            return self.unary()
        return self.power()

    def power(self):
        v = self.postfix()
        if self.eat('^'):
            v = vpow(v, self.unary())
        return v

    def postfix(self):
        v = self.primary()
        while self.eat('!'):
            n = need_int(v)
            if n < 0 or n > 20:
                raise Undef
            f = math.factorial(n)
            v = mk(Fraction(f)) if f <= LIM else fl(float(f))
        return v

    def args(self):
        out = []
        if not self.eat('('):
            raise Undef
        while True:
            if self.peek() == 'L' and self.s[self.i + 1:self.i + 2] in (')', ','):
                self.i += 1
                out.extend(self.L)
            else:
                out.append(self.expr())
            if self.eat(','):
                continue
            if self.eat(')'):
                return out
            raise Undef

    def primary(self):
        ch = self.peek()
        if ch.isdigit() or ch == '.':
            j = self.i
            while self.peek().isdigit():
                self.i += 1
            dec = False
            if self.peek() == '.':
                dec = True
                self.i += 1
                while self.peek().isdigit():
                    self.i += 1
            txt = self.s[j:self.i]
            if txt == '.':
                raise Undef
            fr = Fraction(txt)
            if not fits(fr):
                return fl(float(fr), dec)
            return V(fr, 1, d=dec)
        if self.eat('('):
            v = self.expr()
            if not self.eat(')'):
                raise Undef
            return v
        if self.eat('π'):
            return fl(math.pi)
        if self.eat('√'):
            if self.peek() == '(':
                a = self.args()
                if len(a) != 1:
                    raise Undef
                return vsqrt(a[0])
            return vsqrt(self.primary())      # √29
        for name in sorted(FUNCS, key=len, reverse=True):
            if self.s.startswith(name + '(', self.i):
                self.i += len(name)
                return call(name, self.args())
        if self.eat('e'):
            return fl(math.e)
        raise Undef


def prompt_list(prompt):
    """All numbers in the prompt, in order (the calculator's L)."""
    out, i, s = [], 0, prompt
    while i < len(s):
        ch = s[i]
        neg = False
        if ch == '-' and i + 1 < len(s) and (s[i + 1].isdigit() or s[i + 1] == '.') and \
                (i == 0 or not (s[i - 1].isalnum() or s[i - 1] in ').')):
            neg = True
            i += 1
            ch = s[i]
        if ch.isdigit() or (ch == '.' and i + 1 < len(s) and s[i + 1].isdigit()):
            j = i
            while i < len(s) and s[i].isdigit():
                i += 1
            if i < len(s) and s[i] == '.' and i + 1 < len(s) and s[i + 1].isdigit():
                i += 1
                while i < len(s) and s[i].isdigit():
                    i += 1
            fr = Fraction(s[j:i])
            if neg:
                fr = -fr
            d = '.' in s[j:i]
            out.append(V(fr, 1, d=d) if fits(fr) else fl(float(fr)))
        else:
            i += 1
    return out


# ---- formatting ---------------------------------------------------------------
def fmt_int(n):
    return str(n)


def fmt_frac(c):
    if c.denominator == 1:
        return str(c.numerator)
    return f"{c.numerator}/{c.denominator}"


def fmt_float(x):
    x = f32(x)
    if math.isnan(x) or math.isinf(x):
        return "undef"
    neg = x < 0
    a = abs(x)
    if a >= 1e7:
        e = 0
        m = a
        while m >= 10:
            m = f32(m / 10)
            e += 1
        t = int(f32(m * 1000) + 0.5)
        if t >= 10000:
            t //= 10
            e += 1
        s = f"{t // 1000}.{t % 1000:03d}".rstrip('0').rstrip('.') + f"e{e}"
        return ('-' if neg else '') + s
    t = int(f32(f32(a * 1000) + f32(0.5)))
    ip, fp = t // 1000, t % 1000
    s = str(ip)
    if fp:
        s += "." + f"{fp:03d}".rstrip('0')
    if s == "0":
        neg = False
    return ('-' if neg else '') + s


def fmt(v):
    if v.s is not None:
        return v.s
    if v.f is not None:
        return fmt_float(v.f)
    c, r = v.c, v.r
    if v.d and not (r == 1 and c.denominator == 1):
        return fmt_float(v.val())
    if r == 1:
        return fmt_frac(c)
    p, q = c.numerator, c.denominator
    sign = '-' if p < 0 else ''
    p = abs(p)
    s = sign + ('' if p == 1 else str(p)) + '√' + str(r)
    if q != 1:
        s += '/' + str(q)
    return s


def evaluate(expr, prompt=''):
    """Evaluate a tool expression; returns the result text."""
    try:
        p = P(expr, prompt_list(prompt))
        v = p.expr()
        if p.i != len(expr):
            return "undef"
        return fmt(v)
    except (Undef, ZeroDivisionError, ValueError, OverflowError, IndexError):
        return "undef"


if __name__ == '__main__':
    tests = ["11+7", "18/3", "4/6", "√(8)", "√(3^2+5^2)", "dec(√(34))", "sin(30)",
             "cos(135)", "tan(60)", "tan(90)", "sin(40)", "atan(3/4)", "asin(1/2)",
             "log(2,32)", "ln(20)/ln(3)", "log(1000)", "pair(5,6)", "pair(-1,-12)",
             "pair(3,7)", "ncr(10,3)", "5!", "mean(L)", "med(L)", "mode(L)", "sx(L)",
             "ss(L)", "1000*(1+0.05)^10", "2^-3", "(-5)^2-4*1*6", "10*sin(45)/sin(30)",
             "√(5^2+7^2-2*5*7*cos(60))", "acos(1/2)", "ncdf(-99,1.5)", "3*-5", "-2^2",
             "π*5^2", "7.5/2", "√(-4)", "1/0", "gcd(12,18)", "0.3*0.5"]
    for t in tests:
        print(f"{t:32s} -> {evaluate(t, '2,4,4,5,7')}")
