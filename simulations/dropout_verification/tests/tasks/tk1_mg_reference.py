"""TK1a (simulation_plan.md, Phase 0), reference side: compare the C Mackey-Glass
generator (tasks/mackey_glass/mg.c: fixed-step RK4, Hermite midpoint delay)
with an independent integration.

Reference: the method of steps. On each interval [k tau, (k+1) tau] the delayed
term is known from the previous interval's dense output, so the equation is an
ODE, solved with scipy's DOP853 (adaptive, 8th order) at rtol = atol = 1e-13.
Each interval starts exactly at a breaking point (where the solution's
derivatives jump), so the solver never steps across one.

The series is chaotic, so two correct integrators separate exponentially. The
criterion "matches a reference integration to 1e-6" (plan, TK1) is judged
over t in [0, 1000]; the script also reports where the difference first
exceeds 1e-6 and the growth rate of the difference, which estimates the
largest Lyapunov exponent (about 0.006-0.007 per time unit for tau = 17 in the
literature).

Checks:
  TK1a  max |x_C(h=0.01) - x_ref| <= 1e-6 over t in [0, 1000]
  order self-convergence over t <= 200 at h = 0.01, 0.005, 0.0025:
        log2(max|x(h) - x(h/2)| / max|x(h/2) - x(h/4)|) >= 2.5. (Comparing each
        h with the reference instead does not work: the C error is below the
        reference's own accuracy, about 1e-10.)
Reported: horizon of the 1e-6 agreement, growth rate, long-run mean and std.

Usage: python3 tk1_mg_reference.py <dump.bin>
Run with the venv that has numpy and scipy: /home/spacebar/venv/bin/python3
"""
import sys

import numpy as np
from scipy.integrate import solve_ivp

A, B, TAU, P = 0.2, 0.1, 17.0, 10.0
HORIZON, TOL = 1000, 1e-6


def reference(x_hist, t_end, rtol=1e-13):
    pieces = []          # (t0, t1, dense output) per interval

    def hist(t):
        if t <= 0.0:
            return x_hist
        k = min(int(t // TAU), len(pieces) - 1)
        t0, t1, sol = pieces[k]
        if t < t0:                       # rounding at an interval edge
            t0, t1, sol = pieces[k - 1]
        return float(sol(t))

    x0, t0 = x_hist, 0.0
    while t0 < t_end:
        t1 = t0 + TAU

        def f(t, y):
            xd = hist(t - TAU)
            return [A * xd / (1.0 + xd ** P) - B * y[0]]

        s = solve_ivp(f, (t0, t1), [x0], method="DOP853", rtol=rtol, atol=rtol,
                      dense_output=True)
        if not s.success:
            raise RuntimeError(s.message)
        pieces.append((t0, t1, lambda t, d=s.sol: d(t)[0]))
        x0, t0 = s.y[0, -1], t1
    return np.array([hist(float(t)) if t > 0 else x_hist for t in range(int(t_end) + 1)])


def main(path):
    d = np.fromfile(path, dtype="<f8")
    n, x_hist = int(d[0]), d[1]
    c1, c2, c3 = d[2:2 + n], d[2 + n:2 + 2 * n], d[2 + 2 * n:2 + 3 * n]
    assert d.size == 2 + 3 * n
    ref = reference(x_hist, n - 1)
    ref2 = reference(x_hist, n - 1, rtol=1e-12)
    e1, e2, er = np.abs(c1 - ref), np.abs(c2 - ref), np.abs(ref2 - ref)

    fails = 0
    m = e1[:HORIZON + 1].max()
    ok = m <= TOL
    fails += not ok
    print(f"TK1a: max |C(h=0.01) - ref| over t <= {HORIZON}: {m:.1e}  {'pass' if ok else 'FAIL'}")
    d12, d23 = np.abs(c1 - c2)[:201].max(), np.abs(c2 - c3)[:201].max()
    order = np.log2(d12 / d23)
    ok = order >= 2.5
    fails += not ok
    print(f"order: t <= 200, |x(.01)-x(.005)| {d12:.1e}, |x(.005)-x(.0025)| {d23:.1e},"
          f" observed order {order:.2f}  {'pass' if ok else 'FAIL'}")
    print(f"  error vs reference, t <= 200: h=0.01 {e1[:201].max():.1e}, h=0.005 {e2[:201].max():.1e}"
          f" (reference-limited)")
    print(f"reference at rtol 1e-12 vs 1e-13, t <= {HORIZON}: {er[:HORIZON + 1].max():.1e}")
    for name, e in (("C h=0.01", e1), ("C h=0.005", e2), ("ref rtol 1e-12", er)):
        over = np.flatnonzero(e > TOL)
        print(f"  {name}: first t with |diff| > 1e-6: {over[0] if over.size else 'none'} (of {n - 1})")
    # Growth rate of the separation between the two C step sizes, fitted where
    # it is between 1e-10 and 1e-3 (above rounding, below saturation).
    sep = np.abs(c1 - c2)
    sel = np.flatnonzero((sep > 1e-10) & (sep < 1e-3))
    if sel.size > 50:
        rate = np.polyfit(sel, np.log(np.maximum.accumulate(sep)[sel]), 1)[0]
        print(f"growth rate of |C(h=0.01) - C(h=0.005)|: {rate:.4f} per time unit")
    print(f"series t >= 500: mean {c1[500:].mean():.4f}, std {c1[500:].std():.4f},"
          f" min {c1.min():.4f}, max {c1.max():.4f}")
    print("TK1a: all checks passed" if fails == 0 else f"TK1a: {fails} FAILURE(S)")
    return fails


if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1]) else 0)
