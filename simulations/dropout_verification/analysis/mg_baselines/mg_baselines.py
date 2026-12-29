"""Baseline predictors of x_{n+h} for Mackey-Glass (DEBT TD3, the gate rule).

Reads s_<x_hist>.bin series written by dump_series.c (raw doubles). It fits
on s_0.6.bin and scores out of sample on the others, and over 5000-step
windows (the task's test length). NRMSE is normalized by the std of the
target over the window scored, as in the task.

  persistence      x_{n+h} = x_n; equals sqrt(2(1 - rho(h))) exactly
  linear(x_n)      least squares on x_n; equals sqrt(1 - rho(h)^2)
  poly deg d       Chebyshev least squares on x_n          } memoryless:
  binned nb        equal-count bins of x_n, the bin's mean } estimates of E[x_{n+h} | x_n]
  linear on k lags least squares on x_n .. x_{n-k+1} (uses memory; context only)

  tanh features    (with --nonlinear) ridge on NF random tanh features of the
                   last k values: a nonlinear readout given the delays as inputs

Usage:  python3 mg_baselines.py DIR [h] [--lags 2,4,...] [--nonlinear]
        (DIR holds s_0.6, s_0.9, s_1.2, s_0.75)
Run on 2026-12-24 with 200000 samples per series, h = 6; numbers in DEBT TD3.
--lags and --nonlinear added 2026-12-28 for horizons 17, 50 and 84 (RESULTS).
"""
import sys

import numpy as np

argv = sys.argv[1:]
LAGS = [2, 4, 8, 17, 34]
if "--lags" in argv:
    i = argv.index("--lags")
    LAGS = [int(v) for v in argv[i + 1].split(",")]
    del argv[i:i + 2]
NONLINEAR = "--nonlinear" in argv
argv = [a for a in argv if a != "--nonlinear"]
D = argv[0]
h = int(argv[1]) if len(argv) > 1 else 6
NF = 1000            # random tanh features
FEAT_SEED = 20261228 # fixed, so the features are reproducible
NAMES = ["0.6", "0.9", "1.2", "0.75"]
S = {x: np.fromfile(f"{D}/s_{x}.bin") for x in NAMES}
tr = S["0.6"]


def pairs(s):
    return s[:-h], s[h:]


def nrmse(y, yh):
    return np.sqrt(np.mean((y - yh) ** 2)) / np.std(y)


X, Y = pairs(tr)
lo, hi = X.min(), X.max()


def poly_fit(d):
    z = lambda x: 2 * (x - lo) / (hi - lo) - 1
    c = np.polynomial.chebyshev.chebfit(z(X), Y, d)
    return lambda x: np.polynomial.chebyshev.chebval(np.clip(z(x), -1, 1), c)


def bin_fit(nb):
    e = np.quantile(X, np.linspace(0, 1, nb + 1))
    m = np.array([Y[(X >= e[i]) & (X <= e[i + 1])].mean() for i in range(nb)])
    return lambda x: m[np.clip(np.searchsorted(e, x, side="right") - 1, 0, nb - 1)]


def lag_fit(k):
    def feats(s):
        i = np.arange(k - 1, len(s) - h)
        F = np.stack([s[i - j] for j in range(k)] + [np.ones(len(i))], 1)
        return F, s[i + h]
    F, y = feats(tr)
    w = np.linalg.lstsq(F, y, rcond=None)[0]
    return lambda s: (lambda F, y: (y, F @ w))(*feats(s))


models = {"persistence": lambda x: x, "linear(x_n)": poly_fit(1)}
for d in [3, 5, 9, 15, 25]:
    models[f"poly deg {d}"] = poly_fit(d)
for nb in [50, 100, 200, 400]:
    models[f"binned {nb}"] = bin_fit(nb)

print(f"horizon {h}")
print("rho(h) per series:", {k: round(float(np.corrcoef(*pairs(s))[0, 1]), 4) for k, s in S.items()})
r = np.corrcoef(X, Y)[0, 1]
print(f"from rho = {r:.4f}: persistence sqrt(2(1-rho)) = {np.sqrt(2 * (1 - r)):.4f}, "
      f"linear sqrt(1-rho^2) = {np.sqrt(1 - r * r):.4f}")
print(f"{'model':16s} fit     " + "  ".join(f"test {k:4s}" for k in NAMES[1:])
      + "   5000-step windows of the test series: min / median / max")
for name, f in models.items():
    out = [nrmse(y, f(x)) for x, y in (pairs(S[k]) for k in NAMES)]
    win = []
    for k in NAMES[1:]:
        x, y = pairs(S[k])
        for a in range(0, len(x) - 5000 + 1, 5000):
            win.append(nrmse(y[a:a + 5000], f(x[a:a + 5000])))
    print(f"{name:16s} {out[0]:.4f}  " + "  ".join(f"{o:.4f}   " for o in out[1:])
          + f"   {min(win):.4f} / {np.median(win):.4f} / {max(win):.4f}  (n = {len(win)})")
print("linear on k lags x_n .. x_{n-k+1} (uses memory):")
for k in LAGS:
    f = lag_fit(k)
    print(f"  k = {k:3d}: fit {nrmse(*f(tr)):.4f}  tests "
          + " ".join(f"{nrmse(*f(S[s])):.4f}" for s in NAMES[1:]))

if NONLINEAR:
    mu, sd = tr.mean(), tr.std()
    LAMS = [10.0 ** e for e in range(-8, 3)]
    CH = 20000

    def tanh_fit(k):
        rng = np.random.default_rng(FEAT_SEED + k)
        A = rng.standard_normal((k, NF)) / np.sqrt(k)
        b = rng.uniform(-1, 1, NF)

        def blocks(s, a0, a1):
            # rows n = a0 .. a1-1 of the usable range n = k-1 .. len(s)-h-1
            for c in range(a0, a1, CH):
                i = np.arange(k - 1 + c, k - 1 + min(c + CH, a1))
                Z = (np.stack([s[i - j] for j in range(k)], 1) - mu) / sd
                F = np.tanh(Z @ A + b)
                yield np.hstack([F, np.ones((len(i), 1))]), s[i + h]

        def gram(s, a0, a1):
            G = np.zeros((NF + 1, NF + 1)); v = np.zeros(NF + 1)
            for F, y in blocks(s, a0, a1):
                G += F.T @ F; v += F.T @ y
            return G, v

        def score(s, w, a0=0, a1=None):
            a1 = len(s) - h - k + 1 if a1 is None else a1
            y = np.concatenate([yy for _, yy in blocks(s, a0, a1)])
            p = np.concatenate([F @ w for F, _ in blocks(s, a0, a1)])
            return nrmse(y, p)

        n = len(tr) - h - k + 1
        cut = int(0.8 * n)
        G, v = gram(tr, 0, cut)
        val = {lam: score(tr, np.linalg.solve(G + lam * np.eye(NF + 1), v), cut, n) for lam in LAMS}
        lam = min(val, key=val.get)
        G, v = gram(tr, 0, n)
        w = np.linalg.solve(G + lam * np.eye(NF + 1), v)
        return lam, val[lam], score(tr, w), [score(S[s], w) for s in NAMES[1:]]

    print(f"ridge on {NF} random tanh features of k lags (nonlinear; lambda by 80/20 on the fit series):")
    for k in LAGS:
        lam, v, fit, tests = tanh_fit(k)
        print(f"  k = {k:3d}: lambda {lam:.0e}  val {v:.4f}  fit {fit:.4f}  tests "
              + " ".join(f"{t:.4f}" for t in tests))
