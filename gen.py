"""PicoLLM training-problem generators (grades 9-12).

Each generator returns (prompt, Sol).  A Sol is a list of segments:
  ('t', text)          text the model writes
  ('c', expr, result)  a tool call «expr» and the result the calculator adds
Prompts use only characters that can be typed on a TI-84 Plus CE with the
PicoLLM key map.  Every solution ends with a line "ans: ...".
"""
import math
import random
import re
from fractions import Fraction as F

import calc

# Topic list: (token name, menu group, menu label, input hint)
TOPICS = [
    ('lin',   'Algebra',   'Linear equations',   '3x-7=11'),
    ('ineq',  'Algebra',   'Inequalities',       '2x+5<13'),
    ('sys',   'Algebra',   'Systems (2 eq)',     '2x+y=7,x-y=2'),
    ('slope', 'Algebra',   'Slope & lines',      '(1,2),(3,8)'),
    ('expand', 'Algebra',  'Expand',             '(x+3)(x-5)'),
    ('fac',   'Algebra',   'Factoring',          'x^2+5x+6'),
    ('quad',  'Algebra',   'Quadratics',         'x^2-5x+6=0'),
    ('expo',  'Algebra',   'Exponents & logs',   '2^x=32'),
    ('func',  'Algebra',   'Functions',          'f(x)=2x+1,f(3)'),
    ('pyth',  'Geometry',  'Pythagorean thm',    'a=3,b=4'),
    ('area',  'Geometry',  'Area & perimeter',   'circle r=5'),
    ('vol',   'Geometry',  'Volume & surface',   'cylinder r=2,h=5'),
    ('dist',  'Geometry',  'Distance & midpt',   '(1,2),(4,6)'),
    ('angle', 'Geometry',  'Angles & polygons',  'triangle 50,60'),
    ('sim',   'Geometry',  'Similar figures',    '3/5=x/20'),
    ('rtrig', 'Precalc',   'Right-tri trig',     'a=30,hyp=10,opp=?'),
    ('unit',  'Precalc',   'Unit circle',        'cos(135)'),
    ('seq',   'Precalc',   'Sequences',          '2,5,8,a20'),
    ('laws',  'Precalc',   'Law sin/cos',        'a=5,b=7,c=60'),
    ('vec',   'Precalc',   'Vectors',            '|(3,4)|'),
    ('lim',   'Calculus',  'Limits',             'x=2,(x^2-4)/(x-2)'),
    ('deriv', 'Calculus',  'Derivatives',        '3x^4-2x^2+5x'),
    ('integ', 'Calculus',  'Integrals',          '3x^2+2x,0,2'),
    ('tang',  'Calculus',  'Tangent lines',      'x^2-3x,x=2'),
    ('desc',  'Stats',     'Mean/median/mode',   '2,4,4,5,7'),
    ('sd',    'Stats',     'Std dev & z',        '2,4,4,5,7'),
    ('prob',  'Stats',     'Probability',        'ncr 10,3'),
]
TOPIC_NAMES = [t[0] for t in TOPICS]


# ---------------------------------------------------------------------------
class Sol:
    def __init__(self, prompt):
        self.prompt = prompt
        self.seg = []

    def w(self, text):
        """Append text; «expr» marks a tool call.  Returns the call results."""
        out = []
        for part in re.split(r'(«[^»]*»)', text):
            if not part:
                continue
            if part.startswith('«'):
                expr = part[1:-1]
                r = calc.evaluate(expr, self.prompt)
                self.seg.append(('c', expr, r))
                out.append(r)
            else:
                if self.seg and self.seg[-1][0] == 't':
                    self.seg[-1] = ('t', self.seg[-1][1] + part)
                else:
                    self.seg.append(('t', part))
        return out[0] if len(out) == 1 else out

    def render(self):
        return ''.join(s[1] if s[0] == 't' else f"«{s[1]}»{s[2]}" for s in self.seg)

    def answer(self):
        txt = self.render()
        return txt.rsplit('ans: ', 1)[-1] if 'ans: ' in txt else None


# ---- formatting helpers -----------------------------------------------------
def n(x):
    """Number to text: int, fraction or short decimal."""
    if isinstance(x, F):
        if x.denominator == 1:
            return str(x.numerator)
        return f"{x.numerator}/{x.denominator}"
    if isinstance(x, float):
        s = f"{x:.3f}".rstrip('0').rstrip('.')
        return '0' if s in ('-0', '') else s
    return str(x)


def pn(x):
    """Number for use inside an expression: negatives in parentheses."""
    s = n(x)
    return f"({s})" if s.startswith('-') else s


def tm(c, v='x', first=False, p=1):
    """One polynomial term c*v^p as text, with a leading sign unless first."""
    if c == 0:
        return ''
    a = abs(c)
    if p == 0 or not v:
        body = n(a)
    else:
        body = ('' if a == 1 else n(a)) + v + (f"^{p}" if p != 1 else '')
    if first:
        return ('-' if c < 0 else '') + body
    return ('-' if c < 0 else '+') + body


def poly(terms, v='x'):
    """terms: list of (coef, power) in the order given."""
    out = ''
    for c, p in terms:
        out += tm(c, v, out == '', p)
    return out or '0'


def binom(v, k):
    """(x+k) as text; k is a result string from the tool."""
    if k == '0':
        return v
    if k.startswith('-'):
        return f"({v}{k})"
    return f"({v}+{k})"


def line_eq(m, b, x='x', y='y'):
    """y=mx+b from result strings m and b."""
    if m == '0':
        mx = ''
    elif m == '1':
        mx = x
    elif m == '-1':
        mx = '-' + x
    else:
        mx = m + x
    if b == '0':
        rest = ''
    elif b.startswith('-'):
        rest = b
    else:
        rest = ('+' + b) if mx else b
    return f"{y}={mx}{rest}" if (mx or rest) else f"{y}=0"


def nz(R, lo, hi):
    while True:
        v = R.randint(lo, hi)
        if v != 0:
            return v


NAMES = ['sam', 'ana', 'li', 'max', 'kai', 'zoe', 'ben', 'mia', 'raj', 'eva', 'tom', 'ivy']
VARS = 'xxxxxxxxxnytakmbp'


def sp(R, s):
    """Occasionally add spaces to a symbolic prompt (people type them)."""
    if R.random() < 0.08:
        s = re.sub(r'([=+<>,])', lambda m: (' ' + m.group(1) + ' ') if R.random() < 0.5 else m.group(1), s)
        s = re.sub(' +', ' ', s).strip()
    return s


# ---- shared solving recipes ----------------------------------------------------
def solve_ab(S, a, b, c, v='x', rel='='):
    """Solve a*v + b (rel) c, writing steps.  Returns the answer text."""
    flip = {'<': '>', '>': '<', '≤': '≥', '≥': '≤', '=': '='}
    rhs = n(c)
    if b != 0:
        if b < 0:
            rhs = S.w(f"add {n(-b)}: {tm(a, v, True)}{rel}«{pn(c)}+{n(-b)}»\n")
        else:
            rhs = S.w(f"subtract {n(b)}: {tm(a, v, True)}{rel}«{pn(c)}-{n(b)}»\n")
    if a == 1:
        return f"{v}{rel}{rhs}"
    if a < 0:
        rel2 = flip[rel]
        note = ", flip" if rel != '=' else ''
        res = S.w(f"divide by {n(a)}{note}: {v}{rel2}«{pn(rhs)}/({n(a)})»\n")
        return f"{v}{rel2}{res}"
    res = S.w(f"divide by {n(a)}: {v}{rel}«{pn(rhs)}/{n(a)}»\n")
    return f"{v}{rel}{res}"


def pick_sol(R, a, b, frac_ok=True):
    """Pick a right-hand side so a*x+b=c has a nice solution."""
    if frac_ok and R.random() < 0.25:
        return R.randint(-40, 40)
    x = R.randint(-15, 15)
    return a * x + b


