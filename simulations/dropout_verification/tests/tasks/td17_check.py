"""Checks of analysis/mean_shift.py (DEBT.md TD17).

  lf1     delta_star() against the measured steady states in LF1 dumps
          (tests/linear_model/lf1_mean_shift.c): the survivors' measured
          shift in a FLIF_GL_LINEAR reservoir. Pass: eps_delta <= 1e-8 at
          every fault level of every dump (LF1's own criterion). This judges
          the solve, the indexing and eps_L at alpha < 1.
  linear  mean_shift.predict() on mg_run output of a FLIF_GL_LINEAR reservoir
          at alpha = 1, --golden test, every seed and fault level given.
          Pass, per seed and level: the survivors' measured mean-V shift
          within 1% of delta (state) and the measured mean output shift
          within 1% of dy (output). The 1% is fixed in advance: the linear
          FOR is exact here, so the only difference is the finite test
          window's edge effect (memory of tens of steps over 5000).
  report  other prediction files are printed, not judged.

Usage: python3 td17_check.py --lf1 dump.bin ... --linear pred.json ... --report pred.json ...
"""
import argparse
import json
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "analysis"))
sys.path.insert(0, os.path.join(HERE, "..", "linear_model"))
import mean_shift  # noqa: E402
import lf1_check  # noqa: E402

TOL_LF1 = 1e-8
TOL_LIN = 1e-2


def check_lf1(path):
    d = lf1_check.load(path)
    eps = mean_shift.gl_coeffs(d["alpha"], d["L"]).sum()
    gold = d["runs"][0]
    worst = 0.0
    for run in d["runs"][1:]:
        S = d["perm"][:run["k"]]
        U = np.setdiff1d(np.arange(d["n"]), S)
        dstar = mean_shift.delta_star(d["W"], d["gamma"], d["r"], d["tau"], eps, S, U)
        dhat = run["last"][U] - gold["last"][U]
        worst = max(worst, np.linalg.norm(dhat - dstar) / np.linalg.norm(dstar))
    ok = worst <= TOL_LF1
    print(f"lf1 {os.path.basename(path)}: alpha {d['alpha']:.1f}, L {d['L']}, {d['mode']},"
          f" {len(d['runs']) - 1} levels: max eps_delta {worst:.1e}  {'pass' if ok else 'FAIL'}")
    return ok


def line(p, lv):
    s = lv["state_rel_err"]
    fmt = lambda x: "  n/a " if x is None else f"{x:.1e}"
    return (f"f={lv['f']:.2f}: m {lv['m']['corrected']:.4f} (free {lv['m']['free']:.4f},"
            f" as written {lv['m']['as_written']:.4f}), measured {lv['m_meas']:.4f};"
            f" output rel err corrected {fmt(lv['dy_rel_err']['corrected'])},"
            f" free {fmt(lv['dy_rel_err']['free'])}; state rel err corrected {fmt(s['corrected'])}"
            f" (active {fmt(s['corrected_active'])}, silent {fmt(s['corrected_silent'])}),"
            f" free {fmt(s['free'])} (active {fmt(s['free_active'])})")


def check_linear(path):
    p = json.load(open(path))
    ok_all = True
    for lv in p["levels"]:
        es = lv["state_rel_err"]["free"]
        eo = lv["dy_rel_err"]["free"]
        ok = es is not None and eo is not None and es <= TOL_LIN and eo <= TOL_LIN
        ok_all &= ok
        print(f"linear seed {p['seed']} alpha {p['reservoir']['alpha']}, f={lv['f']:.2f}:"
              f" state rel err {es:.1e}, output rel err {eo:.1e}"
              f" (dy {lv['dy']['free']:+.4e}, measured {lv['dy_meas']:+.4e})  {'pass' if ok else 'FAIL'}")
    return ok_all


def report(path):
    p = json.load(open(path))
    print(f"report {os.path.basename(path)}: seed {p['seed']}, alpha {p['reservoir']['alpha']},"
          f" neuron {p['reservoir']['neuron']}, golden {p['golden']}; fired {p['n_fired']};"
          f" post-reset factor 1 - G_DC kbar gamma: median over fired {p['post_reset_factor']['median_active']},"
          f" range {p['post_reset_factor']['min']:.3f}..{p['post_reset_factor']['max']:.3f};"
          f" silent |Vbar - mean V| max {p['silent_Vbar_minus_meanV_max']}")
    for lv in p["levels"]:
        print("   " + line(p, lv))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--lf1", nargs="*", default=[])
    ap.add_argument("--linear", nargs="*", default=[])
    ap.add_argument("--report", nargs="*", default=[])
    a = ap.parse_args(argv)
    fails = sum(not check_lf1(f) for f in a.lf1) + sum(not check_linear(f) for f in a.linear)
    for f in a.report:
        report(f)
    if not a.lf1 or not a.linear:
        print("TD17 checks: lf1 and linear inputs are both required")
        return 1
    print("TD17 checks: all judged checks passed" if fails == 0 else f"TD17 checks: {fails} FAILED")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
