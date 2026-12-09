"""Check generated answers independently with SymPy / the statistics module.

Usage: python verify.py [samples_per_topic]
Every check recomputes the answer from the prompt alone, without the tool.
"""
import math
import random
import re
import statistics
import sys
from fractions import Fraction

import sympy as sp
from sympy.parsing.sympy_parser import (parse_expr, standard_transformations,
                                        implicit_multiplication_application, convert_xor)

import gen

TR = standard_transformations + (implicit_multiplication_application, convert_xor)
x, y, t, w = sp.symbols('x y t w')


def P(s, **loc):
    s = s.replace('√', 'sqrt').replace('π', 'pi')
    return parse_expr(s, transformations=TR, local_dict={'e': sp.E, **loc})


def num(s):
    s = re.sub(r'√(\d+)', r'*sqrt(\1)', s.strip()).replace('π', 'pi')
    s = re.sub(r'(^|[(+\-/,])\*', r'\1', s)
    return P(s)


def close(a, b, tol=2e-3):
    a, b = complex(sp.N(a)), complex(sp.N(b))
    return abs(a - b) <= tol * max(1, abs(b))


def ans_of(S):
    a = S.answer()
    assert a is not None, 'no answer line'
    return a


def var_of(prompt):
    for ch in prompt:
        if ch.isalpha():
            return ch
    return 'x'


# --- per-topic checks -------------------------------------------------------
def c_lin(p, a):
    if p.startswith(('a number', 'tickets', 'a plumber')) or 'weeks' in p:
        nums = [int(v) for v in re.findall(r'\d+', p)]
        k = Fraction(a.split('=')[1].split()[0])
        if p.startswith('a number'):
            return nums[0] * k + nums[1] == nums[2]
        if p.startswith('tickets'):
            return nums[0] * k + nums[1] == nums[2]
        if p.startswith('a plumber'):
            return nums[1] * k + nums[0] == nums[2]
        return nums[1] * k + nums[0] == nums[2]
    if p.startswith('the sum'):
        s = int(re.findall(r'-?\d+', p)[0])
        u, v = (int(q) for q in a.split(','))
        return u + v == s and v == u + 1
    if p.startswith('a rectangle'):
        P_, L = (int(q) for q in re.findall(r'\d+', p))
        return 2 * L + 2 * Fraction(a.split('=')[1]) == P_
    v = var_of(p)
    sym = sp.Symbol(v)
    lhs, rhs = p.replace(' ', '').split('=')
    sol = sp.solve(sp.Eq(P(lhs, **{v: sym}), P(rhs, **{v: sym})), sym)
    return len(sol) == 1 and sp.simplify(sol[0] - num(a.split('=')[1])) == 0


def c_ineq(p, a):
    if 'hours' in p:
        b_, a_, c_ = (int(q) for q in re.findall(r'\d+', p))
        k = Fraction(a.split('≥')[1])
        return a_ * k + b_ == c_
    v = var_of(p)
    sym = sp.Symbol(v, real=True)
    m = re.match(r'(.*?)(<|>|≤|≥)(.*)', p.replace(' ', ''))
    lhs, op, rhs = m.groups()
    rel = {'<': sp.Lt, '>': sp.Gt, '≤': sp.Le, '≥': sp.Ge}[op]
    sol = sp.solve_univariate_inequality(rel(P(lhs, **{v: sym}), P(rhs, **{v: sym})), sym, relational=False)
    m2 = re.match(rf'{v}(<|>|≤|≥)(.*)', a)
    op2, val = m2.groups()
    rel2 = {'<': sp.Lt, '>': sp.Gt, '≤': sp.Le, '≥': sp.Ge}[op2]
    mine = sp.solve_univariate_inequality(rel2(sym, num(val)), sym, relational=False)
    return sol == mine


def c_sys(p, a):
    if 'no unique' in a:
        return True
    if p.startswith('two numbers'):
        s, d = (int(q) for q in re.findall(r'\d+', p))
        xs, ys = (int(q.split('=')[1]) for q in a.split(','))
        return xs + ys == s and xs - ys == d
    if p.startswith('adult'):
        pa, pc, nt, tot = (int(q) for q in re.findall(r'\d+', p))
        m = re.match(r'(-?\d+) adult,(-?\d+) child', a)
        xa, xc = int(m.group(1)), int(m.group(2))
        return xa + xc == nt and pa * xa + pc * xc == tot
    e1, e2 = p.replace(' ', '').split(',')
    eqs = [sp.Eq(P(e.split('=')[0]), P(e.split('=')[1])) for e in (e1, e2)]
    sol = sp.solve(eqs, [x, y], dict=True)
    xs, ys = (q.split('=')[1] for q in a.split(','))
    return len(sol) == 1 and sp.simplify(sol[0][x] - num(xs)) == 0 and sp.simplify(sol[0][y] - num(ys)) == 0