# =============================================================================
# ALGEBRA
# =============================================================================
def g_lin(R):
    form = R.choices(['ab', 'dist', 'both', 'word'], [40, 15, 20, 25])[0]
    v = R.choice(VARS)
    if form == 'ab':
        a, b = nz(R, -12, 12), R.randint(-30, 30)
        c = pick_sol(R, a, b)
        eq = f"{tm(a, v, True)}{tm(b, '', False)}={c}"
        prompt = eq
        if R.random() < 0.12:
            prompt = f"{c}={tm(a, v, True)}{tm(b, '', False)}"
        S = Sol(sp(R, prompt))
        if prompt != eq:
            S.w(f"{eq}\n")
        ans = solve_ab(S, a, b, c, v)
        S.w(f"ans: {ans}")
        return S
    if form == 'dist':
        a, k = nz(R, -9, 9), nz(R, -12, 12)
        c = a * R.randint(-12, 12) + a * k if R.random() < 0.8 else R.randint(-50, 50)
        prompt = f"{n(a) if a not in (1, -1) else ('-' if a < 0 else '')}({v}{tm(k, '', False)})={c}"
        S = Sol(sp(R, prompt))
        ak = S.w(f"distribute: «{n(a)}*{pn(k)}»\n")
        akv = int(ak)
        S.w(f"{tm(a, v, True)}{tm(akv, '', False)}={c}\n")
        ans = solve_ab(S, a, akv, c, v)
        S.w(f"ans: {ans}")
        return S
    if form == 'both':
        while True:
            a, c2 = nz(R, -10, 10), nz(R, -10, 10)
            if a != c2:
                break
        b, x = R.randint(-20, 20), R.randint(-12, 12)
        d = (a - c2) * x + b if R.random() < 0.8 else R.randint(-30, 30)
        prompt = f"{tm(a, v, True)}{tm(b, '', False)}={tm(c2, v, True)}{tm(d, '', False) if d else ''}"
        S = Sol(sp(R, prompt))
        if c2 > 0:
            k = S.w(f"subtract {tm(c2, v, True)}: «{n(a)}-{n(c2)}»\n")
        else:
            k = S.w(f"add {tm(-c2, v, True)}: «{n(a)}+{n(-c2)}»\n")
        k = int(k)
        S.w(f"{tm(k, v, True)}{tm(b, '', False)}={d}\n")
        ans = solve_ab(S, k, b, d, v)
        S.w(f"ans: {ans}")
        return S
    # word problems
    kind = R.randint(0, 5)
    x = R.randint(2, 30)
    if kind == 0:
        a, b = R.randint(2, 9), R.randint(1, 30)
        c = a * x + b
        prompt = f"a number times {a} plus {b} is {c}. find the number."
        S = Sol(prompt)
        S.w(f"let x=the number\n{a}x+{b}={c}\n")
        ans = solve_ab(S, a, b, c)
        S.w(f"ans: {ans}")
    elif kind == 1:
        a, b = R.randint(3, 25), R.randint(2, 15)
        c = a * x + b
        prompt = f"tickets cost {a} dollars each plus a {b} dollar fee. the total is {c}. how many tickets?"
        S = Sol(prompt)
        S.w(f"let x=tickets\n{a}x+{b}={c}\n")
        ans = solve_ab(S, a, b, c)
        S.w(f"ans: {ans} tickets")
    elif kind == 2:
        a, b = R.randint(20, 90), R.randint(20, 80)
        c = a * x + b
        prompt = f"a plumber charges {b} dollars plus {a} per hour. the bill is {c}. how many hours?"
        S = Sol(prompt)
        S.w(f"let x=hours\n{a}x+{b}={c}\n")
        ans = solve_ab(S, a, b, c)
        S.w(f"ans: {ans} hours")
    elif kind == 3:
        nm = R.choice(NAMES)
        a, b = R.randint(5, 40), R.randint(10, 200)
        c = a * x + b
        prompt = f"{nm} has {b} dollars and saves {a} per week. how many weeks to reach {c}?"
        S = Sol(prompt)
        S.w(f"let x=weeks\n{a}x+{b}={c}\n")
        ans = solve_ab(S, a, b, c)
        S.w(f"ans: {ans} weeks")
    elif kind == 4:
        x = R.randint(-30, 60)
        s = 2 * x + 1
        prompt = f"the sum of two consecutive integers is {s}. find them."
        S = Sol(prompt)
        S.w(f"let x, x+1\nx+(x+1)={s}\n2x+1={s}\n")
        ans = solve_ab(S, 2, 1, s)
        x1 = ans.split('=')[1]
        x2 = S.w(f"x+1=«{pn(x1)}+1»\n")
        S.w(f"ans: {x1},{x2}")
    else:
        L = R.randint(5, 40)
        w = R.randint(2, 30)
        P = 2 * L + 2 * w
        prompt = f"a rectangle has perimeter {P} and length {L}. find the width."
        S = Sol(prompt)
        S.w(f"2l+2w=p\n")
        tl = S.w(f"2l=«2*{L}»\n")
        S.w(f"{tl}+2w={P}\n")
        ans = solve_ab(S, 2, int(tl), P, 'w')
        S.w(f"ans: {ans}")
    return S


def g_ineq(R):
    v = R.choice(VARS)
    rel = R.choice(['<', '>', '≤', '≥'])
    if R.random() < 0.15:
        a, b = R.randint(2, 9), R.randint(1, 40)
        c = a * R.randint(2, 25) + b
        prompt = f"{R.choice(NAMES)} has {b} dollars and earns {a} per hour. how many hours to have at least {c}?"
        S = Sol(prompt)
        S.w(f"let x=hours\n{a}x+{b}≥{c}\n")
        ans = solve_ab(S, a, b, c, 'x', '≥')
        S.w(f"ans: {ans}")
        return S
    a, b = nz(R, -10, 10), R.randint(-25, 25)
    c = pick_sol(R, a, b)
    prompt = f"{tm(a, v, True)}{tm(b, '', False)}{rel}{c}"
    S = Sol(sp(R, prompt))
    ans = solve_ab(S, a, b, c, v, rel)
    S.w(f"ans: {ans}")
    return S


def g_sys(R):
    word = R.random() < 0.2
    x, y = R.randint(-10, 10), R.randint(-10, 10)
    if word:
        kind = R.randint(0, 1)
        if kind == 0:
            x, y = R.randint(5, 60), R.randint(1, 40)
            if x < y:
                x, y = y, x
            prompt = f"two numbers add to {x + y} and differ by {x - y}. find them."
            a1, b1, c1, a2, b2, c2 = 1, 1, x + y, 1, -1, x - y
        else:
            pa, pc = R.randint(6, 15), R.randint(2, 8)
            x, y = R.randint(5, 80), R.randint(5, 80)
            prompt = (f"adult tickets cost {pa} and child tickets cost {pc}. {x + y} tickets sold for "
                      f"{pa * x + pc * y} dollars. how many of each?")
            a1, b1, c1, a2, b2, c2 = 1, 1, x + y, pa, pc, pa * x + pc * y
        S = Sol(prompt)
        S.w(f"{poly([(a1, 1)], 'x')}{tm(b1, 'y')}={c1}\n{poly([(a2, 1)], 'x')}{tm(b2, 'y')}={c2}\n")
    else:
        while True:
            a1, b1, a2, b2 = nz(R, -6, 6), nz(R, -6, 6), nz(R, -6, 6), nz(R, -6, 6)
            if R.random() < 0.06 or a1 * b2 - a2 * b1 != 0:
                break
        c1, c2 = a1 * x + b1 * y, a2 * x + b2 * y
        if R.random() < 0.15:
            c1 = R.randint(-30, 30)
        prompt = f"{tm(a1, 'x', True)}{tm(b1, 'y')}={c1},{tm(a2, 'x', True)}{tm(b2, 'y')}={c2}"
        S = Sol(sp(R, prompt))
    S.w(f"a1={a1},b1={b1},c1={c1}\na2={a2},b2={b2},c2={c2}\n")
    D = S.w(f"d=a1*b2-a2*b1=«{n(a1)}*{pn(b2)}-{pn(a2)}*{pn(b1)}»\n")
    if D == '0':
        S.w("d=0: no unique solution\nans: no unique solution")
        return S
    xs = S.w(f"x=(c1*b2-c2*b1)/d=«({n(c1)}*{pn(b2)}-{pn(c2)}*{pn(b1)})/{pn(D)}»\n")
    ys = S.w(f"y=(a1*c2-a2*c1)/d=«({n(a1)}*{pn(c2)}-{pn(a2)}*{pn(c1)})/{pn(D)}»\n")
    if word and 'tickets' in prompt:
        S.w(f"ans: {xs} adult,{ys} child")
    else:
        S.w(f"ans: x={xs},y={ys}")
    return S


def g_slope(R):
    form = R.choices(['pts', 'ms', 'std', 'word'], [45, 20, 25, 10])[0]
    if form == 'pts':
        x1, y1 = R.randint(-10, 10), R.randint(-10, 10)
        x2, y2 = R.randint(-10, 10), R.randint(-10, 10)
        if (x1, y1) == (x2, y2):
            x2 += 1
        prompt = f"({x1},{y1}),({x2},{y2})"
        S = Sol(sp(R, prompt))
        if x1 == x2:
            S.w(f"x2-x1=0: vertical line\nans: x={x1}")
            return S
        m = S.w(f"m=(y2-y1)/(x2-x1)=«({n(y2)}-{pn(y1)})/({n(x2)}-{pn(x1)})»\n")
        b = S.w(f"b=y1-m*x1=«{n(y1)}-{pn(m)}*{pn(x1)}»\n")
        S.w(f"ans: {line_eq(m, b)}")
        return S
    if form == 'ms':
        m = R.choice([nz(R, -9, 9)] * 4 + [F(nz(R, -5, 5), R.randint(2, 5))])
        x1, y1 = R.randint(-10, 10), R.randint(-10, 10)
        prompt = f"m={n(m)},({x1},{y1})"
        S = Sol(sp(R, prompt))
        b = S.w(f"b=y1-m*x1=«{n(y1)}-{pn(m)}*{pn(x1)}»\n")
        ms = calc.evaluate(n(m))
        S.w(f"ans: {line_eq(ms, b)}")
        return S
    if form == 'std':
        A, B, C = nz(R, -9, 9), nz(R, -9, 9), R.randint(-20, 20)
        prompt = f"{tm(A, 'x', True)}{tm(B, 'y')}={C}"
        S = Sol(sp(R, prompt))
        S.w(f"{tm(B, 'y', True)}={tm(-A, 'x', True)}{tm(C, '', False) if C else ''}\n")
        m = S.w(f"m=«{n(-A)}/{pn(B)}»\n")
        b = S.w(f"b=«{n(C)}/{pn(B)}»\n")
        S.w(f"ans: {line_eq(m, b)}")
        return S
    base, rate = R.randint(2, 50), R.randint(2, 20)
    item = R.choice([('a taxi charges', 'per mile'), ('a gym charges', 'per month'),
                     ('a phone plan costs', 'per gb')])
    prompt = f"{item[0]} {base} dollars plus {rate} {item[1]}. write the equation."
    S = Sol(prompt)
    S.w(f"m={rate} (rate), b={base} (start)\nans: y={rate}x+{base}")
    return S


