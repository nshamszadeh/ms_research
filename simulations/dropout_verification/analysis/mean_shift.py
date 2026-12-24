"""Predicted mean shift delta*_L(S), its output-level effect m(S), and the
score M(alpha) (experiment_metrics.tex, "Predicted mean shift (H2)"; DEBT.md
TD17). Numerics only; the theory is neuron_dropout_FOR.tex.

For one (config, seed), from mg_run's JSON and W dump (and, for spiking
reservoirs, mg_op2's JSON of the same config and seed), at each fault level
k > 0 of the run, with S = the first k of the run's dropped order and U the
survivors:

  free potential (eq:dstar, superposition form; dt = 1):
      delta = (A_UU - eps_L Id)^{-1} W_US r_S,   A = -Id/tau_m + W diag(gamma)
  readout state (post-reset V; theory Sec. "Theory versus implementation",
  "Readout state is the post-reset V"): mean V_j = Vbar_j - G_DC kbar_j r_j,
  so with kbar fixed and the rate change gamma_j delta_j,
      dV_i = (1 - G_DC kbar_i gamma_i) delta_i,
      kbar_j = (Vbar_j - mean V_j) / (G_DC r_j)     (from the golden window)
  output (metrics doc "Output-level shift"; a removed neuron reads 0, so the
  readout loses w_j times its golden mean V):
      dy = w_U . dV_U - w_S . mean V_S,     m = |dy| / sigma_y
  sigma_y: the std of the test target, the NRMSE denominator.

Also reported, not used for M: the same without the post-reset correction
("free": dV = delta), and the metrics document as written ("as_written":
w_U . delta - w_S . Vbar_S, which uses the free-potential mean for the direct
channel).

Operating point:
  flif_gl: r, gamma, Vbar, G_DC, eps_L from mg_op2 (the training window).
  flif_gl_linear: the neuron transmits gain V + offset with the harness's
  defaults gain 1, offset 0, so gamma = 1, r = Vbar = mean V of the golden
  window, kbar = 0; G_DC and eps_L from alpha and L.

Provisional choices (Claude, 2026-12-18; DEBT.md TD17), for the user:
  - kbar for a neuron that never fired in the golden window (r = 0):
    V_th - V_reset, the smallest possible reset.
  - gamma as mg_op2 reports it (slope(h)/G_DC for flagged neurons too; TD9),
    including silent neurons with gamma > 0 (TD1).
  - The direct channel and kbar use the training window's mean V (--golden
    train, the default and the one for the pre-registration); --golden test
    uses the f = 0 test window instead (for the linear check, where it
    removes the train-test window difference).
  - sigma_y = std of the test target.
  - M(alpha) is reported at every fault fraction; f_ref is the user's call.

Measured, for comparison (not part of the prediction): dy_meas =
mean prediction at f minus at f = 0 over the test window, and each
survivor's mean V at f minus at f = 0.

Usage:
  python3 mean_shift.py predict run.json W.bin [op2.json] [--golden train|test] -o out.json
  python3 mean_shift.py score pred.json ...     (M(alpha) over seeds of one config)
Run with /home/spacebar/venv/bin/python3 (numpy).
"""
import argparse
import json
import sys

import numpy as np


def gl_coeffs(alpha, L):
    """c_k = (-1)^k binom(alpha, k), k = 0..L (theory eq:glflif)."""
    c = np.empty(L + 1)
    c[0] = 1.0
    for k in range(1, L + 1):
        c[k] = c[k - 1] * (k - 1 - alpha) / k
    return c


def delta_star(W, gamma, r, tau, eps, S, U):
    """Survivors' free-potential shift, eq:dstar for a set (dt = 1)."""
    A = -np.eye(len(gamma)) / tau + W * gamma[None, :]
    M = A[np.ix_(U, U)] - eps * np.eye(len(U))
    return np.linalg.solve(M, W[np.ix_(U, S)] @ r[S])


class InputError(Exception):
    pass


def _need(cond, msg):
    if not cond:
        raise InputError(msg)


