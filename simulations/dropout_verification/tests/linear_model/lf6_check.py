"""LF6 and LF9 (simulation_plan.md, Phase 1): summary and the "random" matrices.

Reads the per-case lines of lf6_lf9_gain.c (SPIRES-style matrices), runs the
same protocol on dense i.i.d. Gaussian matrices (W_ij ~ N(0, 1/N)) in numpy,
and cross-checks C's LAPACK values for seed 1 from the dumps.

LF6  |g(S) / (g0 sqrt(1 - f_act)) - 1| <= 0.05 at N = 1000, for every seed,
     f in {0.1, 0.2, 0.4}, both gamma kinds and both matrix kinds.
     N = 400 is reported, not judged. Judged per seed only (user's decision,
     2026-12-17); seed means are not used.
LF9  after scaling the survivors by c = g0 / g(S): |g_c / g0 - 1| <= 1e-10.
     SPIRES-style: A5 in SPIRES, W read back (and A5 gave c * W_S bitwise).
     Gaussian: numpy only (there is no call to load an arbitrary W into SPIRES).
gamma kinds as in lf6_lf9_gain.c: homog (0.15) and het (active w.p. 0.75,
U[0.05, 0.3], else 0). Fault order: nested sets from one permutation per seed.

Usage: python3 lf6_check.py <dumpdir> <lines.txt> ...
Run with the venv that has numpy: /home/spacebar/venv/bin/python3
"""
import sys

import numpy as np

FRAC = (0.1, 0.2, 0.4)
TOL6, TOL9 = 0.05, 1e-10


def rho(M):
    return np.abs(np.linalg.eigvals(M)).max()


def gaussian_cases(n, seeds=range(1, 11)):
    rows = []
    for seed in seeds:
        rng = np.random.default_rng(10_000 + seed)
        W0 = rng.standard_normal((n, n)) / np.sqrt(n)
        gams = {"homog": np.full(n, 0.15),
                "het": np.where(rng.random(n) < 0.75, rng.uniform(0.05, 0.3, n), 0.0)}
        perm = rng.permutation(n)
        for gname, gamma in gams.items():
            g0 = rho(W0 * gamma[None, :])
            for f in FRAC:
                k = round(f * n)
                S = perm[:k]
                WS = W0.copy()
                WS[S, :] = 0.0
                WS[:, S] = 0.0
                gS = rho(WS * gamma[None, :])
                f_act = np.count_nonzero(gamma[S]) / np.count_nonzero(gamma)
                pred = g0 * np.sqrt(1 - f_act)
                c = g0 / gS
                gc = rho((c * WS) * gamma[None, :])
                rows.append(dict(matrix="gauss", N=n, seed=seed, gamma=gname, f=f, k=k,
                                 f_act=f_act, g0=g0, gS=gS, pred=pred, lf6=gS / pred - 1,
                                 c=c, gc=gc, lf9=abs(gc / g0 - 1), bitwise=1))
    return rows


def read_lines(paths):
    rows = []
    keys = "matrix N seed gamma f k f_act g0 gS pred lf6 c gc lf9 bitwise".split()
    for p in paths:
        for line in open(p):
            if line.startswith("#") or not line.strip():
                continue
            v = line.split()
            d = dict(zip(keys, v))
            for key in ("N", "seed", "k", "bitwise"):
                d[key] = int(d[key])
            for key in ("f", "f_act", "g0", "gS", "pred", "lf6", "c", "gc", "lf9"):
                d[key] = float(d[key])
            rows.append(d)
    return rows


def cross_check(dumpdir, rows):
    """Recompute seed 1, het, from the dumped W0 with numpy eigvals."""
    worst = 0.0
    for n in sorted({r["N"] for r in rows if r["matrix"] == "spires"}):
        d = np.fromfile(f"{dumpdir}/lf6_dump_N{n}.bin", dtype="<f8")
        W0 = d[:n * n].reshape(n, n)
        gamma = d[n * n:n * n + n]
        perm = d[n * n + n:].astype(int)
        g0 = rho(W0 * gamma[None, :])
        for r in rows:
            if (r["matrix"], r["N"], r["seed"], r["gamma"]) != ("spires", n, 1, "het"):
                continue
            WS = W0.copy()
            S = perm[:r["k"]]
            WS[S, :] = 0.0
            WS[:, S] = 0.0
            gS = rho(WS * gamma[None, :])
            worst = max(worst, abs(g0 / r["g0"] - 1), abs(gS / r["gS"] - 1))
    return worst


def main(dumpdir, paths):
    rows = read_lines(paths)
    for n in sorted({r["N"] for r in rows}):
        rows += gaussian_cases(n)
    fails = 0
    nbad_cases = njudged = 0
    print("LF6: rel. error of g(S) vs g0 sqrt(1 - f_act), per seed; criterion |err| <= 5% for"
          " every seed at N = 1000")
    print(" matrix     N  gamma  f    f_act range       err range (min..max)   seeds>5%  judged")
    for m in ("spires", "gauss"):
        for n in sorted({r["N"] for r in rows}):
            for g in ("homog", "het"):
                for f in FRAC:
                    sel = [r for r in rows if (r["matrix"], r["N"], r["gamma"], r["f"]) == (m, n, g, f)]
                    errs = np.array([r["lf6"] for r in sel])
                    fa = [r["f_act"] for r in sel]
                    over = [r["seed"] for r in sel if abs(r["lf6"]) > TOL6]
                    judged = n == 1000
                    bad = judged and bool(over)
                    fails += bad
                    if judged:
                        nbad_cases += len(over)
                        njudged += len(sel)
                    print(f" {m:7s} {n:5d}  {g:5s}  {f:.1f}  {min(fa):.4f}..{max(fa):.4f}"
                          f"   {errs.min():+.4f}..{errs.max():+.4f}       {len(over):2d}/{len(sel)}"
                          f"    {'FAIL' if bad else ('pass' if judged else 'report')}"
                          f"{'  seeds over: ' + ','.join(map(str, over)) if over else ''}")
    print(f"LF6 at N = 1000: {nbad_cases} of {njudged} cases above 5%, in {fails} of 12 groups"
          " (cases within one seed share W and nested sets, so they are not independent)")
    print("Per-case values: the lf6_N*.txt files (SPIRES); Gaussian values are recomputed here.")
    lf9 = max(r["lf9"] for r in rows)
    lf9_sp = max(r["lf9"] for r in rows if r["matrix"] == "spires")
    bit = all(r["bitwise"] for r in rows)
    cs = np.array([r["c"] for r in rows])
    print(f"\nLF9: max |g_c/g0 - 1| = {lf9:.1e} (SPIRES A5: {lf9_sp:.1e}); A5 gave c*W_S bitwise: {bit};"
          f" c ranges {cs.min():.4f}..{cs.max():.4f}")
    fails += lf9 > TOL9 or not bit
    xc = cross_check(dumpdir, rows)
    print(f"cross-check, seed 1 het: max |numpy/LAPACK-in-C - 1| for g0 and g(S) = {xc:.1e}")
    fails += xc > 1e-12
    print("LF6/LF9: all checks passed" if fails == 0 else f"LF6/LF9: {fails} FAILURE(S)")
    return fails != 0


if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1], sys.argv[2:]) else 0)