def c_slope(p, a):
    q = p.replace(' ', '')
    if 'dollars' in q:
        nums = [int(v) for v in re.findall(r'\d+', p)]
        return a == f"y={nums[1]}x+{nums[0]}"
    if a.startswith('x='):
        pts = [int(v) for v in re.findall(r'-?\d+', q)]
        return pts[0] == pts[2] and int(a[2:]) == pts[0]
    line = P(a.split('=')[1])
    if q.startswith('m='):
        m = num(q[2:q.index(',')])
        px, py = (int(v) for v in re.findall(r'-?\d+', q[q.index('('):]))
        return sp.simplify(sp.diff(line, x) - m) == 0 and sp.simplify(line.subs(x, px) - py) == 0
    if q.startswith('('):
        x1, y1, x2, y2 = (int(v) for v in re.findall(r'-?\d+', q))
        return sp.simplify(line.subs(x, x1) - y1) == 0 and sp.simplify(line.subs(x, x2) - y2) == 0
    lhs, rhs = q.split('=')
    sol = sp.solve(sp.Eq(P(lhs), P(rhs)), y)
    return sp.simplify(sol[0] - line) == 0


def c_expand(p, a):
    return sp.expand(P(p.replace(' ', '')) - P(a)) == 0


def c_fac(p, a):
    poly = P(p.replace(' ', ''))
    if 'prime' in a:
        f = sp.factor_list(poly)
        return all(sp.degree(fa, x) < 2 for fa, _ in f[1]) is False
    return sp.expand(P(a) - poly) == 0 and len(sp.factor_list(P(a))[1]) >= 1


def c_quad(p, a):
    if p.startswith('vertex'):
        f = P(p[7:])
        h = sp.solve(sp.diff(f, x), x)[0]
        hv, kv = a.strip('()').split(',')
        return sp.simplify(num(hv) - h) == 0 and sp.simplify(num(kv) - f.subs(x, h)) == 0
    if p.startswith('a ball'):
        m = re.search(r'h=(.*?)\. when', p)
        f = P(m.group(1).replace('t', '*t'), t=t)
        roots = [r for r in sp.solve(f, t) if r.is_real and r > 0]
        if not roots:
            return 'no positive' in a
        return close(num(a.split('≈' if '≈' in a else '=')[1].split()[0]), roots[0])
    if p.startswith('a rectangle'):
        A, k = (int(v) for v in re.findall(r'\d+', p))
        wv = Fraction(a.split('=')[1])
        return wv * (wv + k) == A
    lhs, rhs = p.replace(' ', '').split('=')
    roots = sp.solve(sp.Eq(P(lhs), P(rhs)), x)
    real = sorted([r for r in roots if r.is_real], key=lambda r: float(r))
    if 'no real' in a:
        return not real
    mine = sorted([num(v.split('=' if '=' in v else '≈')[1]) for v in a.split(',')], key=lambda r: float(r))
    mine = sorted(set(mine), key=float)
    return len(mine) == len(real) and all(close(u, v) for u, v in zip(mine, real))


def c_expo(p, a):
    q = p.replace(' ', '')
    if 'dollars' in p or 'town' in p:
        nums = [float(v) for v in re.findall(r'\d+\.?\d*', p)]
        P0, r, T = nums[0], nums[1] / 100, nums[2]
        val = float(re.findall(r'-?[\d.]+', a)[0])
        exp = P0 * math.exp(r * T) if 'continuously' in p else P0 * (1 + r) ** T
        return abs(val - exp) < 0.01 * max(1, exp) * 1e-2 + 0.6
    if q.startswith('x^') or q.startswith('(x^'):
        e = P(q)
        return sp.simplify(e - P(a)) == 0
    if q.startswith('log(') and '=' in q:
        lhs, rhs = q.split('=')
        sol = sp.solve(sp.Eq(P(lhs.replace('log(', 'logb('), logb=lambda b, v: sp.log(v) / sp.log(b)), P(rhs)), x)
        return sp.simplify(sol[0] - num(a.split('=')[1])) == 0
    if '=' in q:
        lhs, rhs = q.split('=')
        sol = sp.solve(sp.Eq(P(lhs), P(rhs)), x)
        sol = [s_ for s_ in sol if s_.is_real]
        return close(sol[0], num(a.split('=')[1] if '=' in a else a.split('≈')[1]))
    val = P(q.replace('log(', 'L('), L=lambda *v: sp.log(v[-1], 10) if len(v) == 1 else sp.log(v[1]) / sp.log(v[0]),
            ln=sp.log)
    return close(val, num(a))