def operating_point(run, op2, mV0):
    """Returns dict(gamma, r, Vbar, kbar, G, eps, source) for the run's reservoir."""
    res = run["reservoir"]
    N, tau, alpha, L = res["N"], res["tau_m"], res["alpha"], res["L"]
    _need(res["dt"] == 1 and res["V_rest"] == 0, "needs dt = 1 and V_rest = 0")
    c = gl_coeffs(alpha, L)
    eps = c.sum()
    G = 1.0 / (1.0 / tau + eps)
    if res["neuron"] == "flif_gl_linear":
        _need(op2 is None, "an mg_op2 file was given for a linear reservoir")
        r = mV0.copy()
        return dict(gamma=np.ones(N), r=r, Vbar=r.copy(), kbar=np.zeros(N), G=G, eps=eps,
                    source="linear: gamma = 1, r = Vbar = golden mean V")
    _need(res["neuron"] == "flif_gl", f"unsupported neuron {res['neuron']}")
    _need(op2 is not None, "a spiking reservoir needs its mg_op2 file")
    for key in ("seed", "reservoir", "reservoir_hash", "mg", "lengths"):
        _need(op2[key] == run[key], f"mg_op2 and mg_run differ in {key}")
    ln = run["lengths"]
    _need(op2["op2"]["window"] == [ln["washout"], ln["washout"] + ln["train"]],
          "mg_op2's window is not mg_run's training window")
    d = op2["op2"]
    _need(abs(d["G_DC"] / G - 1) < 1e-12 and abs(d["eps_L"] - eps) < 1e-12,
          f"G_DC/eps_L convention differs: op2 {d['G_DC']}, {d['eps_L']}; here {G}, {eps}")
    r, gamma, Vbar = (np.array(d[k], dtype=float) for k in ("rate", "gamma", "Vbar"))
    kbar = np.full(N, res["V_th"] - res["V_reset"])
    fired = r > 0
    kbar[fired] = (Vbar[fired] - mV0[fired]) / (G * r[fired])
    return dict(gamma=gamma, r=r, Vbar=Vbar, kbar=kbar, G=G, eps=eps,
                source="mg_op2 (training window)")


def predict(run, W, op2=None, golden="train"):
    res = run["readout"]
    _need(not res["input_feature"], "readout_input runs are not supported")
    N = run["reservoir"]["N"]
    _need(W.shape == (N, N), "W has the wrong size")
    w, b = np.array(res["w"]), res["bias"]
    results = run["results"]
    _need(results[0]["k"] == 0, "the run's first fault level must be f = 0")
    mVtest0 = np.array(results[0]["mean_V"])
    mV0 = np.array(run["mean_V_train"]) if golden == "train" else mVtest0
    sig = run["y_test"]["std"]
    # The readout is affine in the state, so the mean prediction is w . mean V + b.
    aff = abs(results[0]["mean_pred"] - (w @ mVtest0 + b)) / sig
    _need(aff < 1e-9, f"mean prediction is not w . mean V + b ({aff:.1e} sigma_y)")
    op = operating_point(run, op2, mV0)
    order = np.array(run["dropped_order"], dtype=int)
    fired = op["r"] > 0
    factor = 1.0 - op["G"] * op["kbar"] * op["gamma"]
    levels = []
    for lev in results[1:]:
        k = lev["k"]
        S = order[:k]
        Umask = np.ones(N, dtype=bool)
        Umask[S] = False
        U = np.flatnonzero(Umask)
        mVf = np.array(lev["mean_V"])
        _need(np.all(mVf[S] == 0.0), f"k={k}: removed neurons do not read 0")
        delta = delta_star(W, op["gamma"], op["r"], run["reservoir"]["tau_m"], op["eps"], S, U)
        dV = factor[U] * delta
        direct = w[S] @ mV0[S]
        dy = {"corrected": w[U] @ dV - direct,
              "free": w[U] @ delta - direct,
              "as_written": w[U] @ delta - w[S] @ op["Vbar"][S]}
        dV_meas = (mVf - mVtest0)[U]
        dy_meas = lev["mean_pred"] - results[0]["mean_pred"]

        def rel(meas, pred):
            n = np.linalg.norm(pred)
            return float(np.linalg.norm(meas - pred) / n) if n > 0 else None

        act = fired[U]
        levels.append(dict(
            f=lev["f"], k=k,
            m={v: abs(x) / sig for v, x in dy.items()},
            dy=dy, dy_meas=dy_meas, m_meas=abs(dy_meas) / sig,
            dy_rel_err={v: abs(dy_meas - x) / abs(x) if x else None for v, x in dy.items()},
            direct_channel=-direct, propagated_corrected=float(w[U] @ dV),
            state_rel_err={"corrected": rel(dV_meas, dV), "free": rel(dV_meas, delta),
                           "corrected_active": rel(dV_meas[act], dV[act]),
                           "free_active": rel(dV_meas[act], delta[act]),
                           "corrected_silent": rel(dV_meas[~act], dV[~act]),
                           "free_silent": rel(dV_meas[~act], delta[~act])},
            norm_delta=float(np.linalg.norm(delta)), norm_dV=float(np.linalg.norm(dV)),
            norm_dV_meas=float(np.linalg.norm(dV_meas)),
            n_survivors_active=int(act.sum())))
    silent = ~fired
    return dict(
        kind="mean_shift_prediction", seed=run["seed"], config_file=run["config_file"],
        reservoir=run["reservoir"], reservoir_hash=run["reservoir_hash"],
        mg=run["mg"], lengths=run["lengths"], golden=golden, operating_point=op["source"],
        G_DC=op["G"], eps_L=op["eps"], sigma_y=sig, affine_check=aff,
        n_fired=int(fired.sum()),
        post_reset_factor={"median_active": float(np.median(factor[fired])) if fired.any() else None,
                           "min": float(factor.min()), "max": float(factor.max())},
        silent_Vbar_minus_meanV_max=float(np.abs(op["Vbar"][silent] - mV0[silent]).max())
        if silent.any() and op2 is not None else None,
        levels=levels)


