#!/usr/bin/env python3
"""Known-answer tests for the OP1 driver's rules (plan §5.2, "Known-answer
tests before any run"), on synthetic inputs only: no simulation, no Optuna.
The Optuna parts are in test_op1_search.py (run on ORCA).

Run: /home/spacebar/venv/bin/python3 -I tests/analysis/test_op1.py
Prints one line per check and exits nonzero if any fails.
"""
import json
import math
import os
import re
import subprocess
import sys
import tempfile

import numpy as np

SIM = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(SIM, "analysis"))
import op1_lib as L             # noqa: E402
from op1_runner import Runner   # noqa: E402

FAILS = []


def check(ok, msg):
    print(f"{'pass' if ok else 'FAIL'}  {msg}")
    if not ok:
        FAILS.append(msg)


def close(a, b, tol=1e-12):
    return abs(a - b) <= tol * max(1.0, abs(b))


# ------------------------------------------------------------ synthetic runs

GRID = [10.0 ** e for e in range(-14, 3)]


def fake_run(seed, val, rate=0.1, silent=0.05):
    return {"seed": seed, "reservoir": {"alpha": 1.0, "N": 400}, "lengths": {"train": 20000},
            "task": "mackey_glass", "mg": {"a": 0.2, "x_hist": 0.5 + seed * 1e-3},
            "readout": {"lambda_mode": "auto", "validation": [[g, v] for g, v in zip(GRID, val)]},
            "activity_train": {"mean_rate": rate, "frac_silent": silent},
            "results": [{"f": 0, "nrmse": 0.3}], "reservoir_hash": "h"}


def t_objective():
    rng = np.random.default_rng(1)
    V = 0.2 + rng.random((3, len(GRID)))
    V[:, 9] = [0.21, 0.25, 0.19]          # a clear pooled minimum at lambda 1e-5
    runs = [fake_run(10001 + i, list(V[i])) for i in range(3)]
    o = L.pooled_objective(runs)
    want = math.sqrt(np.mean(np.array([0.21, 0.25, 0.19]) ** 2))
    check(o["lambda"] == GRID[9] and close(o["value"], want),
          f"objective: sqrt of the min over lambda of the seed-mean squared NRMSE ({o['value']:.6f} vs {want:.6f})")
    check(o["per_seed"] == {10001: 0.21, 10002: 0.25, 10003: 0.19}, "objective: per-seed values at the pooled lambda")
    check(o["per_seed_own_min"][10001] == float(V[0].min()), "objective: each seed's own minimum reported")
    # The pooled choice equals mg_pick_lambda.py's on the same JSON files.
    with tempfile.TemporaryDirectory() as d:
        paths = []
        for r in runs:
            p = os.path.join(d, f"s{r['seed']}.json")
            json.dump(r, open(p, "w"))
            paths.append(p)
        out = subprocess.run([sys.executable, "-I", os.path.join(SIM, "tasks/mackey_glass/mg_pick_lambda.py"), *paths],
                             capture_output=True, text=True).stdout
        lam = float(re.search(r"^lambda = (\S+)", out, re.M).group(1))
        row = [ln for ln in out.splitlines() if ln.rstrip().endswith("<-")][0]
        pooled_sq = float(row.split()[1])
    check(lam == o["lambda"] and close(pooled_sq, o["value"] ** 2, 1e-6),
          f"objective equals mg_pick_lambda.py's pooling (lambda {lam:.0e}, pooled NRMSE^2 {pooled_sq:.6e})")
    # A failed or non-finite value is a BadRun, not a number.
    bad = fake_run(10004, list(V[0]))
    bad["readout"]["validation"][3][1] = -1.0
    try:
        L.pooled_objective(runs[:2] + [bad])
        check(False, "objective: a -1 (non-finite) validation value raises BadRun")
    except L.BadRun:
        check(True, "objective: a -1 (non-finite) validation value raises BadRun")
    fixed = fake_run(10005, list(V[0]))
    fixed["readout"]["lambda_mode"] = "fixed"
    try:
        L.validation_table(fixed)
        check(False, "objective: a fixed-lambda run is refused")
    except L.BadRun:
        check(True, "objective: a fixed-lambda run is refused")
    try:
        L.pooled_objective([runs[0], runs[0]])
        check(False, "objective: duplicate seeds refused")
    except ValueError:
        check(True, "objective: duplicate seeds refused")


