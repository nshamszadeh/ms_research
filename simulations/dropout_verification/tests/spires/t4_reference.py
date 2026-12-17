"""T4 (simulation_plan.md, Phase 0), reference side: recompute a dumped
FLIF_GL_LINEAR run from eq:linfor (neuron_dropout_FOR.tex) with numpy, and
compare with SPIRES.

    x_n = dt^a (A x_{n-1} + B u_n + beta) - sum_{k=1}^{L} c_k x_{n-k}
    A = -Id/tau_m + W diag(gain),  B = input_strength * W_in,
    beta = (V_rest/tau_m + b) 1 + W offset

with dt = 1. The GL coefficients are computed here from alpha
(c_0 = 1, c_k = c_{k-1} (1 - (alpha+1)/k)), not read from SPIRES.

Start-up convention (plan Section 5.1, chosen 2026-12-15 for the FPGA): zero
history before the run, x_m = 0 for m <= 0, including x_0. With V_rest = 0
this is what SPIRES computes. T4d (V_rest = 0.2) shows how SPIRES differs from
it otherwise; that case is reported, not judged.

Faults (T4c): after step fault_step the failed neurons' rows and columns of W
are zeroed, their state is 0, and they transmit 0.

Pass: max |V_SPIRES - x| <= 1e-10 * max |x| over all steps and neurons.

Usage: python3 t4_reference.py <file.bin> ...   (files from t4_linear_dump)
Run with the venv that has numpy: /home/spacebar/venv/bin/python3
"""
import sys

import numpy as np

TOL = 1e-10


def load(path):
    d = np.fromfile(path, dtype="<f8")
    h = d[:16]
    n, nin, L, steps = (int(v) for v in h[:4])
    alpha, tau, vrest, bias, ins = h[4:9]
    fault_step, n_failed, rho = int(h[9]), int(h[10]), h[11]
    p = 16
    def take(count, shape=None):
        nonlocal p
        a = d[p:p + count]
        p += count
        return a.reshape(shape) if shape else a
    failed = take(n_failed).astype(int)
    W = take(n * n, (n, n))
    Win = take(n * nin, (n, nin))
    gain = take(n)
    offset = take(n)
    U = take(steps * nin, (steps, nin))
    V = take(steps * n, (steps, n))
    assert p == d.size, f"{path}: {d.size - p} trailing values"
    return dict(n=n, L=L, steps=steps, alpha=alpha, tau=tau, vrest=vrest, bias=bias,
                ins=ins, fault_step=fault_step, failed=failed, rho=rho, W=W, Win=Win,
                gain=gain, offset=offset, U=U, V=V)


def gl_coeffs(alpha, L):
    c = np.empty(L + 1)
    c[0] = 1.0
    for k in range(1, L + 1):
        c[k] = c[k - 1] * (1.0 - (alpha + 1.0) / k)
    return c


def reference(r):
    n, L, steps, tau = r["n"], r["L"], r["steps"], r["tau"]
    c = gl_coeffs(r["alpha"], L)
    alive = np.ones(n, dtype=bool)

    def matrices(W):
        A = -np.eye(n) / tau + W * r["gain"][None, :]       # W diag(gain)
        beta = (r["vrest"] / tau + r["bias"]) + W @ r["offset"]
        return A, beta

    W = r["W"].copy()
    A, beta = matrices(W)
    B = r["ins"] * r["Win"]
    X = np.zeros((steps + 1, n))     # X[0] = x_0 = 0 (zero pre-history)
    for t in range(1, steps + 1):
        if r["fault_step"] and t == r["fault_step"] + 1:
            alive[r["failed"]] = False
            W[~alive, :] = 0.0
            W[:, ~alive] = 0.0
            A, beta = matrices(W)
            # From here on their state is 0 (set below) and they transmit 0
            # because their columns are 0. Their own past stays in X: the
            # history sum is per neuron, so it never reaches the survivors.
        lo = max(0, t - L)
        hist = c[t - lo:0:-1] @ X[lo:t]   # sum_{k=1}^{min(t,L)} c_k x_{t-k}
        x = A @ X[t - 1] + B @ r["U"][t - 1] + beta - hist
        x[~alive] = 0.0
        X[t] = x
    return X[1:], c


def g_dc(c, tau):
    return 1.0 / (1.0 / tau + c.sum())


def main(paths):
    failures = 0
    for path in paths:
        r = load(path)
        X, c = reference(r)
        name = path.rsplit("/", 1)[-1][:-4]
        diff = np.abs(r["V"] - X)
        scale = np.abs(X).max()
        rel = diff.max() / scale
        gd = g_dc(c, r["tau"])
        Wt = r["W"] * r["gain"][None, :]
        lam = np.abs(np.linalg.eigvals(Wt)).max()
        info = (f"N={r['n']} L={r['L']} alpha={r['alpha']:.1f} V_rest={r['vrest']:.1f}"
                f" rho(W diag g)*G_DC={lam * gd:.3f} max|x|={scale:.3f}")
        if r["vrest"] != 0.0:
            # Reported only: SPIRES starts from x_0 = V_rest in the leak and
            # excludes it from the history; the reference uses x_0 = 0.
            first = diff[0].max() / scale
            last = diff[-1].max() / scale
            k = np.argmax(diff.max(axis=1) / scale < TOL) if (diff.max(axis=1) / scale < TOL).any() else -1
            print(f"{name}: REPORT {info}; max rel diff {rel:.2e}, at step 1 {first:.2e},"
                  f" at the last step {last:.2e}; first step below {TOL:g}: {k + 1 if k >= 0 else 'never'}")
            continue
        ok = rel <= TOL
        failures += not ok
        extra = ""
        if r["fault_step"]:
            dead = r["V"][r["fault_step"]:, r["failed"]]
            extra = f"; failed neurons read 0 after the fault: {bool((dead == 0).all())}"
            if not (dead == 0).all():
                failures += 1
        print(f"{name}: {'pass' if ok else 'FAIL'} {info}; max rel diff {rel:.2e}{extra}")
    print("T4: all checks passed" if failures == 0 else f"T4: {failures} FAILURE(S)")
    return failures != 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