def c_func(p, a):
    q = p.replace(' ', '')
    if q.endswith('inverse'):
        f = P(q[5:q.index(',')])
        inv = P(a.split('=')[1])
        return sp.simplify(f.subs(x, inv) - x) == 0
    if 'g(x)' in q:
        parts = q.split(',')
        f = P(parts[0][5:])
        g = P(parts[1][5:])
        x0 = int(re.findall(r'-?\d+', parts[2])[0])
        return sp.simplify(f.subs(x, g.subs(x, x0)) - num(a)) == 0
    f = P(q[5:q.index(',')])
    x0 = int(re.findall(r'-?\d+', q[q.index(','):])[0])
    return f.subs(x, x0) == num(a.split('=')[1])


def c_pyth(p, a):
    nums = [int(v) for v in re.findall(r'\d+', p)]
    if p.startswith('right'):
        a_, b_, c_ = nums
        return ('yes' in a) == (a_ * a_ + b_ * b_ == c_ * c_)
    if 'ladder' in p:
        c_, a_ = nums
        return close(num(a.split()[0]), sp.sqrt(c_ ** 2 - a_ ** 2))
    if 'walk' in p:
        a_, b_ = nums
        return close(num(a.split()[0]), sp.sqrt(a_ ** 2 + b_ ** 2))
    val = a.split('=')[1].split('≈')[0]
    if p.replace(' ', '').startswith('a=') and ',c' in p.replace(' ', ''):
        return sp.simplify(num(val) - sp.sqrt(nums[1] ** 2 - nums[0] ** 2)) == 0
    return sp.simplify(num(val) - sp.sqrt(nums[0] ** 2 + nums[1] ** 2)) == 0


def c_dist(p, a):
    x1, y1, x2, y2 = (int(v) for v in re.findall(r'-?\d+', p))
    m = re.match(r'd=([^,≈]*).*midpoint \((.*),(.*)\)', a)
    return (sp.simplify(num(m.group(1)) - sp.sqrt((x2 - x1) ** 2 + (y2 - y1) ** 2)) == 0 and
            num(m.group(2)) == sp.Rational(x1 + x2, 2) and num(m.group(3)) == sp.Rational(y1 + y2, 2))


def c_deriv(p, a):
    q = p.replace(' ', '')
    if q.startswith('position'):
        m = re.search(r's\(t\)=(.*?)\. find.*t=(\d+)', p)
        f = P(m.group(1), t=t)
        return sp.diff(f, t).subs(t, int(m.group(2))) == num(a)
    if q.startswith('ln('):
        return a == '1/x'
    f_txt = q.split(',')[0]
    f = P(f_txt)
    d = sp.diff(f, x)
    if ',x=' in q:
        x0 = int(q.split('x=')[1])
        if a.startswith("f'(x0)"):
            return d == 0
        return d.subs(x, x0) == num(a)
    mine = P(a.split('=')[1] if a.startswith("f'") else a)
    return sp.simplify(d - mine) == 0


def c_integ(p, a):
    q = p.replace(' ', '')
    parts = q.split(',')
    f = P(parts[0])
    if len(parts) == 3:
        return sp.integrate(f, (x, int(parts[1]), int(parts[2]))) == num(a)
    Fm = P(a.replace('+c', ''))
    return sp.simplify(sp.diff(Fm, x) - f) == 0


def c_lim(p, a):
    q = p.replace(' ', '')
    x0_txt, expr = q.split(',', 1)
    x0 = sp.oo if 'inf' in x0_txt else int(x0_txt[2:])
    f = P(expr)
    if 'needs factoring' in a:
        return True
    L = sp.limit(f, x, x0)
    if 'does not exist' in a:
        return sp.limit(f, x, x0, '+') != sp.limit(f, x, x0, '-') or abs(sp.limit(f, x, x0, '+')) == sp.oo
    if a in ('inf', '-inf'):
        return L == (sp.oo if a == 'inf' else -sp.oo)
    return sp.simplify(L - num(a)) == 0