def g_expand(R):
    v = 'x'
    if R.random() < 0.2:
        a, k = R.randint(1, 4), nz(R, -9, 9)
        prompt = f"({tm(a, v, True)}{tm(k, '', False)})^2"
        S = Sol(sp(R, prompt))
        A = S.w(f"(a+b)^2=a^2+2ab+b^2\nfirst: «{n(a)}^2»\n")
        B = S.w(f"middle: «2*{n(a)}*{pn(k)}»\n")
        C = S.w(f"last: «{pn(k)}^2»\n")
        S.w(f"ans: {poly([(int(A), 2), (int(B), 1), (int(C), 0)], v)}")
        return S
    a, b = R.choice([1, 1, 1, 2, 3, -1]), nz(R, -9, 9)
    c, d = R.choice([1, 1, 1, 2, 3, -1]), nz(R, -9, 9)
    prompt = f"({tm(a, v, True)}{tm(b, '', False)})({tm(c, v, True)}{tm(d, '', False)})"
    S = Sol(sp(R, prompt))
    A = S.w(f"first: «{n(a)}*{pn(c)}»\n")
    B = S.w(f"outer+inner: «{n(a)}*{pn(d)}+{pn(b)}*{pn(c)}»\n")
    C = S.w(f"last: «{pn(b)}*{pn(d)}»\n")
    S.w(f"ans: {poly([(int(A), 2), (int(B), 1), (int(C), 0)], v)}")
    return S


def fac_monic(S, b, c, pre=''):
    r = S.w(f"find m,n: m+n={b}, mn={c}\n«pair({n(b)},{n(c)})»\n")
    if r == 'none':
        S.w("not factorable over integers\n")
        return None
    m, k = r.split(',')
    if m == k:
        return f"{pre}{binom('x', m)}^2"
    if m == '0' or k == '0':
        return f"{pre}x{binom('x', k if m == '0' else m)}"
    return f"{pre}{binom('x', m)}{binom('x', k)}"