# ------------------------------------------------------------ bands, d, verdicts

def ref_stats():
    # 10 seeds; rate sd large (3 sigma binds), G sd tiny (5% floor binds), silent constant (0.005 binds).
    rate = 0.100 + 0.004 * np.array([-1.5, -1, -0.5, 0, 0.5, 1, 1.5, -0.2, 0.2, 0.0])
    G = 0.600 + 0.001 * np.array([-1, 1, -1, 1, 0, 0, -1, 1, 0, 0])
    return [{"rate": float(r), "silent": 0.05, "G": float(g)} for r, g in zip(rate, G)]


def t_bands():
    st = ref_stats()
    b = L.bands(st)
    sd_r = float(np.std([s["rate"] for s in st], ddof=1))
    check(close(b["rate"]["mu"], 0.1, 1e-12) and close(b["rate"]["h"], 3 * sd_r) and not b["rate"]["floor_binding"],
          f"bands: rate h = 3 sigma (n - 1) = {b['rate']['h']:.6f} when above its 2% floor (0.002)")
    check(close(b["G"]["h"], 0.05 * b["G"]["mu"]) and b["G"]["floor_binding"],
          f"bands: G h = 5% of mu = {b['G']['h']:.6f} when 3 sigma ({3 * b['G']['sigma']:.6f}) is narrower")
    check(b["silent"]["h"] == 0.005 and b["silent"]["sigma"] == 0.0 and b["silent"]["floor_binding"],
          "bands: silent h = 0.005 (absolute floor) when sigma = 0")
    b2 = L.bands([{"rate": 0.1 + 0.0001 * i, "silent": 0.05, "G": 0.6} for i in range(10)])
    check(close(b2["rate"]["h"], 0.02 * b2["rate"]["mu"]), "bands: rate floor is 2% of mu")
    x = {"rate": b["rate"]["mu"] + 0.5 * b["rate"]["h"], "silent": 0.05 - 0.004, "G": b["G"]["mu"] - 1.2 * b["G"]["h"]}
    check(close(L.distance(x, b), 1.2), f"distance: d = max_k |x - mu|/h = 1.2 ({L.distance(x, b):.6f})")
    check(close(L.distance(x, b, ("rate", "silent")), 0.8), "distance over a subset of keys (F3a)")


def t_verdicts():
    b = L.bands(ref_stats())
    mu = {k: b[k]["mu"] for k in L.STATS}
    h = {k: b[k]["h"] for k in L.STATS}

    def seeds(shift):
        return {10001 + i: {**{k: mu[k] + shift[k] * h[k] * (1 if i % 2 else 0.9) for k in L.STATS}, "op3": True}
                for i in range(10)}
    v = L.verdicts(seeds({"rate": 0, "silent": 0, "G": 0}), b)
    check(v["per_seed_pass"] and v["with_mean_pass"] and not v["misses"], "verdicts: seeds on mu pass both")
    # Every seed within its band (0.9-1.0 h off) but the mean ~0.95 h off: G's h is the 5% floor,
    # so the mean sits 0.95 floors away: passes; rate's h is 3 sigma > floor, so its mean is off by
    # more than its 2% floor: fails the mean-level condition only.
    v = L.verdicts(seeds({"rate": 0.99, "silent": 0, "G": 0}), b)
    dev = v["mean_dev_in_floors"]["rate"]
    check(v["per_seed_pass"] and not v["mean_ok"] and not v["with_mean_pass"] and dev > 1,
          f"verdicts: passes per seed, fails the mean-level condition (rate mean {dev:.2f} floors off)")
    one = seeds({"rate": 0, "silent": 0, "G": 0})
    one[10007]["G"] = mu["G"] + 1.01 * h["G"]
    one[10003]["op3"] = False
    v = L.verdicts(one, b)
    check(not v["per_seed_pass"] and len(v["misses"]) == 2
          and any("10007: G" in m for m in v["misses"]) and any("10003: OP3" in m for m in v["misses"]),
          f"verdicts: every miss listed per seed ({v['misses']})")
    part = L.verdicts(one, b, keys=("rate", "silent"), need_op3=False)
    check(part["per_seed_pass"], "verdicts: keys subset and OP3 off (F3a-style judging)")


