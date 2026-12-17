"""LF1 (simulation_plan.md, Phase 1), reference side: compare the survivors'
measured steady-state shift in a FLIF_GL_LINEAR reservoir with

    delta*_L(S) = (A_UU - eps_L Id)^{-1} W_US r_S,   A = -Id/tau_m + W diag(gamma)

(experiment_metrics.tex, "Predicted mean shift", superposition form; dt = 1).
eps_L and G_DC are computed here from alpha; only W, W_in, gamma, r and the
fault order are read from the dump.

Checks per file (one per alpha, L, gain mode; from lf1_mean_shift.c):
  golden   late-window mean V equals Vbar and mean transmitted value equals r
           (both to 1e-10 relative): the operating point is what delta* assumes
  LF1      eps_delta = ||dhat - delta*|| / ||delta*|| <= 1e-8 at each f
  conv     the change between the last two windows is below 1e-10 of ||delta*||,
           so the measured shift is the steady state, not a transient
  dead     failed neurons read 0
Reported, not judged: g0 G_DC, ||delta*_L|| / ||delta*_inf|| (eps_L set to 0),
and how ||delta*|| varies with alpha in each mode.

Usage: python3 lf1_check.py <file.bin> ...
Run with the venv that has numpy: /home/spacebar/venv/bin/python3
"""
import sys

import numpy as np

TOL = 1e-8
TOL_GOLDEN = 1e-10
TOL_CONV = 1e-10


def load(path):
    d = np.fromfile(path, dtype="<f8")
    h = d[:16]
    n, nin, L, steps = (int(v) for v in h[:4])
    nruns = int(h[11])
    p = 16

    def take(count, shape=None):
        nonlocal p
        a = d[p:p + count]
        p += count
        return a.reshape(shape) if shape else a

    r = dict(n=n, L=L, steps=steps, alpha=h[4], tau=h[5], bias=h[6], ins=h[7], rho=h[8],
             g0_c=h[9], gdc_c=h[10], mode="fixed" if h[13] else "matched")
    r["u"] = take(nin)
    r["gamma"], r["r"], r["Vbar"], r["offset"] = take(n), take(n), take(n), take(n)
    r["perm"] = take(n).astype(int)
    r["W"] = take(n * n, (n, n))
    r["Win"] = take(n * nin, (n, nin))
    runs = []
    for _ in range(nruns):
        k = int(take(1)[0])
        hsh = take(1).view("<u8")[0]
        runs.append(dict(k=k, hash=hsh, last=take(n), prev=take(n), out=take(n)))
    assert p == d.size, f"{path}: {d.size - p} trailing values"
    r["runs"] = runs
    return r


def gl_coeffs(alpha, L):
    c = np.empty(L + 1)
    c[0] = 1.0
    for k in range(1, L + 1):
        c[k] = c[k - 1] * (1.0 - (alpha + 1.0) / k)
    return c


def delta_star(W, gamma, r, tau, eps, S, U):
    A = -np.eye(len(gamma)) / tau + W * gamma[None, :]
    M = A[np.ix_(U, U)] - eps * np.eye(len(U))
    return np.linalg.solve(M, W[np.ix_(U, S)] @ r[S])


