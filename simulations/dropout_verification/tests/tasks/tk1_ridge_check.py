"""Readout check for TK1 (simulation_plan.md): hr_ridge (harness.c) against an
independent formulation.

hr_ridge centres X and Y and minimizes |Xc W - Yc|^2 + lambda |W|^2 (by SVD
since 2026-12-17; normal equations before, DEBT.md TD7), then
b = mean(Y) - mean(X) W. Here the same problem is solved with the augmented
design A = [X 1] and penalty P = diag(lambda, ..., lambda, 0), i.e. the bias is
an unpenalized column: (A'A + P) [W; b] = A'Y, by numpy's least squares on the
stacked system [A; sqrt(P)] [W; b] = [Y; 0].

Pass: max |W_C - W_ref| and |b_C - b_ref| <= 1e-8 relative to max |W_ref|, |b_ref|,
for each lambda.

Usage: python3 tk1_ridge_check.py <ridge.bin>   (from tk1_unit)
"""
import sys

import numpy as np

TOL = 1e-8


def main(path):
    d = np.fromfile(path, dtype="<f8")
    T, F, K, NL = (int(v) for v in d[:4])
    p = 4
    lam = d[p:p + NL]; p += NL
    X = d[p:p + T * F].reshape(T, F); p += T * F
    Y = d[p:p + T * K].reshape(T, K); p += T * K
    fails = 0
    for i in range(NL):
        W = d[p:p + F * K].reshape(F, K); p += F * K
        b = d[p:p + K]; p += K
        A = np.hstack([X, np.ones((T, 1))])
        S = np.sqrt(np.r_[np.full(F, lam[i]), 0.0])
        Aa = np.vstack([A, np.diag(S)])
        Ya = np.vstack([Y, np.zeros((F + 1, K))])
        sol = np.linalg.lstsq(Aa, Ya, rcond=None)[0]
        Wr, br = sol[:F], sol[F]
        ew = np.abs(W - Wr).max() / np.abs(Wr).max()
        eb = np.abs(b - br).max() / np.abs(br).max()
        ok = max(ew, eb) <= TOL
        fails += not ok
        print(f"ridge lambda={lam[i]:g}: rel diff W {ew:.1e}, b {eb:.1e}  {'pass' if ok else 'FAIL'}")
    assert p == d.size
    print("ridge: all checks passed" if fails == 0 else f"ridge: {fails} FAILURE(S)")
    return fails


if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1]) else 0)
