"""OP1 mapping probe (DEBT TD20): the highest g0*G_DC reachable with the
activity rule met, per alpha. Characterization before calibration; it saves no
calibrated config.

Grid, in alpha = 1 units, each value multiplied by G_DC(1)/G_DC(alpha) (plan
§5.2, step 1, DC normalization): spectral_radius x input_strength x bias.

  Stage A  mg_run (fault_fracs = 0, lambda = 1e-2) at every grid point, seed 1:
           activity (fraction of neurons at 0.02-0.15 spikes per step).
  Stage B  for each (spectral_radius, input_strength), the bias with the most
           neurons in band; if that is >= --cand (default 0.65), mg_op2 there
           for g0*G_DC.
  Stage C  the --top points with >= 70% in band and the highest g0*G_DC:
           mg_run and mg_op2 on --extra-seeds, to see the seed spread.
           Judged per seed: a point "meets the activity rule" on a seed only
           if that seed has >= 70% in band.

Resumable: a run whose JSON exists is not repeated.
Usage: op1_probe.py --alpha 1.0 0.3 --out DIR [--jobs 6] [--sr ...] [--inp ...] [--bias ...]
  (--sr/--inp/--bias replace the default grids below; alpha-1 units)
"""
import argparse
import itertools
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.join(HERE, "..", "build")
BAND_RULE = 0.70
L, TAU = 1024, 10.0

SR = [0.6, 0.75, 0.9, 1.0, 1.1, 1.25]
INP = [0.3, 0.6, 1.0]
BIAS = [0.05, 0.08, 0.11, 0.14]


def gdc(alpha):
    c = np.empty(L + 1)
    c[0] = 1.0
    for k in range(1, L + 1):
        c[k] = c[k - 1] * (k - 1 - alpha) / k
    return 1.0 / (1.0 / TAU + c.sum())


def name(alpha, sr, inp, b):
    return f"a{alpha:g}_sr{sr:g}_in{inp:g}_b{b:g}"


def write_cfg(out, alpha, sr, inp, b):
    s = gdc(1.0) / gdc(alpha)
    p = os.path.join(out, name(alpha, sr, inp, b) + ".cfg")
    with open(p, "w") as f:
        f.write(f"# op1_probe: alpha-1 values sr {sr}, input {inp}, bias {b}, times {s:.10g}\n")
        f.write(f"alpha = {alpha:.10g}\nbias = {b * s:.10g}\ninput_strength = {inp * s:.10g}\n"
                f"spectral_radius = {sr * s:.10g}\nfault_fracs = 0\nlambda = 1e-2\n")
    return p


def run(cmd, out_json):
    if os.path.exists(out_json):
        return
    env = dict(os.environ, OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1")
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"failed: {' '.join(cmd)}\n{r.stderr}")


def mg_run(cfg, seed):
    j = cfg[:-4] + f"_s{seed}_run.json"
    run([os.path.join(BUILD, "mg_run"), cfg, str(seed), j], j)
    return j


def mg_op2(cfg, seed):
    j = cfg[:-4] + f"_s{seed}_op2.json"
    run([os.path.join(BUILD, "mg_op2"), cfg, str(seed), j], j)
    return j


def act(j):
    r = json.load(open(j))
    a = r["activity_train"]
    return a["frac_in_band_0.02_0.15"], a["frac_silent"], a["mean_rate"], r["results"][0]["nrmse"]