def check(path):
    d = load(path)
    n, tau = d["n"], d["tau"]
    c = gl_coeffs(d["alpha"], d["L"])
    eps = c.sum()
    G = 1.0 / (1.0 / tau + eps)
    W, gamma, rr = d["W"], d["gamma"], d["r"]
    g0 = np.abs(np.linalg.eigvals(W * gamma[None, :])).max()
    fails = []
    if abs(G / d["gdc_c"] - 1) > 1e-12:
        fails.append(f"G_DC mismatch {G} vs {d['gdc_c']}")

    gold = d["runs"][0]
    e_v = np.abs(gold["last"] - d["Vbar"]).max() / np.abs(d["Vbar"]).max()
    e_r = np.abs(gold["out"] - rr).max() / rr.max()
    if max(e_v, e_r) > TOL_GOLDEN:
        fails.append(f"golden point off: V {e_v:.1e}, r {e_r:.1e}")

    rows = []
    for run in d["runs"][1:]:
        if run["hash"] != gold["hash"]:
            fails.append(f"k={run['k']}: reservoir hash differs")
        S = d["perm"][:run["k"]]
        Umask = np.ones(n, dtype=bool)
        Umask[S] = False
        Uix = np.flatnonzero(Umask)
        dstar = delta_star(W, gamma, rr, tau, eps, S, Uix)
        dinf = delta_star(W, gamma, rr, tau, 0.0, S, Uix)
        dhat = run["last"][Uix] - gold["last"][Uix]
        nd = np.linalg.norm(dstar)
        err = np.linalg.norm(dhat - dstar) / nd
        drift = np.linalg.norm((run["last"] - run["prev"])[Uix]
                               - (gold["last"] - gold["prev"])[Uix]) / nd
        dead = bool((run["last"][S] == 0).all() and (run["out"][S] == 0).all())
        f_act = np.count_nonzero(gamma[S]) / np.count_nonzero(gamma)
        if err > TOL:
            fails.append(f"k={run['k']}: eps_delta {err:.1e}")
        if drift > TOL_CONV:
            fails.append(f"k={run['k']}: not converged, drift {drift:.1e}")
        if not dead:
            fails.append(f"k={run['k']}: failed neurons do not read 0")
        rows.append(dict(k=run["k"], f_act=f_act, err=err, drift=drift, norm=nd,
                         ratio=nd / np.linalg.norm(dinf),
                         rel=nd / np.linalg.norm(gold["last"][Uix])))
    return dict(path=path, mode=d["mode"], L=d["L"], alpha=d["alpha"], eps=eps, G=G,
                gG=g0 * G, g0_diff=abs(g0 / d["g0_c"] - 1), e_v=e_v, e_r=e_r,
                hash=gold["hash"], rows=rows, fails=fails)


def main(paths):
    res = sorted((check(p) for p in paths), key=lambda r: (r["mode"], r["L"], r["alpha"]))
    nfail = 0
    for key in sorted({(r["mode"], r["L"]) for r in res}):
        group = [r for r in res if (r["mode"], r["L"]) == key]
        print(f"\n== mode={key[0]}, L={key[1]} ==")
        print(" alpha  eps_L   G_DC  g0*G_DC golden(V,r)       max eps_delta  max drift"
              "  ||d*||(f=.05,.2,.4)          ||d*_L||/||d*_inf|| (f=.2)  ||d*||/||Vbar_U|| (f=.2)")
        for r in group:
            nfail += bool(r["fails"])
            ks = r["rows"]
            norms_f = " ".join("%.6f" % x["norm"] for x in ks)
            # Only meaningful in fixed mode: the matched W at small alpha is
            # unstable without its truncation leak, so delta*_inf is not a
            # steady state there.
            ratio = f"{ks[1]['ratio']:.4f}" if key[0] == "fixed" else "  n/a "
            print(f"  {r['alpha']:.1f}  {r['eps']:.4f} {r['G']:6.3f}  {r['gG']:.4f}"
                  f"  {r['e_v']:.1e},{r['e_r']:.1e}  {max(x['err'] for x in ks):.1e}"
                  f"        {max(x['drift'] for x in ks):.1e}"
                  f"   {norms_f}"
                  f"   {ratio}                      {ks[1]['rel']:.4f}"
                  f"{'   FAIL: ' + '; '.join(r['fails']) if r['fails'] else ''}")
        if key[0] == "fixed":
            same = len({r["hash"] for r in group}) == 1
            print(f"  same W at every alpha (hash): {same}")
            nfail += not same
        norms = np.array([r["rows"][1]["norm"] for r in group])
        print(f"  ||d*|| at f=0.2 across alpha: min {norms.min():.6f}, max {norms.max():.6f},"
              f" max/min {norms.max() / norms.min():.6f}")
    f_act = {tuple(round(x['f_act'], 4) for x in r['rows']) for r in res}
    print(f"\nf_act at f = 0.05, 0.2, 0.4: {sorted(f_act)}")
    print(f"max |g0(numpy)/g0(LAPACK in C) - 1|: {max(r['g0_diff'] for r in res):.1e}")
    print("LF1: all checks passed" if nfail == 0 else f"LF1: {nfail} FILE(S) FAILED")
    return nfail != 0


if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1:]) else 0)
