"""Ridge numerics at small lambda (DEBT.md TD7).

Re-solves every lambda of mg_run's grid on the real feature matrix with
numpy's SVD, which does not square the condition number of the centred
features Xc:
    W = V diag(d) U' yc,   b = mean(y) - mean(X) W,
    d_i = s_i / (s_i^2 + lambda), or 0 when s_i <= max(T, F) eps s_max,
on the same 80% fit window, and compares with the harness (hr_ridge_path).
Singular values below that cut are rounding noise (numpy's pinv rule); the
exact ridge solution gives null directions weight 0, but s / lambda on a noise
value is not small at tiny lambda.

History (2026-12-17):
  - The harness first solved the normal equations (Xc'Xc + lambda I) W = Xc'yc
    by Cholesky. On the linear control's nearly low-rank features this check
    showed that solve refused lambda <= 1e-12 and was off by up to 5e-5 std(y)
    at 1e-11, so mg_run chose 1e-11 instead of 1e-14.
  - The harness then used LAPACK's SVD (dgesdd) without the cut. The TK1
    ridge check showed the cost: a zero column's noise singular value
    (7.6e-16) got weight 7.6e-10 at lambda 1e-6, and would get ~0.1 at 1e-14.
    That weight is invisible fault-free but acts when a silent neuron wakes up
    under faults. Hence the cut, in the harness and here, and criterion 3.

Criteria, judged per (config, seed) file:
  1. the lambda chosen by lowest validation NRMSE is the same under both;
  2. at the chosen lambda, the validation predictions differ by at most
     1e-6 std(y) at every step;
  3. at every lambda, the harness's W has no weight on the null directions:
     |V_null' W| <= max(1e-10, 10 eps cond) |W|, where cond = s_max / (the
     smallest kept s). Two correct SVDs agree on where the null directions
     lie only to about eps cond (the standard subspace perturbation bound),
     so a fixed tolerance cannot be met on nearly rank-deficient features.
     First version (2026-12-17): a fixed 1e-10, which the linear control
     failed at lambda <= 1e-10 with 2e-8 (cond 3.4e11, eps cond 7.6e-5).
     Without the cut, the null weight is of order 0.1 at lambda 1e-14, so the
     bound still separates the hazard from rounding.
Reported for every lambda: the condition number the normal equations would
have, both NRMSEs, max prediction difference / std(y), relative W difference.
A large W difference with a small prediction difference is expected when Xc
is ill-conditioned (many W give the same fit); the predictions are what the
experiments use.

Usage: ridge_numerics_check.py <dump.bin> [...]   exit 1 if any file fails
"""
import sys

import numpy as np

TOL_PRED = 1e-6
TOL_NULL = 1e-10
EPS = np.finfo(float).eps


def load(path):
    with open(path, "rb") as f:
        T, F, NL = np.fromfile(f, dtype=np.int64, count=3)
        X = np.fromfile(f, dtype=np.float64, count=T * F).reshape(T, F)
        y = np.fromfile(f, dtype=np.float64, count=T)
        sols = []
        for _ in range(NL):
            lam, ok, val = np.fromfile(f, dtype=np.float64, count=3)
            W = np.fromfile(f, dtype=np.float64, count=F)
            b = np.fromfile(f, dtype=np.float64, count=1)[0]
            sols.append((lam, ok == 1.0, val, W, b))
    return X, y, sols


def nrmse(p, y):
    return np.sqrt(np.mean((p - y) ** 2)) / np.std(y)


def check(path):
    X, y, sols = load(path)
    T = len(y)
    Tfit = T * 8 // 10
    Xf, yf, Xv, yv = X[:Tfit], y[:Tfit], X[Tfit:], y[Tfit:]
    mx, my = Xf.mean(0), yf.mean()
    U, s, Vt = np.linalg.svd(Xf - mx, full_matrices=False)
    uty = U.T @ (yf - my)
    smax = s[0]
    keep = s > max(Tfit, X.shape[1]) * EPS * smax
    Vnull = Vt[~keep].T
    cond = smax / s[keep][-1]
    tol_null = max(TOL_NULL, 10 * EPS * cond)
    print(f"{path}: T_fit {Tfit}, features {X.shape[1]}, zero columns {int(np.sum(np.all(Xf == Xf[0], 0)))},"
          f" cond(Xc) {smax / s[keep][-1]:.2e} over {int(keep.sum())} singular values above the noise cut")
    print(f"  {'lambda':>7} {'cond(norm.eq.)':>14} {'NRMSE harness':>13} {'NRMSE svd':>12} {'max|dp|/std':>12}"
          f" {'|dW|/|W|':>9} {'null wt':>8}")
    rows = []
    sy = np.std(yv)
    null_bad = []
    for lam, ok, val, Wc, bc in sols:
        d = np.where(keep, s / np.where(keep, s ** 2 + lam, 1.0), 0.0) if lam > 0 else np.where(keep, 1 / np.where(keep, s, 1.0), 0.0)
        Ws = Vt.T @ (d * uty)
        bs = my - mx @ Ws
        ps = Xv @ Ws + bs
        vs = nrmse(ps, yv)
        condG = (smax ** 2 + lam) / (s[-1] ** 2 + lam)
        if ok:
            pc = Xv @ Wc + bc
            dp = np.max(np.abs(pc - ps)) / sy
            dW = np.linalg.norm(Wc - Ws) / np.linalg.norm(Ws)
            nw = np.linalg.norm(Vnull.T @ Wc) / np.linalg.norm(Wc) if Vnull.shape[1] else 0.0
            if not nw <= tol_null:
                null_bad.append(f"{lam:.0e}")
            print(f"  {lam:7.0e} {condG:14.1e} {val:13.8f} {vs:12.8f} {dp:12.2e} {dW:9.1e} {nw:8.1e}")
        else:
            dp = dW = np.nan
            null_bad.append(f"{lam:.0e} (failed)")
            print(f"  {lam:7.0e} {condG:14.1e} {'failed':>13} {vs:12.8f}")
        rows.append((lam, ok, val, vs, dp))
    solved = [r for r in rows if r[1]]
    lam_c = min(solved, key=lambda r: r[2])[0]
    lam_s = min(rows, key=lambda r: r[3])[0]
    at = next(r for r in rows if r[0] == lam_c)
    ok1 = lam_c == lam_s
    ok2 = at[4] <= TOL_PRED
    bad = [f"{r[0]:.0e}" for r in rows if r[1] and not r[4] <= TOL_PRED]
    print(f"  chosen lambda: harness {lam_c:.0e}, SVD {lam_s:.0e}  {'same' if ok1 else 'DIFFERENT'}")
    print(f"  at the chosen lambda: max prediction difference {at[4]:.2e} std(y)"
          f" (limit {TOL_PRED:g})  {'pass' if ok2 else 'FAIL'}")
    print(f"  lambdas where the predictions differ by more than the limit: {', '.join(bad) if bad else 'none'}")
    ok3 = not null_bad
    print(f"  weight on the {Vnull.shape[1]} null directions <= {tol_null:.1e} |W| at every lambda"
          f"  {'pass' if ok3 else 'FAIL at ' + ', '.join(null_bad)}")
    return ok1 and ok2 and ok3


def main():
    fails = [p for p in sys.argv[1:] if not check(p)]
    print(f"ridge numerics: {len(sys.argv) - 1 - len(fails)} of {len(sys.argv) - 1} pass"
          + (f"; FAIL: {', '.join(fails)}" if fails else ""))
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
