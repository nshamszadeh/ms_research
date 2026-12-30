#!/usr/bin/env python3
"""Summary of mg_memcheck runs (memory check at alpha = 1; exploration, not
calibration; technical_documents/fault_theoretical_analysis/
memory_check_note.md).

Usage: memcheck_summary.py [--json OUT] RUN.json [RUN.json ...]

Groups the runs by config file (one point each), and per point and per seed
reports, over active neurons (spiked at least once in the training window):
the number active; the mean rate; the twin's mean rate; and the median and
quartiles of carried_share, mean_age, r2_twin, hit_frac and extra_frac.
Readouts: each seed's own minimum validation NRMSE for "V", "twin" and
"drive", and the pooled value over the point's seeds, pooled exactly as
Stage 1's objective (op1_lib.pooled_objective: sqrt of the minimum over
lambda of the mean over seeds of the squared NRMSE). Validation NRMSE only;
mg_memcheck never computes test NRMSE.

Nothing is judged: no pass or fail.
"""
import argparse
import json
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import op1_lib  # noqa: E402

MEASURES = ("carried_share", "mean_age", "r2_twin", "hit_frac", "extra_frac")
READOUTS = ("V", "twin", "drive")


def _vals(x):
    return np.array([math.nan if v is None else float(v) for v in x])


def seed_row(run):
    """Per-seed summary of one mg_memcheck JSON (dict)."""
    m = run["memcheck"]
    rate = _vals(m["rate"])
    act = rate > 0
    row = {"seed": int(run["seed"]), "n_neurons": int(rate.size), "n_active": int(act.sum()),
           "mean_rate": float(rate.mean()), "twin_mean_rate": float(_vals(m["twin_rate"]).mean()),
           "reconstruction": m["reconstruction"]}
    for k in MEASURES:
        v = _vals(m[k])[act]
        v = v[np.isfinite(v)]
        row[k] = ({"q1": float(np.percentile(v, 25)), "median": float(np.median(v)),
                   "q3": float(np.percentile(v, 75)), "n": int(v.size)} if v.size else None)
    for r in READOUTS:
        row[f"val_{r}_own_min"] = float(min(float(p[1]) for p in m["readouts"][r]))
    return row


def pooled(runs, name):
    """Pooled validation NRMSE of readout `name` over the runs (one point)."""
    wrapped = [{"seed": r["seed"],
                "readout": {"lambda_mode": "auto", "validation": r["memcheck"]["readouts"][name]}}
               for r in runs]
    p = op1_lib.pooled_objective(wrapped)
    return {"value": p["value"], "lambda": p["lambda"], "lambda_at_grid_edge": p["lambda_at_grid_edge"],
            "per_seed": p["per_seed"]}


def summarize(runs):
    pts = {}
    for r in runs:
        if r.get("kind") != "memcheck":
            raise ValueError(f"not an mg_memcheck JSON: {r.get('config_file')}")
        pts.setdefault(r["config_file"], []).append(r)
    out = []
    for cfg, rs in pts.items():
        rs = sorted(rs, key=lambda r: r["seed"])
        res = rs[0]["reservoir"]
        pt = {"config_file": cfg,
              "knobs": {k: res[k] for k in ("spectral_radius", "input_strength", "bias")},
              "seeds": [seed_row(r) for r in rs],
              "pooled": {n: pooled(rs, n) for n in READOUTS}}
        v = pt["pooled"]["V"]["value"]
        pt["pooled_ratio_twin_over_V"] = pt["pooled"]["twin"]["value"] / v
        pt["pooled_ratio_drive_over_V"] = pt["pooled"]["drive"]["value"] / v
        out.append(pt)
    out.sort(key=lambda p: p["knobs"]["input_strength"])
    return out


def _q(d):
    return "-" if d is None else f"{d['median']:.3g} [{d['q1']:.3g}, {d['q3']:.3g}]"


def print_table(pts):
    for p in pts:
        k = p["knobs"]
        print(f"\n{p['config_file']}  (spectral_radius {k['spectral_radius']:g}, "
              f"input_strength {k['input_strength']:g}, bias {k['bias']:g})")
        print("  seed  active  rate   twin rate  carried share        mean age             "
              "R2 twin              hit frac             extra frac           val V   val twin  val drive")
        for s in p["seeds"]:
            print(f"  {s['seed']:<5} {s['n_active']:>6}  {s['mean_rate']:.3f}  {s['twin_mean_rate']:.3f}"
                  f"      {_q(s['carried_share']):<20} {_q(s['mean_age']):<20} {_q(s['r2_twin']):<20}"
                  f" {_q(s['hit_frac']):<20} {_q(s['extra_frac']):<20}"
                  f" {s['val_V_own_min']:.4f}  {s['val_twin_own_min']:.4f}  {s['val_drive_own_min']:.4f}")
            rc = s["reconstruction"]
            if rc["max_abs_diff_V"] != 0 or rc["spike_mismatches"] != 0:
                print(f"        WARNING: reconstruction max diff {rc['max_abs_diff_V']}, "
                      f"spike mismatches {rc['spike_mismatches']}")
        pl = p["pooled"]
        print(f"  pooled validation NRMSE: V {pl['V']['value']:.4f}, twin {pl['twin']['value']:.4f} "
              f"(x{p['pooled_ratio_twin_over_V']:.3f}), drive {pl['drive']['value']:.4f} "
              f"(x{p['pooled_ratio_drive_over_V']:.3f})")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--json", help="write the summary here")
    ap.add_argument("runs", nargs="+")
    a = ap.parse_args(argv)
    runs = [json.load(open(p)) for p in a.runs]
    pts = summarize(runs)
    print_table(pts)
    if a.json:
        with open(a.json, "w") as f:
            json.dump({"kind": "memcheck_summary", "points": pts}, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