def g_fac(R):
    form = R.choices(['monic', 'gcf', 'dos', 'ac', 'none'], [45, 15, 12, 20, 8])[0]
    if form in ('monic', 'none'):
        if form == 'monic':
            m, k = R.randint(-12, 12), R.randint(-12, 12)
            b, c = m + k, m * k
        else:
            while True:
                b, c = R.randint(-15, 15), nz(R, -40, 40)
                if calc.evaluate(f"pair({b},{c})") == 'none':
                    break
        prompt = poly([(1, 2), (b, 1), (c, 0)])
        S = Sol(sp(R, prompt))
        ans = fac_monic(S, b, c)
        S.w(f"ans: {ans if ans else 'prime (does not factor)'}")
        return S
    if form == 'gcf':
        g = R.randint(2, 6)
        m, k = nz(R, -9, 9), nz(R, -9, 9)
        b, c = m + k, m * k
        prompt = poly([(g, 2), (g * b, 1), (g * c, 0)])
        S = Sol(sp(R, prompt))
        G = S.w(f"gcf: «gcd(gcd({g},{g * b}),{g * c})»\n")
        B, C = S.w(f"divide: «{n(g * b)}/{G}»,«{n(g * c)}/{G}»\n")
        S.w(f"{G}({poly([(1, 2), (int(B), 1), (int(C), 0)])})\n")
        ans = fac_monic(S, int(B), int(C), pre=G)
        S.w(f"ans: {ans}")
        return S
    if form == 'dos':
        k = R.randint(1, 15)
        a = R.choice([1, 1, 1, 4, 9])
        prompt = f"{n(a) if a > 1 else ''}x^2-{k * k}"
        S = Sol(sp(R, prompt))
        if a == 1:
            ans = fac_monic(S, 0, -k * k)
        else:
            ra = S.w(f"difference of squares\n«√({a})»,")
            rk = S.w(f"«√({k * k})»\n")
            ans = f"({ra}x-{rk})({ra}x+{rk})"
        S.w(f"ans: {ans}")
        return S
    # ac method, a > 1
    for _ in range(100):
        p, r = R.randint(1, 5), R.randint(1, 5)
        q, s = nz(R, -9, 9), nz(R, -9, 9)
        a, b, c = p * r, p * s + q * r, q * s
        if a > 1 and math.gcd(math.gcd(a, abs(b)), abs(c)) == 1:
            break
    prompt = poly([(a, 2), (b, 1), (c, 0)])
    S = Sol(sp(R, prompt))
    ac = S.w(f"ac=«{n(a)}*{pn(c)}»\n")
    pr = S.w(f"«pair({n(b)},{ac})»\n")
    m, k = (int(t) for t in pr.split(','))
    # choose the order of m,k that groups cleanly
    for mm, kk in ((m, k), (k, m)):
        g1 = math.gcd(a, abs(mm))
        P, Q = a // g1, mm // g1
        if kk % P == 0 and (kk // P) * Q == c:
            break
    S.w(f"split: {poly([(a, 2), (mm, 1), (kk, 1), (c, 0)])}\n")
    g = S.w(f"g=«gcd({a},{n(abs(mm))})»\n")
    Pp, Qq = S.w(f"«{a}/{g}»,«{pn(mm)}/{g}»\n")
    h = S.w(f"h=«{pn(kk)}/{Pp}»\n")
    g1s = '' if g == '1' else g
    f1 = f"({g1s}x{'+' + h if not h.startswith('-') else h})"
    f2 = f"({'' if Pp == '1' else Pp}x{'+' + Qq if not Qq.startswith('-') else Qq})"
    S.w(f"ans: {f1}{f2}")
    return S


def quad_formula(S, a, b, c, v='x', positive_only=False):
    S.w(f"a={a},b={b},c={c}\n")
    d = S.w(f"d=b^2-4ac=«{pn(b)}^2-4*{pn(a)}*{pn(c)}»\n")
    if d.startswith('-'):
        S.w("d<0: no real solutions\n")
        return "no real solutions"
    mb = S.w(f"-b=«-{pn(b)}», ")
    ta = S.w(f"2a=«2*{pn(a)}»\n")
    rd = S.w(f"√d=«√({d})»\n")
    if d == '0':
        r = S.w(f"{v}=«{pn(mb)}/{pn(ta)}»\n")
        return f"{v}={r}"
    exact = '√' not in rd
    if not exact:
        S.w(f"{v}=({mb}±{rd})/{ta}\n")
    r1 = S.w(f"{v}{'=' if exact else '≈'}«({mb}+{rd})/{pn(ta)}»\n")
    r2 = S.w(f"{v}{'=' if exact else '≈'}«({mb}-{rd})/{pn(ta)}»\n")
    if positive_only:
        good = [r for r in (r1, r2) if not r.startswith('-') and r != '0']
        return f"{v}{'=' if exact else '≈'}{good[0]}" if good else "no positive solution"
    e = '=' if exact else '≈'
    return f"{v}{e}{r1},{v}{e}{r2}"


def g_quad(R):
    form = R.choices(['std', 'move', 'vertex', 'word'], [55, 12, 18, 15])[0]
    if form in ('std', 'move'):
        if R.random() < 0.6:
            p, r = R.choice([1, 1, 1, 2, 3]), R.choice([1, 1, 2])
            q, s = R.randint(-9, 9), R.randint(-9, 9)
            a, b, c = p * r, p * s + q * r, q * s
            if R.random() < 0.3:
                a, b, c = -a, -b, -c
        else:
            a, b, c = nz(R, -5, 5), R.randint(-12, 12), R.randint(-20, 20)
        if a == 0:
            a = 1
        if form == 'move' and b != 0:
            prompt = f"{poly([(a, 2), (c, 0)])}={tm(-b, 'x', True)}"
            S = Sol(sp(R, prompt))
            S.w(f"{poly([(a, 2), (b, 1), (c, 0)])}=0\n")
        else:
            prompt = f"{poly([(a, 2), (b, 1), (c, 0)])}=0"
            S = Sol(sp(R, prompt))
        ans = quad_formula(S, a, b, c)
        S.w(f"ans: {ans}")
        return S
    if form == 'vertex':
        a, b, c = nz(R, -4, 4), R.randint(-12, 12), R.randint(-20, 20)
        if R.random() < 0.7:
            b = 2 * a * R.randint(-6, 6)
        prompt = f"vertex {poly([(a, 2), (b, 1), (c, 0)])}"
        S = Sol(sp(R, prompt))
        h = S.w(f"h=-b/(2a)=«-{pn(b)}/(2*{pn(a)})»\n")
        k = S.w(f"k=f(h)=«{pn(a)}*({h})^2+{pn(b)}*({h})+{pn(c)}»\n")
        S.w(f"ans: ({h},{k})")
        return S
    if R.random() < 0.5:
        v0, h0 = R.choice([16, 32, 48, 64, 80, 96]), R.choice([0, 16, 32, 48, 64, 80, 96, 112, 128, 144])
        prompt = f"a ball is thrown up: h=-16t^2+{v0}t+{h0}. when does it hit the ground?"
        S = Sol(prompt)
        S.w(f"set h=0: -16t^2+{v0}t+{h0}=0\n")
        ans = quad_formula(S, -16, v0, h0, 't', positive_only=True)
        S.w(f"ans: {ans} s")
    else:
        w, k = R.randint(2, 20), R.randint(1, 10)
        A = w * (w + k)
        prompt = f"a rectangle has area {A}. the length is {k} more than the width. find the width."
        S = Sol(prompt)
        S.w(f"w(w+{k})={A}\nw^2+{k}w-{A}=0\n")
        ans = quad_formula(S, 1, k, -A, 'w', positive_only=True)
        S.w(f"ans: {ans}")
    return S


def g_expo(R):
    form = R.choices(['solve', 'coef', 'nonint', 'eval', 'logeq', 'rules', 'growth'],
                     [18, 12, 12, 16, 12, 15, 15])[0]
    if form == 'solve':
        b = R.choice([2, 2, 3, 4, 5, 10, 6, 7])
        k = R.randint(-3, 8)
        prompt = f"{b}^x={n(F(b) ** k)}"
        S = Sol(sp(R, prompt))
        r = S.w(f"x=log({b},{n(F(b) ** k)})=«log({b},{n(F(b) ** k)})»\n")
        S.w(f"ans: x={r}")
        return S
    if form == 'coef':
        a, b, k = R.randint(2, 9), R.choice([2, 3, 4, 5, 10]), R.randint(1, 6)
        prompt = f"{a}*{b}^x={a * b ** k}"
        S = Sol(sp(R, prompt))
        q = S.w(f"divide by {a}: {b}^x=«{a * b ** k}/{a}»\n")
        r = S.w(f"x=«log({b},{q})»\n")
        S.w(f"ans: x={r}")
        return S
    if form == 'nonint':
        b, y = R.choice([2, 3, 5, 1.5, 1.08, 10]), R.randint(3, 500)
        prompt = f"{n(b)}^x={y}"
        S = Sol(sp(R, prompt))
        r = S.w(f"take ln: x=ln({y})/ln({n(b)})=«ln({y})/ln({n(b)})»\n")
        S.w(f"ans: x≈{r}")
        return S
    if form == 'eval':
        if R.random() < 0.6:
            b = R.choice([2, 3, 4, 5, 10])
            k = R.randint(-3, 6)
            arg = n(F(b) ** k)
            prompt = f"log({b},{arg})" if b != 10 or R.random() < 0.5 else f"log({arg})"
        else:
            prompt = R.choice([f"ln({R.randint(2, 100)})", f"log({R.randint(2, 999)})", "ln(1)"])
        S = Sol(sp(R, prompt))
        r = S.w(f"«{prompt}»\n")
        S.w(f"ans: {r}")
        return S
    if form == 'logeq':
        b, k = R.choice([2, 3, 4, 5, 10]), R.randint(-2, 6)
        prompt = f"log({b},x)={k}"
        S = Sol(sp(R, prompt))
        r = S.w(f"x={b}^{k}=«{b}^{pn(k)}»\n")
        S.w(f"ans: x={r}")
        return S
    if form == 'rules':
        p, q = R.randint(-4, 9), R.randint(-4, 9)
        kind = R.randint(0, 2)
        if kind == 0:
            prompt = f"x^{p}*x^{q}" if q >= 0 else f"x^{p}*x^({q})"
            S = Sol(sp(R, prompt))
            r = S.w(f"add exponents: «{n(p)}+{pn(q)}»\n")
        elif kind == 1:
            prompt = f"x^{p}/x^{q}" if q >= 0 else f"x^{p}/x^({q})"
            S = Sol(sp(R, prompt))
            r = S.w(f"subtract exponents: «{n(p)}-{pn(q)}»\n")
        else:
            prompt = f"(x^{p})^{q}" if q >= 0 else f"(x^{p})^({q})"
            S = Sol(sp(R, prompt))
            r = S.w(f"multiply exponents: «{n(p)}*{pn(q)}»\n")
        if r == '0':
            S.w("ans: 1")
        elif r == '1':
            S.w("ans: x")
        elif r.startswith('-'):
            S.w(f"ans: 1/x^{r[1:]}" if r != '-1' else "ans: 1/x")
        else:
            S.w(f"ans: x^{r}")
        return S
    P = R.choice([100, 500, 1000, 2000, 5000, 250, 1500])
    rate = R.choice([2, 3, 4, 5, 6, 7, 8, 2.5, 3.5])
    t = R.randint(2, 30)
    kind = R.randint(0, 2)
    if kind == 0:
        prompt = f"{P} dollars at {n(rate)}% interest compounded yearly for {t} years. find the amount."
        S = Sol(prompt)
        r = S.w(f"a=p(1+r)^t\na=«{P}*(1+{n(rate / 100)})^{t}»\n")
        S.w(f"ans: {r} dollars")
    elif kind == 1:
        prompt = f"{P} dollars at {n(rate)}% compounded continuously for {t} years. find the amount."
        S = Sol(prompt)
        r = S.w(f"a=pe^(rt)\na=«{P}*exp({n(rate / 100)}*{t})»\n")
        S.w(f"ans: {r} dollars")
    else:
        prompt = f"a town of {P} people grows {n(rate)}% per year. population after {t} years?"
        S = Sol(prompt)
        r = S.w(f"p=p0(1+r)^t\np=«{P}*(1+{n(rate / 100)})^{t}»\n")
        S.w(f"ans: about {r} people")
    return S


def g_func(R):
    form = R.choices(['eval', 'comp', 'inv'], [55, 25, 20])[0]
    if form == 'eval':
        a, b, c = R.randint(-5, 5), R.randint(-9, 9), R.randint(-12, 12)
        deg = R.choice([1, 2, 2])
        fx = poly([(a, 2), (b, 1), (c, 0)]) if deg == 2 else poly([(nz(R, -9, 9), 1), (c, 0)])
        x0 = R.randint(-6, 6)
        prompt = f"f(x)={fx},f({x0})"
        S = Sol(sp(R, prompt))
        sub = fx.replace('x', f"({x0})")
        sub = re.sub(r'(\d)\(', r'\1*(', sub)
        r = S.w(f"f({x0})={sub}=«{sub}»\n")
        S.w(f"ans: f({x0})={r}")
        return S
    if form == 'comp':
        a, b = nz(R, -6, 6), R.randint(-9, 9)
        fx = poly([(a, 1), (b, 0)])
        if R.random() < 0.5:
            gx = poly([(1, 2), (R.randint(-5, 5), 0)])
        else:
            gx = poly([(nz(R, -5, 5), 1), (R.randint(-9, 9), 0)])
        x0 = R.randint(-5, 5)
        prompt = f"f(x)={fx},g(x)={gx},f(g({x0}))"
        S = Sol(sp(R, prompt))
        gsub = re.sub(r'(\d)\(', r'\1*(', gx.replace('x', f"({x0})"))
        g0 = S.w(f"g({x0})=«{gsub}»\n")
        fsub = re.sub(r'(\d)\(', r'\1*(', fx.replace('x', f"({g0})"))
        r = S.w(f"f({g0})=«{fsub}»\n")
        S.w(f"ans: {r}")
        return S
    a, b = nz(R, -9, 9), nz(R, -12, 12)
    prompt = f"f(x)={poly([(a, 1), (b, 0)])},inverse"
    S = Sol(sp(R, prompt))
    S.w(f"y={poly([(a, 1), (b, 0)])}\nswap: x={poly([(a, 1), (b, 0)], 'y')}\n")
    S.w(f"y=(x{tm(-b, '', False)})/{pn(a)}\n")
    m = S.w(f"slope «1/{pn(a)}», ")
    k = S.w(f"shift «{n(-b)}/{pn(a)}»\n")
    S.w(f"ans: f^-1(x)={line_eq(m, k, 'x', '')[1:]}")
    return S


# =============================================================================
# GEOMETRY
# =============================================================================
def g_pyth(R):
    trip = R.choice([(3, 4, 5), (5, 12, 13), (8, 15, 17), (7, 24, 25), (6, 8, 10), (9, 12, 15),
                     (20, 21, 29), (9, 40, 41), (12, 16, 20)])
    if R.random() < 0.4:
        a, b = R.randint(1, 20), R.randint(1, 20)
        c = None
    else:
        k = R.choice([1, 1, 1, 2, 3])
        a, b, c = trip[0] * k, trip[1] * k, trip[2] * k
    form = R.choices(['c', 'leg', 'check', 'word'], [40, 25, 15, 20])[0]
    if form == 'check':
        cc = c if c and R.random() < 0.6 else R.randint(max(a, b) + 1, a + b)
        prompt = f"right triangle? {a},{b},{cc}"
        S = Sol(sp(R, prompt))
        lhs = S.w(f"a^2+b^2=«{a}^2+{b}^2»\n")
        rhs = S.w(f"c^2=«{cc}^2»\n")
        S.w("ans: yes, right triangle" if lhs == rhs else "ans: no, not right")
        return S
    if form == 'leg':
        if c is None:
            c = R.randint(max(a, b) + 1, 30)
        prompt = f"a={a},c={c}"
        S = Sol(sp(R, prompt))
        r = S.w(f"b=√(c^2-a^2)=«√({c}^2-{a}^2)»\n")
        if '√' in r:
            d = S.w(f"b≈«dec({r})»\n")
            S.w(f"ans: b={r}≈{d}")
        else:
            S.w(f"ans: b={r}")
        return S
    if form == 'word':
        if c is None:
            c = R.randint(max(a, b) + 1, 30)
        kind = R.randint(0, 1)
        if kind == 0:
            prompt = f"a {c} ft ladder leans on a wall. the base is {a} ft from the wall. how high does it reach?"
            S = Sol(prompt)
            r = S.w(f"h=√(c^2-a^2)=«√({c}^2-{a}^2)»\n")
        else:
            prompt = f"walk {a} m east then {b} m north. how far from the start?"
            S = Sol(prompt)
            r = S.w(f"d=√(a^2+b^2)=«√({a}^2+{b}^2)»\n")
        if '√' in r:
            d = S.w(f"≈«dec({r})»\n")
            r = d
        S.w(f"ans: {r} {'ft' if kind == 0 else 'm'}")
        return S
    prompt = f"a={a},b={b}"
    S = Sol(sp(R, prompt))
    r = S.w(f"c=√(a^2+b^2)=«√({a}^2+{b}^2)»\n")
    if '√' in r:
        d = S.w(f"c≈«dec({r})»\n")
        S.w(f"ans: c={r}≈{d}")
    else:
        S.w(f"ans: c={r}")
    return S


def g_area(R):
    shape = R.choice(['rect', 'tri', 'circle', 'trap', 'para', 'square', 'word'])
    if shape == 'rect':
        l, w = R.randint(1, 30), R.randint(1, 30)
        S = Sol(sp(R, f"rectangle {l},{w}"))
        A = S.w(f"a=lw=«{l}*{w}»\n")
        P = S.w(f"p=2(l+w)=«2*({l}+{w})»\n")
        S.w(f"ans: area={A}, perimeter={P}")
    elif shape == 'square':
        s = R.randint(1, 25)
        S = Sol(sp(R, f"square {s}"))
        A = S.w(f"a=s^2=«{s}^2»\n")
        P = S.w(f"p=4s=«4*{s}»\n")
        S.w(f"ans: area={A}, perimeter={P}")
    elif shape == 'tri':
        b, h = R.randint(1, 30), R.randint(1, 30)
        S = Sol(sp(R, f"triangle b={b},h={h}"))
        A = S.w(f"a=bh/2=«{b}*{h}/2»\n")
        S.w(f"ans: area={A}")
    elif shape == 'circle':
        r = R.randint(1, 20)
        if R.random() < 0.3:
            S = Sol(sp(R, f"circle d={2 * r}"))
            S.w(f"r=d/2={r}\n")
        else:
            S = Sol(sp(R, f"circle r={r}"))
        A = S.w(f"a=πr^2=«{r}^2»π≈")
        Ad = S.w(f"«{r}^2*π»\n")
        C = S.w(f"c=2πr=«2*{r}»π≈")
        Cd = S.w(f"«2*{r}*π»\n")
        S.w(f"ans: area={A}π≈{Ad}, circumference={C}π≈{Cd}")
    elif shape == 'trap':
        b1, b2, h = R.randint(1, 20), R.randint(1, 20), R.randint(1, 15)
        S = Sol(sp(R, f"trapezoid {b1},{b2},h={h}"))
        A = S.w(f"a=(b1+b2)h/2=«({b1}+{b2})*{h}/2»\n")
        S.w(f"ans: area={A}")
    elif shape == 'para':
        b, h = R.randint(1, 30), R.randint(1, 20)
        S = Sol(sp(R, f"parallelogram b={b},h={h}"))
        A = S.w(f"a=bh=«{b}*{h}»\n")
        S.w(f"ans: area={A}")
    else:
        l, w = R.randint(3, 40), R.randint(2, 30)
        kind = R.randint(0, 1)
        if kind == 0:
            S = Sol(f"a garden is {l} ft by {w} ft. find the area and the fence needed.")
            A = S.w(f"a=lw=«{l}*{w}»\n")
            P = S.w(f"p=2(l+w)=«2*({l}+{w})»\n")
            S.w(f"ans: area={A} sq ft, fence={P} ft")
        else:
            r = R.randint(2, 30)
            S = Sol(f"a round pizza has radius {r} in. find its area.")
            Ad = S.w(f"a=πr^2=«π*{r}^2»\n")
            S.w(f"ans: about {Ad} sq in")
    return S


def g_vol(R):
    shape = R.choice(['cyl', 'sphere', 'cone', 'box', 'cube', 'pyr', 'word'])
    if shape == 'cyl':
        r, h = R.randint(1, 12), R.randint(1, 20)
        S = Sol(sp(R, f"cylinder r={r},h={h}"))
        V = S.w(f"v=πr^2h=«{r}^2*{h}»π≈")
        Vd = S.w(f"«π*{r}^2*{h}»\n")
        SA = S.w(f"sa=2πr^2+2πrh=«2*{r}^2+2*{r}*{h}»π≈")
        SAd = S.w(f"«π*(2*{r}^2+2*{r}*{h})»\n")
        S.w(f"ans: v={V}π≈{Vd}, sa={SA}π≈{SAd}")
    elif shape == 'sphere':
        r = R.randint(1, 12)
        S = Sol(sp(R, f"sphere r={r}"))
        V = S.w(f"v=4/3πr^3=«4/3*{r}^3»π≈")
        Vd = S.w(f"«4/3*π*{r}^3»\n")
        SA = S.w(f"sa=4πr^2=«4*{r}^2»π≈")
        SAd = S.w(f"«4*π*{r}^2»\n")
        S.w(f"ans: v={V}π≈{Vd}, sa={SA}π≈{SAd}")
    elif shape == 'cone':
        r, h = R.randint(1, 12), R.randint(1, 20)
        S = Sol(sp(R, f"cone r={r},h={h}"))
        V = S.w(f"v=1/3πr^2h=«{r}^2*{h}/3»π≈")
        Vd = S.w(f"«π*{r}^2*{h}/3»\n")
        S.w(f"ans: v={V}π≈{Vd}")
    elif shape == 'box':
        l, w, h = R.randint(1, 20), R.randint(1, 20), R.randint(1, 20)
        S = Sol(sp(R, f"prism {l},{w},{h}"))
        V = S.w(f"v=lwh=«{l}*{w}*{h}»\n")
        SA = S.w(f"sa=2(lw+lh+wh)=«2*({l}*{w}+{l}*{h}+{w}*{h})»\n")
        S.w(f"ans: v={V}, sa={SA}")
    elif shape == 'cube':
        s = R.randint(1, 20)
        S = Sol(sp(R, f"cube {s}"))
        V = S.w(f"v=s^3=«{s}^3»\n")
        SA = S.w(f"sa=6s^2=«6*{s}^2»\n")
        S.w(f"ans: v={V}, sa={SA}")
    elif shape == 'pyr':
        b, h = R.randint(1, 20), R.randint(1, 30)
        S = Sol(sp(R, f"pyramid b={b},h={h}"))
        V = S.w(f"v=b^2h/3=«{b}^2*{h}/3»\n")
        S.w(f"ans: v={V}")
    else:
        r, h = R.randint(1, 10), R.randint(2, 30)
        S = Sol(f"a can has radius {r} cm and height {h} cm. how much does it hold?")
        Vd = S.w(f"v=πr^2h=«π*{r}^2*{h}»\n")
        S.w(f"ans: about {Vd} cubic cm")
    return S


def g_dist(R):
    x1, y1, x2, y2 = (R.randint(-12, 12) for _ in range(4))
    S = Sol(sp(R, f"({x1},{y1}),({x2},{y2})"))
    d = S.w(f"d=√((x2-x1)^2+(y2-y1)^2)=«√(({n(x2)}-{pn(x1)})^2+({n(y2)}-{pn(y1)})^2)»\n")
    if '√' in d:
        dd = S.w(f"d≈«dec({d})»\n")
        d = f"{d}≈{dd}"
    mx = S.w(f"mx=«({n(x1)}+{pn(x2)})/2», ")
    my = S.w(f"my=«({n(y1)}+{pn(y2)})/2»\n")
    S.w(f"ans: d={d}, midpoint ({mx},{my})")
    return S


def g_angle(R):
    form = R.choice(['tri', 'supp', 'comp', 'poly', 'arc', 'word'])
    if form == 'tri':
        a = R.randint(10, 120)
        b = R.randint(10, 170 - a)
        S = Sol(sp(R, f"triangle {a},{b}"))
        r = S.w(f"third=180-a-b=«180-{a}-{b}»\n")
        S.w(f"ans: {r}°")
    elif form == 'supp':
        a = R.randint(1, 179)
        S = Sol(sp(R, f"supp {a}"))
        r = S.w(f"«180-{a}»\n")
        S.w(f"ans: {r}°")
    elif form == 'comp':
        a = R.randint(1, 89)
        S = Sol(sp(R, f"comp {a}"))
        r = S.w(f"«90-{a}»\n")
        S.w(f"ans: {r}°")
    elif form == 'poly':
        k = R.randint(3, 20)
        S = Sol(sp(R, f"polygon n={k}"))
        t = S.w(f"sum=(n-2)180=«({k}-2)*180»\n")
        e = S.w(f"each=«dec({t}/{k})»\n")
        x = S.w(f"exterior=360/n=«dec(360/{k})»\n")
        S.w(f"ans: sum={t}°, each={e}°, exterior={x}°")
    elif form == 'arc':
        r, th = R.randint(1, 20), R.choice([30, 45, 60, 90, 120, 135, 150, 180, 72, 40, 100])
        S = Sol(sp(R, f"arc r={r},{th}"))
        L = S.w(f"l=θ/360*2πr=«{th}/360*2*{r}»π≈")
        Ld = S.w(f"«{th}/360*2*π*{r}»\n")
        S.w(f"ans: {L}π≈{Ld}")
    else:
        a = R.randint(20, 80)
        b = R.randint(20, 150 - a)
        S = Sol(f"two angles of a triangle are {a} and {b} degrees. find the third.")
        r = S.w(f"180-{a}-{b}=«180-{a}-{b}»\n")
        S.w(f"ans: {r}°")
    return S


def g_sim(R):
    if R.random() < 0.25:
        h, s1 = R.randint(3, 7), R.randint(2, 10)
        s2 = R.randint(5, 60)
        S = Sol(f"a {h} ft person casts a {s1} ft shadow. a tree casts a {s2} ft shadow. how tall is the tree?")
        S.w(f"{h}/{s1}=x/{s2}\n")
        r = S.w(f"x=«{h}*{s2}/{s1}»\n")
        S.w(f"ans: {r} ft")
        return S
    a, b, c = R.randint(1, 20), R.randint(1, 20), R.randint(1, 40)
    pos = R.randint(0, 3)
    terms = [str(a), str(b), str(c)]
    terms.insert(pos, 'x')
    prompt = f"{terms[0]}/{terms[1]}={terms[2]}/{terms[3]}"
    S = Sol(sp(R, prompt))
    S.w("cross multiply\n")
    # p/q = r/s  ->  ps = qr
    p, q, r_, s = terms
    if pos == 0:
        res = S.w(f"x=«{q}*{r_}/{s}»\n")
    elif pos == 1:
        res = S.w(f"x=«{p}*{s}/{r_}»\n")
    elif pos == 2:
        res = S.w(f"x=«{p}*{s}/{q}»\n")
    else:
        res = S.w(f"x=«{q}*{r_}/{p}»\n")
    S.w(f"ans: x={res}")
    return S


# =============================================================================
# PRECALC / TRIG
# =============================================================================
def g_rtrig(R):
    if R.random() < 0.3:
        o, a = R.randint(1, 20), R.randint(1, 20)
        kind = R.choice(['oa', 'oh', 'ah'])
        if kind == 'oa':
            S = Sol(sp(R, f"opp={o},adj={a},a=?"))
            r = S.w(f"tan a=opp/adj\na=atan({o}/{a})=«atan({o}/{a})»\n")
        elif kind == 'oh':
            h = R.randint(o + 1, o + 20)
            S = Sol(sp(R, f"opp={o},hyp={h},a=?"))
            r = S.w(f"sin a=opp/hyp\na=asin({o}/{h})=«asin({o}/{h})»\n")
        else:
            h = R.randint(a + 1, a + 20)
            S = Sol(sp(R, f"adj={a},hyp={h},a=?"))
            r = S.w(f"cos a=adj/hyp\na=acos({a}/{h})=«acos({a}/{h})»\n")
        S.w(f"ans: a≈{r}°")
        return S
    ang = R.choice([30, 45, 60] + list(range(10, 81, 5)) + [R.randint(5, 85)])
    given, val = R.choice(['hyp', 'adj', 'opp']), R.randint(1, 30)
    want = R.choice([w for w in ('hyp', 'adj', 'opp') if w != given])
    if R.random() < 0.15:
        d = R.randint(10, 200)
        S = Sol(f"from {d} ft away the angle of elevation to the top of a tower is {ang} degrees. how tall is it?")
        r = S.w(f"tan({ang})=h/{d}\nh=«{d}*tan({ang})»\n")
        if '√' in r:
            r = S.w(f"h≈«dec({r})»\n")
        S.w(f"ans: {r} ft")
        return S
    S = Sol(sp(R, f"a={ang},{given}={val},{want}=?"))
    rule = {('hyp', 'opp'): ('sin', '*'), ('hyp', 'adj'): ('cos', '*'),
            ('adj', 'opp'): ('tan', '*'), ('opp', 'hyp'): ('sin', '/'),
            ('adj', 'hyp'): ('cos', '/'), ('opp', 'adj'): ('tan', '/')}[(given, want)]
    fn, op = rule
    S.w(f"{fn}={'opp' if fn != 'cos' else 'adj'}/{'hyp' if fn != 'tan' else 'adj'}\n")
    if op == '*':
        r = S.w(f"{want}={given}*{fn}({ang})=«{val}*{fn}({ang})»\n")
    else:
        r = S.w(f"{want}={given}/{fn}({ang})=«{val}/{fn}({ang})»\n")
    if '√' in r:
        d = S.w(f"≈«dec({r})»\n")
        r = f"{r}≈{d}"
    S.w(f"ans: {want}={r}")
    return S


def g_unit(R):
    form = R.choices(['exact', 'torad', 'todeg', 'dec'], [55, 15, 15, 15])[0]
    if form == 'exact':
        fn = R.choice(['sin', 'cos', 'tan'])
        ang = R.choice([0, 30, 45, 60, 90, 120, 135, 150, 180, 210, 225, 240, 270, 300, 315, 330, 360])
        S = Sol(sp(R, f"{fn}({ang})"))
        if ang % 90 == 0:
            r = S.w(f"«{fn}({ang})»\n")
            S.w(f"ans: {r}" if r != 'undef' else "ans: undefined")
            return S
        if ang < 90:
            q, ref = 1, S.w("quadrant 1\n")
        elif ang < 180:
            q, ref = 2, S.w(f"quadrant 2, ref «180-{ang}»\n")
        elif ang < 270:
            q, ref = 3, S.w(f"quadrant 3, ref «{ang}-180»\n")
        else:
            q, ref = 4, S.w(f"quadrant 4, ref «360-{ang}»\n")
        pos = {'sin': (1, 2), 'cos': (1, 4), 'tan': (1, 3)}[fn]
        S.w(f"{fn} is {'positive' if q in pos else 'negative'}\n")
        r = S.w(f"{fn}({ang})=«{fn}({ang})»\n")
        S.w(f"ans: {r}")
        return S
    if form == 'torad':
        d = R.choice([30, 45, 60, 90, 120, 135, 150, 180, 210, 225, 240, 270, 300, 315, 330, 360, 15, 75, 20, 100])
        S = Sol(sp(R, f"rad {d}"))
        r = S.w(f"{d}*π/180=«{d}/180»π\n")
        S.w(f"ans: ({r})π")
        return S
    if form == 'todeg':
        p, q = R.randint(1, 11), R.choice([2, 3, 4, 6, 12, 1])
        txt = f"{'' if p == 1 else p}π/{q}" if q != 1 else f"{'' if p == 1 else p}π"
        S = Sol(sp(R, f"deg {txt}"))
        r = S.w(f"*180/π: «{p}/{q}*180»\n")
        S.w(f"ans: {r}°")
        return S
    fn, ang = R.choice(['sin', 'cos', 'tan']), R.randint(1, 359)
    S = Sol(sp(R, f"{fn}({ang})"))
    r = S.w(f"«{fn}({ang})»\n")
    S.w(f"ans: {fn}({ang})≈{r}" if r != 'undef' else "ans: undefined")
    return S


def g_seq(R):
    want = R.choice(['a', 'a', 's'])
    k = R.randint(5, 30)
    geo = R.random() < 0.45
    if geo:
        a1, r = nz(R, -5, 8), R.choice([2, 3, -2, 4, 5, F(1, 2), F(1, 3), -3])
        terms = [a1 * r ** i for i in range(3)]
        if want == 'a':
            k = R.randint(4, 10)
        else:
            k = R.randint(3, 10)
    else:
        a1, d = R.randint(-20, 20), nz(R, -9, 12)
        terms = [a1 + d * i for i in range(3)]
    word = R.random() < 0.15 and not geo
    if word:
        a1, d = R.randint(5, 50), R.randint(2, 20)
        terms = [a1 + d * i for i in range(3)]
        S = Sol(f"{R.choice(NAMES)} saves {a1} dollars in week 1 and {d} more each week after. how much in week {k}?")
        S.w(f"arithmetic, a1={a1}, d={d}\n")
        r = S.w(f"an=a1+(n-1)d=«{a1}+({k}-1)*{d}»\n")
        S.w(f"ans: {r} dollars")
        return S
    prompt = f"{n(terms[0])},{n(terms[1])},{n(terms[2])},{want}{k}"
    S = Sol(sp(R, prompt))
    t = [n(x) for x in terms]
    d1, d2 = S.w(f"differences: «{t[1]}-{pn(t[0])}»,«{t[2]}-{pn(t[1])}»\n")
    if d1 == d2:
        S.w(f"arithmetic, d={d1}\n")
        an = S.w(f"a{k}=a1+(n-1)d=«{t[0]}+({k}-1)*{pn(d1)}»\n")
        if want == 'a':
            S.w(f"ans: a{k}={an}")
        else:
            s = S.w(f"s{k}=n(a1+an)/2=«{k}*({t[0]}+{pn(an)})/2»\n")
            S.w(f"ans: s{k}={s}")
        return S
    r1, r2 = S.w(f"ratios: «{t[1]}/{pn(t[0])}»,«{t[2]}/{pn(t[1])}»\n")
    S.w(f"geometric, r={r1}\n")
    if want == 'a':
        an = S.w(f"a{k}=a1*r^(n-1)=«{pn(t[0])}*({r1})^({k}-1)»\n")
        S.w(f"ans: a{k}={an}")
    else:
        s = S.w(f"s{k}=a1(1-r^n)/(1-r)=«{pn(t[0])}*(1-({r1})^{k})/(1-({r1}))»\n")
        S.w(f"ans: s{k}={s}")
    return S


def g_laws(R):
    form = R.choice(['cos_side', 'cos_angle', 'sin_side', 'area'])
    if form == 'cos_side':
        a, b, C = R.randint(2, 20), R.randint(2, 20), R.choice([30, 45, 60, 90, 120, 135, 150] + [R.randint(10, 170)])
        S = Sol(sp(R, f"a={a},b={b},c={C}°,find side c"))
        r = S.w(f"c^2=a^2+b^2-2ab cos c\nc=«√({a}^2+{b}^2-2*{a}*{b}*cos({C}))»\n")
        if '√' in r:
            d = S.w(f"c≈«dec({r})»\n")
            r = f"{r}≈{d}"
        S.w(f"ans: c={r}")
    elif form == 'cos_angle':
        while True:
            a, b, c = R.randint(2, 20), R.randint(2, 20), R.randint(2, 20)
            if a + b > c and a + c > b and b + c > a:
                break
        S = Sol(sp(R, f"a={a},b={b},c={c},find angle c"))
        r = S.w(f"cos c=(a^2+b^2-c^2)/(2ab)\nc=«acos(({a}^2+{b}^2-{c}^2)/(2*{a}*{b}))»\n")
        S.w(f"ans: c≈{r}°")
    elif form == 'sin_side':
        A = R.choice([30, 45, 60] + [R.randint(15, 80)])
        B = R.choice([30, 45, 60, 90] + [R.randint(15, 175 - A)])
        if A + B >= 180:
            B = 180 - A - 10
        a = R.randint(2, 25)
        S = Sol(sp(R, f"a={A}°,b={B}°,side a={a},find side b"))
        r = S.w(f"b/sin b=a/sin a\nb=«{a}*sin({B})/sin({A})»\n")
        if '√' in r:
            d = S.w(f"b≈«dec({r})»\n")
            r = f"{r}≈{d}"
        S.w(f"ans: b={r}")
    else:
        a, b, C = R.randint(2, 20), R.randint(2, 20), R.choice([30, 45, 60, 90, 120, 150] + [R.randint(10, 170)])
        S = Sol(sp(R, f"area a={a},b={b},c={C}°"))
        r = S.w(f"area=1/2 ab sin c=«1/2*{a}*{b}*sin({C})»\n")
        if '√' in r:
            d = S.w(f"≈«dec({r})»\n")
            r = f"{r}≈{d}"
        S.w(f"ans: area={r}")
    return S


def g_vec(R):
    form = R.choice(['mag', 'add', 'sub', 'dot', 'angle', 'scale', 'unit'])
    a, b, c, d = (R.randint(-9, 9) for _ in range(4))
    if form == 'mag':
        S = Sol(sp(R, f"|({a},{b})|"))
        r = S.w(f"√(a^2+b^2)=«√({pn(a)}^2+{pn(b)}^2)»\n")
        if '√' in r:
            dd = S.w(f"≈«dec({r})»\n")
            r = f"{r}≈{dd}"
        S.w(f"ans: {r}")
    elif form in ('add', 'sub'):
        op = '+' if form == 'add' else '-'
        S = Sol(sp(R, f"({a},{b}){op}({c},{d})"))
        x = S.w(f"x: «{n(a)}{op}{pn(c)}», ")
        y = S.w(f"y: «{n(b)}{op}{pn(d)}»\n")
        S.w(f"ans: ({x},{y})")
    elif form == 'dot':
        S = Sol(sp(R, f"dot ({a},{b}),({c},{d})"))
        r = S.w(f"ac+bd=«{n(a)}*{pn(c)}+{pn(b)}*{pn(d)}»\n")
        S.w(f"ans: {r}")
    elif form == 'angle':
        if a == b == 0:
            a = 1
        if c == d == 0:
            d = 1
        S = Sol(sp(R, f"angle ({a},{b}),({c},{d})"))
        dt = S.w(f"dot=«{n(a)}*{pn(c)}+{pn(b)}*{pn(d)}»\n")
        m1 = S.w(f"|u|=«√({pn(a)}^2+{pn(b)}^2)», ")
        m2 = S.w(f"|v|=«√({pn(c)}^2+{pn(d)}^2)»\n")
        r = S.w(f"θ=acos(dot/(|u||v|))=«acos({pn(dt)}/({m1}*{m2}))»\n")
        S.w(f"ans: θ≈{r}°")
    elif form == 'scale':
        k = nz(R, -6, 6)
        S = Sol(sp(R, f"{k}({a},{b})"))
        x = S.w(f"«{n(k)}*{pn(a)}», ")
        y = S.w(f"«{n(k)}*{pn(b)}»\n")
        S.w(f"ans: ({x},{y})")
    else:
        if a == b == 0:
            a = 3
        S = Sol(sp(R, f"unit ({a},{b})"))
        m = S.w(f"|v|=«√({pn(a)}^2+{pn(b)}^2)»\n")
        x = S.w(f"«{n(a)}/({m})», ")
        y = S.w(f"«{n(b)}/({m})»\n")
        S.w(f"ans: ({x},{y})")
    return S


# =============================================================================
# CALCULUS
# =============================================================================
def rand_poly(R, maxdeg=4, nterms=None):
    degs = sorted(R.sample(range(0, maxdeg + 1), nterms or R.randint(1, min(4, maxdeg + 1))), reverse=True)
    return [(nz(R, -9, 9), d) for d in degs]


def subst(terms, x0):
    """Expression text for evaluating the polynomial at x0."""
    parts = []
    for c, p in terms:
        if p == 0:
            parts.append(f"{pn(c)}")
        elif p == 1:
            parts.append(f"{pn(c)}*{pn(x0)}")
        else:
            parts.append(f"{pn(c)}*{pn(x0)}^{p}")
    return '+'.join(parts)


def deriv_steps(S, terms):
    """Power rule term by term.  Returns derivative terms as (coef str, power)."""
    out = []
    for c, p in terms:
        t = tm(c, 'x', True, p)
        if p == 0:
            S.w(f"{t} → 0\n")
            continue
        if p == 1:
            S.w(f"{t} → {n(c)}\n")
            out.append((n(c), 0))
            continue
        k = S.w(f"{t} → «{p}*{pn(c)}»x" + (f"^{p - 1}" if p - 1 != 1 else '') + "\n")
        out.append((k, p - 1))
    return out


def terms_text(ts):
    s = ''
    for k, p in ts:
        body = ('' if k in ('1', '-1') and p else k.lstrip('-')) if p else k.lstrip('-')
        if p == 1:
            body += 'x'
        elif p > 1:
            body += f"x^{p}"
        neg = k.startswith('-')
        if not s:
            s = ('-' if neg else '') + body
        else:
            s += ('-' if neg else '+') + body
    return s or '0'


def g_deriv(R):
    form = R.choices(['poly', 'point', 'chain', 'basic', 'word'], [50, 15, 12, 13, 10])[0]
    if form in ('poly', 'point'):
        terms = rand_poly(R)
        fx = poly([(c, p) for c, p in terms])
        if form == 'point':
            x0 = R.randint(-4, 4)
            S = Sol(sp(R, f"{fx},x={x0}"))
        else:
            S = Sol(sp(R, fx))
        ds = deriv_steps(S, terms)
        dtxt = terms_text(ds)
        if form == 'point':
            S.w(f"f'(x)={dtxt}\n")
            if not ds:
                S.w("ans: f'(x0)=0")
                return S
            expr = '+'.join(f"{pn(k)}*{pn(x0)}^{p}" if p else pn(k) for k, p in ds)
            r = S.w(f"f'({x0})=«{expr}»\n")
            S.w(f"ans: {r}")
        else:
            S.w(f"ans: f'(x)={dtxt}")
        return S
    if form == 'chain':
        a, b, k = nz(R, -5, 6), nz(R, -9, 9), R.randint(2, 6)
        inner = poly([(a, 1), (b, 0)])
        S = Sol(sp(R, f"({inner})^{k}"))
        c = S.w(f"chain rule: n*(inner)^(n-1)*inner'\ncoef=«{k}*{pn(a)}»\n")
        S.w(f"ans: {c}({inner})" + (f"^{k - 1}" if k - 1 != 1 else '') )
        return S
    if form == 'basic':
        a = nz(R, -6, 6)
        fn = R.choice(['sin', 'cos', 'e', 'ln'])
        ax = tm(a, 'x', True)
        if fn == 'sin':
            S = Sol(sp(R, f"sin({ax})"))
            S.w(f"d/dx sin(u)=cos(u)u'\n")
            S.w(f"ans: {n(a) if a not in (1,) else ''}cos({ax})".replace('ans: -1cos', 'ans: -cos'))
        elif fn == 'cos':
            S = Sol(sp(R, f"cos({ax})"))
            S.w(f"d/dx cos(u)=-sin(u)u'\n")
            k = S.w(f"coef=«-1*{pn(a)}»\n")
            S.w(f"ans: {'' if k == '1' else ('-' if k == '-1' else k)}sin({ax})")
        elif fn == 'e':
            S = Sol(sp(R, f"e^({ax})"))
            S.w(f"d/dx e^u=e^u u'\n")
            S.w(f"ans: {'' if a == 1 else ('-' if a == -1 else n(a))}e^({ax})")
        else:
            a = abs(a)
            S = Sol(sp(R, f"ln({tm(a, 'x', True)})"))
            S.w(f"d/dx ln(u)=u'/u\n{a}/({tm(a, 'x', True)})\n")
            S.w("ans: 1/x")
        return S
    # word: velocity from position
    terms = [(nz(R, -6, 6), 2), (nz(R, -20, 20), 1), (R.randint(0, 50), 0)]
    t0 = R.randint(1, 8)
    st = poly(terms, 't')
    S = Sol(f"position s(t)={st}. find the velocity at t={t0}.")
    S.w("v(t)=s'(t)\n")
    ds = deriv_steps(S, terms)
    expr = '+'.join(f"{pn(k)}*{t0}^{p}" if p else pn(k) for k, p in ds)
    S.w(f"v(t)={terms_text(ds).replace('x', 't')}\n")
    r = S.w(f"v({t0})=«{expr}»\n")
    S.w(f"ans: {r}")
    return S


def integ_terms(S, terms):
    """Antiderivative term by term.  Returns list of (coef str, power)."""
    out = []
    for c, p in terms:
        t = tm(c, 'x', True, p)
        k = S.w(f"{t} → «{pn(c)}/{p + 1}»x" + (f"^{p + 1}" if p + 1 != 1 else '') + "\n")
        out.append((k, p + 1))
    return out


def g_integ(R):
    terms = rand_poly(R, 3)
    fx = poly(terms)
    if R.random() < 0.45:
        a = R.randint(-3, 3)
        b = R.randint(a + 1, a + 5)
        S = Sol(sp(R, f"{fx},{a},{b}"))
        F_ = integ_terms(S, terms)
        Ft = terms_text(F_)
        S.w(f"f(x)={Ft}\n")
        def ev(x0):
            return '+'.join(f"({k})*{pn(x0)}^{p}" for k, p in F_)
        r = S.w(f"f({b})-f({a})=«({ev(b)})-({ev(a)})»\n")
        S.w(f"ans: {r}")
        return S
    S = Sol(sp(R, fx))
    F_ = integ_terms(S, terms)
    S.w(f"ans: {terms_text(F_)}+c")
    return S


def g_lim(R):
    form = R.choices(['factor', 'direct', 'inf'], [45, 30, 25])[0]
    if form == 'factor':
        r, k = R.randint(-6, 6), R.randint(-6, 6)
        # (x-r)(x-k)/(x-r)
        b, c = -(r + k), r * k
        num = poly([(1, 2), (b, 1), (c, 0)])
        den = poly([(1, 1), (-r, 0)])
        S = Sol(sp(R, f"x={r},({num})/({den})"))
        nv = S.w(f"plug in: top=«{pn(r)}^2+{pn(b)}*{pn(r)}+{pn(c)}», ")
        dv = S.w(f"bottom=«{pn(r)}-{pn(r)}»\n")
        S.w("0/0: factor\n")
        pr = S.w(f"«pair({b},{c})»\n")
        S.w(f"cancel {binom('x', n(-r))}\n")
        res = S.w(f"«{pn(r)}-{pn(k)}»\n")
        S.w(f"ans: {res}")
        return S
    if form == 'direct':
        terms = rand_poly(R, 3)
        x0 = R.randint(-5, 5)
        dc = nz(R, -6, 6)
        num = poly(terms)
        den = poly([(1, 1), (dc, 0)])
        S = Sol(sp(R, f"x={x0},({num})/({den})"))
        tv = S.w(f"plug in: top=«{subst(terms, x0)}», ")
        bv = S.w(f"bottom=«{pn(x0)}+{pn(dc)}»\n")
        if bv == '0':
            if tv == '0':
                S.w("0/0: try factoring\nans: needs factoring")
            else:
                S.w("nonzero/0\nans: does not exist")
            return S
        r = S.w(f"«{pn(tv)}/{pn(bv)}»\n")
        S.w(f"ans: {r}")
        return S
    p1, p2 = R.randint(1, 3), R.randint(1, 3)
    a, b = nz(R, -9, 9), nz(R, -9, 9)
    num = poly([(a, p1), (R.randint(-9, 9), 0)])
    den = poly([(b, p2), (R.randint(-9, 9), 0)])
    S = Sol(sp(R, f"x=inf,({num})/({den})"))
    S.w(f"top degree {p1}, bottom degree {p2}\n")
    if p1 < p2:
        S.w("bottom grows faster\nans: 0")
    elif p1 > p2:
        S.w("top grows faster\nans: " + ('inf' if (a > 0) == (b > 0) else '-inf'))
    else:
        r = S.w(f"leading coefficients: «{n(a)}/{pn(b)}»\n")
        S.w(f"ans: {r}")
    return S


def g_tang(R):
    terms = rand_poly(R, 3)
    if all(p == 0 for _, p in terms):
        terms = [(nz(R, -5, 5), 2)] + terms
    x0 = R.randint(-4, 4)
    fx = poly(terms)
    S = Sol(sp(R, f"{fx},x={x0}"))
    y0 = S.w(f"f({x0})=«{subst(terms, x0)}»\n")
    ds = deriv_steps(S, terms)
    expr = '+'.join(f"{pn(k)}*{pn(x0)}^{p}" if p else pn(k) for k, p in ds) or '0'
    m = S.w(f"m=f'({x0})=«{expr}»\n")
    b = S.w(f"b=y-mx=«{pn(y0)}-{pn(m)}*{pn(x0)}»\n")
    S.w(f"ans: {line_eq(m, b)}")
    return S


# =============================================================================
# STATS
# =============================================================================
def rand_list(R):
    k = R.randint(3, 8)
    if R.random() < 0.2:
        return [R.randint(60, 100) for _ in range(k)]
    if R.random() < 0.15:
        return [round(R.uniform(0, 20), 1) for _ in range(k)]
    base = [R.randint(0, 20) for _ in range(k)]
    if R.random() < 0.5:
        base[R.randrange(k)] = base[R.randrange(k)]
    return base


def g_desc(R):
    xs = rand_list(R)
    lst = ','.join(n(x) for x in xs)
    if R.random() < 0.2:
        S = Sol(f"test scores: {lst}. find the mean and median.")
        m = S.w("mean=«mean(L)», ")
        md = S.w("median=«med(L)»\n")
        S.w(f"ans: mean={m}, median={md}")
        return S
    S = Sol(sp(R, lst))
    k = S.w("n=«len(L)»\n")
    m = S.w("mean=«mean(L)»\n")
    md = S.w("median=«med(L)»\n")
    mo = S.w("mode=«mode(L)»\n")
    rg = S.w("range=«max(L)-min(L)»\n")
    S.w(f"ans: mean={m}, median={md}, mode={mo}, range={rg}")
    return S


def g_sd(R):
    if R.random() < 0.45:
        mu, sd = R.randint(10, 500), R.randint(2, 60)
        x = mu + R.randint(-3 * sd, 3 * sd)
        S = Sol(sp(R, f"x={x},mean={mu},sd={sd}"))
        z = S.w(f"z=(x-mean)/sd=«dec(({x}-{mu})/{sd})»\n")
        if R.random() < 0.5:
            S.w(f"ans: z={z}")
        else:
            p = S.w(f"p(z<{z})=«ncdf(-99,{z})»\n")
            S.w(f"ans: z={z}, below={p}")
        return S
    xs = rand_list(R)
    lst = ','.join(n(x) for x in xs)
    S = Sol(sp(R, lst))
    m = S.w("mean=«mean(L)»\n")
    ss = S.w("sum (x-mean)^2=«ss(L)»\n")
    k = S.w("n=«len(L)»\n")
    s = S.w(f"s=√(ss/(n-1))=«sx(L)»\n")
    sg = S.w(f"σ=√(ss/n)=«sig(L)»\n")
    S.w(f"ans: s={s}, σ={sg}")
    return S


def g_prob(R):
    form = R.choice(['ncr', 'npr', 'fact', 'marbles', 'two', 'indep', 'union', 'binom', 'dice'])
    if form == 'ncr':
        a = R.randint(2, 20)
        b = R.randint(0, a)
        S = Sol(sp(R, f"ncr {a},{b}"))
        r = S.w(f"n!/(r!(n-r)!)=«ncr({a},{b})»\n")
        S.w(f"ans: {r}")
    elif form == 'npr':
        a = R.randint(2, 15)
        b = R.randint(0, min(a, 8))
        S = Sol(sp(R, f"npr {a},{b}"))
        r = S.w(f"n!/(n-r)!=«npr({a},{b})»\n")
        S.w(f"ans: {r}")
    elif form == 'fact':
        a = R.randint(0, 12)
        S = Sol(sp(R, f"{a}!"))
        r = S.w(f"«{a}!»\n")
        S.w(f"ans: {r}")
    elif form == 'marbles':
        r_, b = R.randint(1, 15), R.randint(1, 15)
        g = R.randint(0, 10)
        colors = f"{r_} red, {b} blue" + (f", {g} green" if g else '')
        S = Sol(f"a bag has {colors}. p(red)?")
        t = S.w(f"total=«{r_}+{b}+{g}»\n")
        p = S.w(f"p=«{r_}/{t}»\n")
        S.w(f"ans: {p}")
    elif form == 'two':
        r_, b = R.randint(2, 12), R.randint(2, 12)
        rep = R.random() < 0.5
        S = Sol(f"{r_} red, {b} blue. draw 2 {'with' if rep else 'without'} replacement. p(both red)?")
        t = S.w(f"total=«{r_}+{b}»\n")
        if rep:
            p = S.w(f"p=«({r_}/{t})^2»\n")
        else:
            p = S.w(f"p=«{r_}/{t}*({r_}-1)/({t}-1)»\n")
        S.w(f"ans: {p}")
    elif form == 'indep':
        a, b = R.randint(1, 9) / 10, R.randint(1, 9) / 10
        S = Sol(sp(R, f"p(a)={n(a)},p(b)={n(b)},independent,p(a and b)"))
        p = S.w(f"p(a)p(b)=«{n(a)}*{n(b)}»\n")
        S.w(f"ans: {p}")
    elif form == 'union':
        a, b = R.randint(1, 9) / 10, R.randint(1, 9) / 10
        ab = round(R.uniform(0, min(a, b)), 2)
        S = Sol(sp(R, f"p(a)={n(a)},p(b)={n(b)},p(a and b)={n(ab)},p(a or b)"))
        p = S.w(f"p(a)+p(b)-p(a and b)=«{n(a)}+{n(b)}-{n(ab)}»\n")
        S.w(f"ans: {p}")
    elif form == 'binom':
        nn, k = R.randint(2, 15), 0
        k = R.randint(0, nn)
        p = R.choice([0.5, 0.2, 0.3, 0.1, 0.25, 0.6, 0.7, 0.4, 0.8, 0.9])
        S = Sol(sp(R, f"binomial n={nn},p={n(p)},k={k}"))
        r = S.w(f"ncr(n,k)p^k(1-p)^(n-k)=«ncr({nn},{k})*{n(p)}^{k}*(1-{n(p)})^({nn}-{k})»\n")
        S.w(f"ans: {r}")
    else:
        t = R.randint(2, 12)
        ways = 6 - abs(t - 7)
        S = Sol(f"roll two dice. p(sum is {t})?")
        S.w(f"ways to make {t}: {ways}\n")
        p = S.w(f"p=«{ways}/36»\n")
        S.w(f"ans: {p}")
    return S


GENS = {
    'lin': g_lin, 'ineq': g_ineq, 'sys': g_sys, 'slope': g_slope, 'expand': g_expand,
    'fac': g_fac, 'quad': g_quad, 'expo': g_expo, 'func': g_func,
    'pyth': g_pyth, 'area': g_area, 'vol': g_vol, 'dist': g_dist, 'angle': g_angle, 'sim': g_sim,
    'rtrig': g_rtrig, 'unit': g_unit, 'seq': g_seq, 'laws': g_laws, 'vec': g_vec,
    'lim': g_lim, 'deriv': g_deriv, 'integ': g_integ, 'tang': g_tang,
    'desc': g_desc, 'sd': g_sd, 'prob': g_prob,
}
assert set(GENS) == set(TOPIC_NAMES)


def generate(topic, R):
    S = GENS[topic](R)
    return S.prompt, S


if __name__ == '__main__':
    import sys
    sys.stdout.reconfigure(encoding='utf-8')
    R = random.Random(int(sys.argv[1]) if len(sys.argv) > 1 else 1)
    only = sys.argv[2:] or TOPIC_NAMES
    for t in only:
        for _ in range(2):
            p, S = generate(t, R)
            print(f"=== [{t}] {p}\n{S.render()}\n")