# ------------------------------------------------------------ Stage 1 rules

def t_stage1_rules():
    want = {"spectral_radius": (0.05, 8.0, True), "input_strength": (0.05, 20.0, True), "bias": (-0.30, 0.50, False)}
    check(L.RANGES == want and (L.N_BATCHES, L.N_STARTUP) == (48, 100),
          "Stage 1 settings: the ranges, 48 batches and 100 random trials approved at G0 (2026-12-28)")
    # The edge-rule checks below use fixed test ranges (the pre-G0 ones), not L.RANGES.
    R = {"spectral_radius": (0.1, 5.0, True), "input_strength": (0.1, 12.0, True), "bias": (-0.15, 0.30, False)}
    p = {"spectral_radius": 5.0 * (0.1 / 5.0) ** 0.03, "input_strength": 1.0, "bias": -0.15 + 0.02 * 0.45}
    hits = L.edge_hits(p, R)
    check([(h[0], h[1]) for h in hits] == [("spectral_radius", "high"), ("bias", "low")]
          and close(hits[0][2], 0.97) and close(hits[1][2], 0.02),
          f"edge: log position 0.97 (sr) and linear 0.02 (bias) flagged; input at 0.48 not ({hits})")
    p2 = {"spectral_radius": 0.1 * (50) ** 0.051, "input_strength": 12 * (1 / 120) ** 0.051, "bias": 0.0}
    check(L.edge_hits(p2, R) == [], "edge: 5.1% from each end is not an edge")
    g = L.local_grid({"spectral_radius": 1.2, "input_strength": 2.4, "bias": 0.1})
    srs = sorted({round(x["spectral_radius"], 12) for x in g})
    check(len(g) == 27 and srs == [1.0, 1.2, 1.44] and sorted({round(x["bias"], 12) for x in g}) == [0.08, 0.1, 0.12],
          "local grid: 27 points, x {1/1.2, 1, 1.2}, bias +- 0.02")
    pts = [{"value": v, "id": i} for i, v in enumerate([0.30, 0.20, 0.205, 0.2099, 0.211, None] + [0.2 + 0.0005 * k for k in range(1, 12)])]
    c = L.tie_candidates(pts)
    check(len(c) == 10 and c[0]["id"] == 1 and all(x["value"] <= 0.21 for x in c),
          f"tie-break: within 5% of the best (0.21), at most 10, failed excluded ({len(c)} kept)")
    ch, dr = L.tie_choose([{"G": 0.5, "op3": True}, {"G": 0.4, "op3": False}, {"G": 0.45, "op3": True}, {"G": None, "op3": None}])
    check(ch["G"] == 0.45 and len(dr) == 2, "tie-break: non-stationary and failed dropped, lowest G chosen")
    check(L.tie_choose([{"G": 0.4, "op3": False}])[0] is None, "tie-break: none stationary gives no choice (stop)")
    reg = L.regions([{"spectral_radius": 1, "input_strength": 1, "bias": 0}, {"spectral_radius": 1.2, "input_strength": 1, "bias": 0.02},
                     {"spectral_radius": 3, "input_strength": 1, "bias": 0}])
    check(reg == [[0, 1], [2]], f"regions: neighbours within one grid step grouped ({reg})")
    s = L.spread_summary([0.3, None, 0.1, 0.2, 0.4, 0.5])
    check(s["best"] == 0.1 and s["median"] == 0.3 and s["worst"] == 0.5 and s["n"] == 5, "spread summary for gate G2")