def score(preds):
    """M(alpha) at each fault fraction: the seed mean of m (metrics doc)."""
    base = preds[0]
    for p in preds:
        _need(p["reservoir"] == base["reservoir"] and p["mg"] == base["mg"]
              and p["lengths"] == base["lengths"] and p["golden"] == base["golden"],
              "the prediction files are not all of one config")
    seeds = [p["seed"] for p in preds]
    _need(len(set(seeds)) == len(seeds), "repeated seeds")
    fs = [lv["f"] for lv in base["levels"]]
    for p in preds:
        _need([lv["f"] for lv in p["levels"]] == fs, "fault levels differ between seeds")
    out = []
    for i, f in enumerate(fs):
        row = {"f": f}
        for v in ("corrected", "free", "as_written"):
            row["M_" + v] = float(np.mean([p["levels"][i]["m"][v] for p in preds]))
        row["M_meas"] = float(np.mean([p["levels"][i]["m_meas"] for p in preds]))
        out.append(row)
    return dict(alpha=base["reservoir"]["alpha"], seeds=sorted(seeds), golden=base["golden"], M=out)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    p1 = sub.add_parser("predict")
    p1.add_argument("run")
    p1.add_argument("W")
    p1.add_argument("op2", nargs="?")
    p1.add_argument("--golden", choices=("train", "test"), default="train")
    p1.add_argument("-o", "--out", required=True)
    p2 = sub.add_parser("score")
    p2.add_argument("preds", nargs="+")
    a = ap.parse_args(argv)
    try:
        if a.cmd == "predict":
            run = json.load(open(a.run))
            N = run["reservoir"]["N"]
            W = np.fromfile(a.W, dtype="<f8")
            _need(W.size == N * N, f"{a.W}: {W.size} values, expected {N * N}")
            op2 = json.load(open(a.op2)) if a.op2 else None
            out = predict(run, W.reshape(N, N), op2, a.golden)
            json.dump(out, open(a.out, "w"), indent=1)
            for lv in out["levels"]:
                print(f"f={lv['f']:.2f} m={lv['m']['corrected']:.4g} (free {lv['m']['free']:.4g},"
                      f" as written {lv['m']['as_written']:.4g}; measured {lv['m_meas']:.4g})")
        else:
            out = score([json.load(open(p)) for p in a.preds])
            print(json.dumps(out, indent=1))
    except InputError as e:
        print(f"mean_shift.py: {e}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