def op2(j):
    p = json.load(open(j))["op2"]
    v = p["td9_variants"]
    return {"g0_GDC": p["g0_GDC"], "in_band": p["frac_in_band_0.02_0.15"], "silent": p["frac_silent"],
            "gamma_ok_10": p["frac_active_gamma_ok"], "gamma_ok_20": v["frac_active_gamma_ok_at_tol"]["0.2"],
            "g0_GDC_flagged_zero": v["g0_GDC_flagged_zero"], "g0_GDC_median": v["g0_GDC_median"]}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--alpha", type=float, nargs="+", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--cand", type=float, default=0.65)
    ap.add_argument("--top", type=int, default=2)
    ap.add_argument("--extra-seeds", type=int, nargs="*", default=[2, 3])
    ap.add_argument("--sr", type=float, nargs="+", help="spectral_radius grid, alpha-1 units")
    ap.add_argument("--inp", type=float, nargs="+", help="input_strength grid, alpha-1 units")
    ap.add_argument("--bias", type=float, nargs="+", help="bias grid, alpha-1 units")
    a = ap.parse_args()
    global SR, INP, BIAS
    SR, INP, BIAS = a.sr or SR, a.inp or INP, a.bias or BIAS
    os.makedirs(a.out, exist_ok=True)
    pool = ThreadPoolExecutor(a.jobs)
    summary = {}
    for alpha in a.alpha:
        grid = list(itertools.product(SR, INP, BIAS))
        cfgs = {g: write_cfg(a.out, alpha, *g) for g in grid}
        jA = dict(zip(grid, pool.map(lambda g: mg_run(cfgs[g], 1), grid)))
        A = {g: act(jA[g]) for g in grid}
        best = {}
        for sr, inp in itertools.product(SR, INP):
            b = max(BIAS, key=lambda b: A[(sr, inp, b)][0])
            best[(sr, inp)] = (b, A[(sr, inp, b)])
        cand = [(sr, inp, b) for (sr, inp), (b, x) in best.items() if x[0] >= a.cand]
        jB = dict(zip(cand, pool.map(lambda g: mg_op2(cfgs[g], 1), cand)))
        B = {g: op2(jB[g]) for g in cand}
        ok = sorted((g for g in cand if B[g]["in_band"] >= BAND_RULE), key=lambda g: -B[g]["g0_GDC"])
        top = ok[:a.top]
        jobs = [(g, s) for g in top for s in a.extra_seeds]
        list(pool.map(lambda gs: mg_run(cfgs[gs[0]], gs[1]), jobs))
        list(pool.map(lambda gs: mg_op2(cfgs[gs[0]], gs[1]), jobs))
        C = {name(alpha, *g): {s: op2(cfgs[g][:-4] + f"_s{s}_op2.json") for s in [1] + a.extra_seeds} for g in top}

        print(f"\n=== alpha {alpha:g} (G_DC {gdc(alpha):.4f}, scale {gdc(1.0) / gdc(alpha):.4f}); values in alpha-1 units ===")
        print("Stage A, best bias per (sr, input): in band / silent / mean rate / NRMSE")
        for (sr, inp), (b, x) in sorted(best.items()):
            print(f"  sr {sr:<5g} in {inp:<4g} best b {b:<5g} band {x[0]:.3f} silent {x[1]:.3f} rate {x[2]:.4f} nrmse {x[3]:.3f}")
        print("Stage B, OP2 at the candidates (seed 1):")
        for g in sorted(cand, key=lambda g: -B[g]["g0_GDC"]):
            o = B[g]
            print(f"  sr {g[0]:<5g} in {g[1]:<4g} b {g[2]:<5g} g0GDC {o['g0_GDC']:.3f} (flagged->0 {o['g0_GDC_flagged_zero']:.3f})"
                  f" band {o['in_band']:.3f} silent {o['silent']:.3f} gamma ok 10%/20% {o['gamma_ok_10']:.2f}/{o['gamma_ok_20']:.2f}"
                  f"{'  meets activity rule' if o['in_band'] >= BAND_RULE else ''}")
        print("Stage C, the top points on every seed (judged per seed):")
        for k, d in C.items():
            for s, o in d.items():
                print(f"  {k} seed {s}: g0GDC {o['g0_GDC']:.3f} band {o['in_band']:.3f}"
                      f" {'meets' if o['in_band'] >= BAND_RULE else 'MISSES'} activity rule; gamma ok 10% {o['gamma_ok_10']:.2f}")
        summary[f"{alpha:g}"] = {"G_DC": gdc(alpha),
                                 "stage_A_best": {f"sr{k[0]:g}_in{k[1]:g}": {"bias": v[0], "in_band": v[1][0], "silent": v[1][1],
                                                                             "mean_rate": v[1][2], "nrmse": v[1][3]} for k, v in best.items()},
                                 "stage_B": {name(alpha, *g): B[g] for g in cand},
                                 "stage_C": C}
    json.dump(summary, open(os.path.join(a.out, "summary.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