# ------------------------------------------------------------ Stage 3 loop

class World:
    """Synthetic order: stats linear in (bias, ln input, ln sr) plus a seed
    offset; OP3 fails above a bias limit. Counts evaluations and batch sizes."""
    def __init__(self, seed_offset=None, op3_bias_max=9.0, g_cap=None):
        self.J = np.array([[0.8, 0.02, 0.03],     # rate
                           [-0.3, -0.01, 0.04],   # silent
                           [0.5, -0.10, 0.60]])   # G
        self.a = np.array([0.02, 0.06, 0.70])
        self.off = seed_offset or (lambda s: np.zeros(3))
        self.op3_bias_max, self.g_cap = op3_bias_max, g_cap
        self.batches = []

    def stat(self, p, s):
        y = self.a + self.J @ L.to_coords(p) + self.off(s)
        if self.g_cap is not None:
            y[2] = min(y[2], self.g_cap)
        return {"rate": float(y[0]), "silent": float(y[1]), "G": float(y[2]), "op3": p["bias"] <= self.op3_bias_max}

    def __call__(self, jobs):
        self.batches.append(len(jobs))
        return [self.stat(p, s) for p, s in jobs]


def target_bands(world, p_ref):
    x = world.stat(p_ref, 0)
    return {k: {"mu": x[k], "sigma": 0.0, "h": h, "floor": f, "floor_binding": True, "n": 10}
            for k, h, f in (("rate", 0.004, 0.002), ("silent", 0.005, 0.005), ("G", 0.03, 0.03))}


