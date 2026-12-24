"""Independent recomputation of the firing-regime descriptors (harness/regime.h)
on regime_unit's spike sets A and B.

Same definitions, written separately with numpy: ISIs inside the window, CV =
population sd / mean for neurons with at least min_isi ISIs, mean CV, mean CV^2,
median CV; counts in floor(T / b) bins for b in 1, 2, 5, 10; Pearson
correlation (np.corrcoef) over all pairs of neurons with non-constant counts,
mean over pairs.
Pass: neuron and pair counts equal the C results exactly, and every mean
within 1e-12 relative (or 1e-14 absolute).

Usage: regime_check.py <out.bin>
"""
import sys

import numpy as np

BINS = (1, 2, 5, 10)


def descriptors(S, n0, min_isi):
    W = S[n0:]
    T = W.shape[0]
    cvs = []
    for j in range(W.shape[1]):
        t = np.flatnonzero(W[:, j])
        d = np.diff(t).astype(float)
        if len(d) >= min_isi:
            cvs.append(d.std() / d.mean())
    cvs = np.array(cvs)
    out = {"n_cv": len(cvs), "cv": (cvs.mean(), (cvs ** 2).mean(), np.median(cvs)) if len(cvs) else (0, 0, 0)}
    pairs, corr = [], []
    for b in BINS:
        nb = T // b
        C = W[: nb * b].reshape(nb, b, -1).sum(axis=1)
        keep = C.std(axis=0) > 0
        R = np.corrcoef(C[:, keep].T)
        iu = np.triu_indices(R.shape[0], 1)
        pairs.append(len(iu[0]))
        corr.append(R[iu].mean() if len(iu[0]) else 0.0)
    out["pairs"], out["corr"] = pairs, corr
    return out


def close(a, b):
    return abs(a - b) <= max(1e-12 * abs(b), 1e-14)


def main(path):
    with open(path, "rb") as f:
        steps, na, nb, n0, min_isi = np.fromfile(f, dtype=np.int64, count=5)
        res = []
        for _ in range(2):
            ni = np.fromfile(f, dtype=np.int64, count=5)
            nd = np.fromfile(f, dtype=np.float64, count=7)
            res.append((ni, nd))
        A = np.fromfile(f, dtype=np.float64, count=steps * na).reshape(steps, na)
        B = np.fromfile(f, dtype=np.float64, count=steps * nb).reshape(steps, nb)
    ok = True
    for name, S, (ni, nd) in (("A", A, res[0]), ("B", B, res[1])):
        p = descriptors(S, n0, min_isi)
        counts_ok = p["n_cv"] == ni[0] and list(p["pairs"]) == list(ni[1:])
        vals = list(p["cv"]) + list(p["corr"])
        vals_ok = all(close(c, v) for c, v in zip(nd, vals))
        worst = max(abs(c - v) for c, v in zip(nd, vals))
        ok &= counts_ok and vals_ok
        print(f"Regime numpy recomputation, set {name}: counts {'equal' if counts_ok else 'DIFFER'},"
              f" max |C - numpy| {worst:.1e}  {'pass' if counts_ok and vals_ok else 'FAIL'}")
    return ok


if __name__ == "__main__":
    sys.exit(0 if main(sys.argv[1]) else 1)