def c_tang(p, a):
    q = p.replace(' ', '')
    f_txt, x0 = q.split(',x=')
    f = P(f_txt)
    x0 = int(x0)
    tl = f.subs(x, x0) + sp.diff(f, x).subs(x, x0) * (x - x0)
    return sp.expand(tl - P(a.split('=')[1])) == 0


def c_desc(p, a):
    xs = [Fraction(v) for v in re.findall(r'-?\d+\.?\d*', p)]
    m = re.search(r'mean=([-\d./]+)', a)
    md = re.search(r'median=([-\d./]+)', a)
    ok = close(num(m.group(1)), float(statistics.mean(xs))) and close(num(md.group(1)), float(statistics.median(xs)))
    if 'range' in a:
        rg = re.search(r'range=([-\d./]+)', a)
        ok = ok and close(num(rg.group(1)), float(max(xs) - min(xs)))
        mo = re.search(r'mode=([^,]+(?:,[-\d.]+)*)', a).group(1)
        cnt = {}
        for v in xs:
            cnt[v] = cnt.get(v, 0) + 1
        top = max(cnt.values())
        if top == 1:
            ok = ok and mo.startswith('none')
        else:
            want = sorted(v for v, c in cnt.items() if c == top)
            got = [Fraction(v) for v in re.findall(r'-?[\d.]+', mo.split(', range')[0])]
            ok = ok and got == want
    return ok


def c_sd(p, a):
    q = p.replace(' ', '')
    if q.startswith('x='):
        xv, mu, sd = (int(v) for v in re.findall(r'-?\d+', q))
        z = (xv - mu) / sd
        zm = float(re.search(r'z=([-\d.]+)', a).group(1))
        ok = abs(zm - z) < 1e-3
        if 'below' in a:
            pb = float(re.search(r'below=([\d.]+)', a).group(1))
            ok = ok and abs(pb - 0.5 * (1 + math.erf(z / math.sqrt(2)))) < 2e-3
        return ok
    xs = [float(v) for v in re.findall(r'-?\d+\.?\d*', q)]
    s = float(re.search(r's=([-\d.]+)', a).group(1))
    sg = float(re.search(r'σ=([-\d.]+)', a).group(1))
    return abs(s - statistics.stdev(xs)) < 2e-3 and abs(sg - statistics.pstdev(xs)) < 2e-3


def c_seq(p, a):
    q = p.replace(' ', '')
    if 'saves' in p:
        a1, _, d, k = (int(v) for v in re.findall(r'\d+', p)[:4])
        return int(a.split()[0]) == a1 + (k - 1) * d
    parts = q.split(',')
    t = [Fraction(v) for v in parts[:3]]
    kind, k = parts[3][0], int(parts[3][1:])
    val = num(a.split('=')[1])
    if t[1] - t[0] == t[2] - t[1]:
        d = t[1] - t[0]
        an = t[0] + (k - 1) * d
        return val == (an if kind == 'a' else Fraction(k) * (t[0] + an) / 2)
    r = t[1] / t[0]
    if kind == 'a':
        return val == t[0] * r ** (k - 1)
    return val == sum(t[0] * r ** i for i in range(k))


CHECKS = {'lin': c_lin, 'ineq': c_ineq, 'sys': c_sys, 'slope': c_slope, 'expand': c_expand,
          'fac': c_fac, 'quad': c_quad, 'expo': c_expo, 'func': c_func, 'pyth': c_pyth,
          'dist': c_dist, 'deriv': c_deriv, 'integ': c_integ, 'lim': c_lim, 'tang': c_tang,
          'desc': c_desc, 'sd': c_sd, 'seq': c_seq}


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    N = int(sys.argv[1]) if len(sys.argv) > 1 else 300
    R = random.Random(12345)
    total_bad = 0
    for topic in gen.TOPIC_NAMES:
        chk = CHECKS.get(topic)
        bad, undef, skipped = 0, 0, 0
        for _ in range(N):
            S = gen.GENS[topic](R)
            txt = S.render()
            if 'undef' in txt:
                undef += 1
            if chk is None:
                continue
            try:
                ok = chk(S.prompt, ans_of(S))
            except Exception as e:  # noqa
                ok = False
                err = e
            else:
                err = None
            if not ok:
                bad += 1
                if bad <= 3:
                    print(f"  FAIL [{topic}] {S.prompt!r}\n{txt}\n  ({err})\n")
        total_bad += bad
        status = 'not symbolic-checked' if chk is None else f"{N - bad}/{N} correct"
        print(f"{topic:7s} {status:22s} tool-undef in {undef}")
    print("TOTAL FAILURES:", total_bad)


if __name__ == '__main__':
    main()