def t_match():
    p_ref = {"spectral_radius": 0.8, "input_strength": 1.5, "bias": 0.10}
    w = World()
    b = target_bands(w, p_ref)
    start = {"spectral_radius": 1.2, "input_strength": 1.1, "bias": 0.06}
    r = L.match_order(w, start, b, seeds=tuple(range(10001, 10011)), seed0=10001)
    v = r.get("verdict", {})
    check(r["status"] == "matched" and v.get("per_seed_pass") and r["rounds"] <= L.ROUND_CAP,
          f"match: a reachable linear target is matched ({r['status']}, {r['rounds']} rounds)")
    check(w.batches[0] == 27 and all(n <= 27 for n in w.batches)
          and all(n <= L.N_CANDIDATES for k, n in enumerate(w.batches[1:-1]) if r["log"][k + 1].get("kind") == "refine"),
          f"match: bracket of 27, refinement batches of at most 6 (batches {w.batches})")
    check(w.batches[-1] == 9, "match: the 10-seed check reuses seed 10001 and runs 9 more")
    # Start a little off the target, so the bracket's centre is its best point but d > 1:
    # the local linear model must find the match.
    w = World()
    near = {"spectral_radius": 0.8 * 1.1, "input_strength": 1.5 / 1.1, "bias": 0.108}
    r = L.match_order(w, near, b)
    kinds = [e["kind"] for e in r["log"] if e["kind"] in ("bracket", "refine")]
    check(r["status"] == "matched" and kinds[0] == "bracket" and "refine" in kinds and r["log"][0]["d"] > 1,
          f"match: refinement by the local linear model reaches d <= 1 ({kinds}, first d {r['log'][0]['d']:.2f})")
    # Start far off: the best bracket point is on the edge, so the grid shifts (each shift a round).
    w = World()
    r = L.match_order(w, {"spectral_radius": 3.0, "input_strength": 1.5, "bias": 0.10}, b)
    kinds = [e["kind"] for e in r["log"] if e["kind"] in ("bracket", "refine")]
    check(kinds[:2] == ["bracket", "bracket"] and len(kinds) == r["rounds"],
          f"match: bracket shifted when the best point is on its edge; rounds counted ({kinds})")
    # Unreachable G (saturates below the target): stops at the cap, every round counted.
    w = World(g_cap=0.5)
    b2 = target_bands(World(), p_ref)
    r = L.match_order(w, start, b2, cap=5)
    check(r["status"] == "cap" and r["rounds"] == 5 and len([e for e in r["log"] if e["kind"] in ("bracket", "refine")]) == 5,
          f"match: unreachable target stops at the round cap ({r['status']}, {r['rounds']} of 5)")
    # F7: non-stationary points are never matches.
    w = World(op3_bias_max=0.095)
    r = L.match_order(w, start, b)
    check(r["status"] != "matched" or r["point"]["bias"] <= 0.095,
          f"match: OP3 failures are not matches (F7) ({r['status']})")
    # Seed offsets: seed 10001 matches exactly (the search starts at the reference, so the
    # bracket's centre has d = 0), but the other nine seeds sit c higher in rate (h 0.004, floor 0.002).
    def off_c(c):
        return lambda s: np.array([c, 0, 0]) if s not in (0, 10001) else np.zeros(3)
    off = off_c(0.0035)        # every seed within its band; 10-seed mean 0.00315 = 1.6 floors off
    w = World(seed_offset=off)
    bb = {k: dict(v) for k, v in b.items()}
    bb["rate"]["floor"] = 0.002
    r_off = L.match_order(w, p_ref, bb, mean_condition=False)
    w = World(seed_offset=off)
    r_on = L.match_order(w, p_ref, bb, mean_condition=True)
    check(r_off["status"] == "matched" and r_off["retargets"] == 0 and not r_off["verdict"]["mean_ok"],
          f"mean switch off: per-seed pass accepted without retargeting (mean dev "
          f"{r_off['verdict']['mean_dev_in_floors']['rate']:+.2f} floors)")
    check(r_on["status"] in ("matched", "retarget_exhausted") and r_on["retargets"] >= 1,
          f"mean switch on: the mean-level miss triggers a retarget ({r_on['status']}, {r_on['retargets']} retargets)")
    if r_on["status"] == "matched":
        check(r_on["verdict"]["with_mean_pass"], "mean switch on: the accepted point passes the mean condition")
    # Nine seeds 1.05 h above seed 10001: the check fails; recentring the mean puts seed 10001
    # at -0.945 h and the others at +0.105 h, so one retarget gives a per-seed pass.
    off2 = off_c(1.05 * 0.004)
    r = L.match_order(World(seed_offset=off2), p_ref, b, max_retarget=0)
    check(r["status"] == "retarget_exhausted" and not r["verdict"]["per_seed_pass"] and len(r["verdict"]["misses"]) == 9,
          f"match: failing 10-seed check with no retarget left stops, listing all 9 misses ({len(r['verdict']['misses'])})")
    r = L.match_order(World(seed_offset=off2), p_ref, b, max_retarget=2)
    check(r["status"] == "matched" and r["retargets"] == 1 and r["verdict"]["per_seed_pass"],
          f"match: one retarget recentres the 10-seed mean ({r['status']}, {r['retargets']} retargets)")
    # Nine seeds 2.25 h off: no point fits all ten in their bands; two retargets, then stop (F3).
    r = L.match_order(World(seed_offset=off_c(0.009)), p_ref, b, max_retarget=2)
    check(r["status"] == "retarget_exhausted" and r["retargets"] == 2,
          f"match: an infeasible spread stops after 2 retargets ({r['status']}, {r['retargets']})")
    # F3a: two targets; the family member with silent closest to mu.
    w = World()
    r = L.match_order(w, start, b, keys=("rate", "G"))
    if r["status"] == "matched":
        s_err = abs(w.stat(r["point"], 0)["silent"] - b["silent"]["mu"])
        check(True, f"F3a: rate and G matched with two targets; |silent - mu| = {s_err:.4f} (reported)")
    else:
        check(False, f"F3a: rate and G matched with two targets ({r['status']})")


# ------------------------------------------------------------ WO1

def t_wo1():
    t, P = L.tconv([0.0] * 49)
    check(t == 0 and P == 0.0, "WO1: identical copies (all zero) give T_conv 0, plateau 0")
    tau, P0, A, win = 1500.0, 0.05, 1.0, 512
    m = [P0 + A * math.exp(-w * win / tau) for w in range(49)]
    want_t = math.ceil(tau * math.log(A / (0.1 * P0)) / win) * win     # first window with A e^{-t/tau} <= 0.1 P
    t, P = L.tconv(m, win, 5, 0.1, "upper")
    check(abs(P - P0) < 1e-6 and t == want_t, f"WO1: exponential decay gives the known T_conv ({t} vs {want_t})")
    t2, _ = L.tconv(m, win, 5, 0.1, "both")
    check(t2 == want_t, f"WO1: same T_conv under the two-sided reading for a monotone decay ({t2})")
    # +-30% alternation: the plateau (median of the last 5) is the low value, so the high windows
    # are 1.86 P; T_conv is then the last window under BOTH readings, far beyond the washout: a fail.
    # The one-sided reading forgives only dips below the plateau, not swings above it.
    noisy = [0.05 * (1 + (0.3 if w % 2 else -0.3)) for w in range(49)]
    tb, tu = L.tconv(noisy, mode="both")[0], L.tconv(noisy, mode="upper")[0]
    check(tb == 48 * 512 and tu == 48 * 512,
          f"WO1: +-30% fluctuation about the plateau converges only at the last window ({tb}, {tu}): fails")
    # Late dips below the plateau: the two-sided reading fails, the one-sided reading passes,
    # and the verdict follows the one-sided reading (user, G0, 2026-12-28).
    dips = [0.05 + math.exp(-w * 512 / 300.0) for w in range(49)]
    for w in (30, 38):
        dips[w] = 0.03
    want_d = next(w for w in range(49) if all(x <= 1.1 * 0.05 for x in dips[w:])) * 512
    tb, tu = L.tconv(dips, mode="both")[0], L.tconv(dips, mode="upper")[0]
    check(tu == want_d <= 5120 and tb == 39 * 512,
          f"WO1: dips below the plateau fail only the two-sided reading (one-sided {tu}, two-sided {tb})")
    vd = L.wo1_verdict([{"seed": 2, "wo1": {"window": 512, "rate": dips, "V": dips, "y": dips}}], washout=5120)
    check(vd["pass"] and all(r["T_conv"] == tu and r["T_conv_two_sided"] == tb for r in vd["rows"]),
          "WO1 verdict: pass/fail on the one-sided reading, two-sided recorded")
    bump = [0.05] * 40 + [0.2] + [0.05] * 8
    check(L.tconv(bump)[0] == 41 * 512, "WO1: a late excursion moves T_conv past it")
    j = {"seed": 1, "wo1": {"window": 512, "rate": [0.0] * 49, "V": m, "y": [None] + [0.0] * 48}}
    v = L.wo1_verdict([j], washout=5120)
    rows = {r["measure"]: r for r in v["rows"]}
    check(rows["rate"]["pass"] and rows["V"]["T_conv"] == want_t and rows["V"]["pass"] == (want_t <= 5120)
          and rows["y"]["T_conv"] == 512 and v["pass"] == (want_t <= 5120),
          f"WO1 verdict: per seed and measure, pass if T_conv <= washout (V {want_t}, y 512)")


# ------------------------------------------------------------ configs, op2 stats

def t_cfg():
    p = {"spectral_radius": 1.2345678901234567, "input_strength": 2.5, "bias": -0.012345678901234567}
    with tempfile.TemporaryDirectory() as d:
        f = os.path.join(d, "c.cfg")
        open(f, "w").write(L.cfg_text(0.9, p, "1e-05", header=["alpha = 7 in a comment is ignored"]))
        a, q, kv = L.read_cfg_knobs(f)
    check(a == 0.9 and q == p and kv["train"] == "20000" and kv["lambda"] == "1e-05",
          "config: knobs round-trip exactly; lengths written explicitly; comments ignored")
    o = {"op2": {"rate": [0.0, 0.1, 0.2, 0.0], "mean_rate": 0.07, "frac_silent": 0.5, "g0_GDC": 0.5,
                 "td9_variants": {}}, "op3": {"pass": True}}
    s = L.stats_from_op2(o)
    check(close(s["rate"], 0.075) and s["silent"] == 0.5 and s["G"] == 0.5 and s["op3"] is True,
          "op2 stats: rate and silent from the per-neuron rates (more digits than mean_rate)")
    o["op2"]["g0_GDC"] = float("nan")
    try:
        L.stats_from_op2(o)
        check(False, "op2 stats: non-finite G raises BadRun")
    except L.BadRun:
        check(True, "op2 stats: non-finite G raises BadRun")


# ------------------------------------------------------------ runner retry

FAKE = r'''#!{py}
import json, os, sys
cfg, seed, out = sys.argv[1], sys.argv[2], sys.argv[3]
mode = open(cfg).read().strip()
cnt = out + ".count"
n = int(open(cnt).read()) + 1 if os.path.exists(cnt) else 1
open(cnt, "w").write(str(n))
if mode == "crash_once" and n == 1: sys.exit(1)
if mode == "always_crash": sys.exit(1)
v = float("nan") if mode == "nonfinite" else 0.25
json.dump({{"seed": int(seed), "value": v}}, open(out, "w"))
'''


def t_runner():
    with tempfile.TemporaryDirectory() as d:
        build = os.path.join(d, "build")
        os.makedirs(build)
        prog = os.path.join(build, "fake")
        open(prog, "w").write(FAKE.format(py=sys.executable))
        os.chmod(prog, 0o755)
        root = os.path.join(d, "res")
        os.makedirs(root)
        for m in ("ok", "crash_once", "always_crash", "nonfinite"):
            open(os.path.join(root, m + ".cfg"), "w").write(m)

        def chk(j):
            if not math.isfinite(j["value"]):
                raise L.BadRun("non-finite")
        R = Runner(root, build, jobs=4)
        out = R.many([dict(prog="fake", cfg_rel=m + ".cfg", seed=1, out_rel=f"o/{m}.json", check=chk)
                      for m in ("ok", "crash_once", "always_crash", "nonfinite")])
        cnt = {m: int(open(os.path.join(root, f"o/{m}.json.count")).read()) for m in ("ok", "crash_once", "always_crash", "nonfinite")}
        check(out[0]["value"] == 0.25 and cnt["ok"] == 1, "runner: a good run runs once")
        check(out[1]["value"] == 0.25 and cnt["crash_once"] == 2, "runner: a crash is retried once and then succeeds")
        check(out[2] is None and cnt["always_crash"] == 2 and os.path.exists(os.path.join(root, "o/always_crash.json.failed")),
              "runner: crashing twice gives a failed run (None, .failed marker), not a value")
        check(out[3] is None and cnt["nonfinite"] == 2 and not os.path.exists(os.path.join(root, "o/nonfinite.json")),
              "runner: a non-finite result is retried once, then recorded as failed")
        out2 = R.many([dict(prog="fake", cfg_rel=m + ".cfg", seed=1, out_rel=f"o/{m}.json", check=chk)
                       for m in ("ok", "always_crash")])
        cnt2 = {m: int(open(os.path.join(root, f"o/{m}.json.count")).read()) for m in ("ok", "always_crash")}
        check(out2[0]["value"] == 0.25 and out2[1] is None and cnt2 == {"ok": 1, "always_crash": 2},
              "runner: resume reuses good JSONs and respects .failed markers (no reruns)")


if __name__ == "__main__":
    for t in (t_objective, t_bands, t_verdicts, t_stage1_rules, t_match, t_wo1, t_cfg, t_runner):
        print(f"-- {t.__name__[2:]}")
        t()
    print(f"\n{len(FAILS)} failed" if FAILS else "\nall pass")
    sys.exit(1 if FAILS else 0)
