"""OP1, method D: the rules of simulation_plan.md §5.2 as pure functions.

No simulation and no Optuna here, so every rule can be tested on synthetic
inputs (tests/analysis/test_op1.py). The driver (op1_calibrate.py) and the
search (op1_search.py) call these.

Numbers marked PROPOSED are the plan's proposals (D1d, D4), not decisions;
every one is an option of the driver and is recorded in its outputs.

Units: knobs are config values at the order being run. Stage 1 runs at
alpha = 1, where config values are "alpha = 1 units".
"""
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from op1_probe import gdc  # noqa: E402  (reused: G_DC at L = 1024, tau_m = 10)

KNOBS = ("spectral_radius", "input_strength", "bias")
STATS = ("rate", "silent", "G")

# Stage 1 (plan §5.2, Stage 1 step 1): (low, high, log-scaled), alpha = 1 units.
# Widened at gate G0, 2026-12-28 (user approved), from (0.1, 5), (0.1, 12),
# (-0.15, 0.30); not wider because activity fails the targets far out (plan
# §5.2, Stage 1, "Ranges").
RANGES = {"spectral_radius": (0.05, 8.0, True),
          "input_strength": (0.05, 20.0, True),
          "bias": (-0.30, 0.50, False)}
N_BATCHES, N_STARTUP = 48, 100                            # G0, 2026-12-28 (was 12, 40)
PROBE_POINT = {"spectral_radius": 1.5, "input_strength": 2.5, "bias": 0.11}
SEARCH_SEEDS = (10001, 10002, 10003)                     # PROPOSED (TD21(b))
CAL_SEEDS = tuple(range(10001, 10011))                   # PROPOSED (TD21(b))
EDGE_FRAC = 0.05                                         # PROPOSED (D1d)
GRID_FACTOR, GRID_DBIAS = 1.2, 0.02                      # Stage 1 step 3
TIE_FRAC, TIE_MAX = 0.05, 10                             # Stage 1 step 4
# Method D, item 3: band mu +- max(K_SIGMA sigma, floor). PROPOSED.
K_SIGMA = 3.0
FLOORS = {"G": ("rel", 0.05), "rate": ("rel", 0.02), "silent": ("abs", 0.005)}
# Stage 3. PROPOSED (TD21(c)) except the bracket, which the plan fixes.
BRACKET_FACTORS, BRACKET_DBIAS = (0.7, 1.0, 1.4), 0.04
ROUND_CAP, MAX_RETARGET, N_CANDIDATES = 8, 2, 6
# Lengths (TD5 / D4; train decided 2026-12-22, the rest PROPOSED).
LENGTHS = {"washout": 5120, "train": 20000, "test": 5000, "horizon": 6}
# WO1 (Stage 2 step 5). PROPOSED (D4).
WO1_TOL, WO1_WINDOW, WO1_PLATEAU = 0.10, 512, 5


class BadRun(Exception):
    """A run JSON that can't give a value: crashed, missing, or non-finite."""


# ---------------------------------------------------------------- objective

def validation_table(run):
    """(lambdas, validation NRMSE) of one lambda = auto mg_run JSON (dict).
    Raises BadRun for a fixed-lambda run or any failed or non-finite value
    (mg_run writes -1 for a non-finite NRMSE)."""
    ro = run.get("readout", {})
    if ro.get("lambda_mode") != "auto" or "validation" not in ro:
        raise BadRun("not a lambda = auto run")
    lam = [float(v[0]) for v in ro["validation"]]
    val = [float(v[1]) for v in ro["validation"]]
    if not val or any(not math.isfinite(v) or v < 0 for v in val):
        raise BadRun("failed or non-finite validation NRMSE")
    return lam, val


def pooled_objective(runs):
    """Stage 1's objective for one knob setting: sqrt(min over lambda of the
    mean over seeds of the squared validation NRMSE), pooled exactly as
    tasks/mackey_glass/mg_pick_lambda.py pools. runs: mg_run JSON dicts of
    distinct seeds, one config. Returns a dict."""
    seeds = [r["seed"] for r in runs]
    if len(set(seeds)) != len(seeds):
        raise ValueError(f"duplicate seeds {seeds}")
    tabs = [validation_table(r) for r in runs]
    grid = tabs[0][0]
    if any(t[0] != grid for t in tabs):
        raise ValueError("lambda grids differ")
    V = np.array([t[1] for t in tabs])                     # seeds x lambdas
    pooled = np.mean(V ** 2, axis=0)
    j = int(np.argmin(pooled))
    return {"value": float(math.sqrt(pooled[j])), "lambda": grid[j], "lambda_index": j,
            "lambda_at_grid_edge": j in (0, len(grid) - 1),
            "per_seed": {int(s): float(V[i, j]) for i, s in enumerate(seeds)},
            "per_seed_own_min": {int(s): float(V[i].min()) for i, s in enumerate(seeds)},
            "pooled_sq_by_lambda": [[grid[k], float(pooled[k])] for k in range(len(grid))]}


# ---------------------------------------------------------------- statistics

def stats_from_run(run):
    """Mean rate and silent fraction over all N, training window (mg_run)."""
    a = run["activity_train"]
    return {"rate": float(a["mean_rate"]), "silent": float(a["frac_silent"])}


def stats_from_op2(op2):
    """Rate, silent fraction (from the per-neuron rates when stored), loop
    gain G = g0 G_DC under the gamma rule in force (slope(h), TD9), OP3."""
    o = op2["op2"]
    if "rate" in o:
        r = np.array(o["rate"], dtype=float)
        rate, silent = float(r.mean()), float(np.mean(r == 0))
    else:
        rate, silent = float(o["mean_rate"]), float(o["frac_silent"])
    G = float(o["g0_GDC"])
    if not all(math.isfinite(x) for x in (rate, silent, G)):
        raise BadRun("non-finite OP2 statistic")
    return {"rate": rate, "silent": silent, "G": G, "op3": bool(op2["op3"]["pass"]),
            "td9_variants": o.get("td9_variants")}


def floor_of(k, mu, floors=FLOORS):
    kind, v = floors[k]
    return v * abs(mu) if kind == "rel" else v


def bands(per_seed, keys=STATS, k_sigma=K_SIGMA, floors=FLOORS):
    """Method D item 3. per_seed: list of dicts with the keys. sigma is the
    sample standard deviation (n - 1). Returns {k: {mu, sigma, h, floor,
    floor_binding}}."""
    out = {}
    for k in keys:
        x = np.array([s[k] for s in per_seed], dtype=float)
        mu = float(x.mean())
        sd = float(x.std(ddof=1)) if len(x) > 1 else 0.0
        fl = floor_of(k, mu, floors)
        out[k] = {"mu": mu, "sigma": sd, "h": max(k_sigma * sd, fl), "floor": fl,
                  "floor_binding": fl > k_sigma * sd, "n": len(x)}
    return out


def distance(x, b, keys=STATS):
    """d = max_k |x_k - mu_k| / h_k (Stage 3)."""
    return max(abs(x[k] - b[k]["mu"]) / b[k]["h"] for k in keys)


def verdicts(per_seed, b, keys=STATS, need_op3=True, floors=FLOORS):
    """Both verdicts of Method D item 3 for one order.
    per_seed: {seed: stats dict (with 'op3' if need_op3)}.
    Per seed: d <= 1 on keys and (if need_op3) OP3 passes.
    Mean level: in addition, each key's mean over the seeds is within that
    key's floor of mu (the floor computed from mu, as in the bands)."""
    rows, misses = [], []
    for s in sorted(per_seed):
        x = per_seed[s]
        z = {k: (x[k] - b[k]["mu"]) / b[k]["h"] for k in keys}
        d = max(abs(v) for v in z.values())
        op3 = x.get("op3") if need_op3 else None
        ok = d <= 1 and (op3 is True or not need_op3)
        rows.append({"seed": s, "d": d, "z": z, "op3": op3, "ok": ok, **{k: x[k] for k in keys}})
        for k in keys:
            if abs(z[k]) > 1:
                misses.append(f"seed {s}: {k} {x[k]:.6g} outside {b[k]['mu']:.6g} +- {b[k]['h']:.4g}"
                              f" (z {z[k]:+.3f})")
        if need_op3 and op3 is not True:
            misses.append(f"seed {s}: OP3 fails")
    per_seed_pass = all(r["ok"] for r in rows)
    mean = {k: float(np.mean([per_seed[s][k] for s in per_seed])) for k in keys}
    mean_dev = {k: (mean[k] - b[k]["mu"]) / floor_of(k, b[k]["mu"], floors) for k in keys}
    mean_ok = all(abs(v) <= 1 for v in mean_dev.values())
    mean_misses = [f"{k}: 10-seed mean {mean[k]:.6g}, mu {b[k]['mu']:.6g}, floor "
                   f"{floor_of(k, b[k]['mu'], floors):.4g} (dev {mean_dev[k]:+.3f} floors)"
                   for k in keys if abs(mean_dev[k]) > 1]
    return {"rows": rows, "per_seed_pass": per_seed_pass, "misses": misses,
            "mean": mean, "mean_dev_in_floors": mean_dev, "mean_ok": mean_ok,
            "mean_misses": mean_misses, "with_mean_pass": per_seed_pass and mean_ok}


# ---------------------------------------------------------------- Stage 1 rules

def scaled_ranges(scale=1.0, ranges=RANGES):
    """Stage 5: every knob range multiplied by G_DC(1)/G_DC(alpha)."""
    return {k: (lo * scale, hi * scale, log) for k, (lo, hi, log) in ranges.items()}


def edge_hits(p, ranges=RANGES, frac=EDGE_FRAC):
    """F1: knobs whose value lies within frac of the range's width of either
    end (in log terms for log-scaled knobs). Returns [(knob, 'low'|'high',
    position in [0, 1])]."""
    hits = []
    for k, (lo, hi, log) in ranges.items():
        x, a, z = (math.log(p[k]), math.log(lo), math.log(hi)) if log else (p[k], lo, hi)
        pos = (x - a) / (z - a)
        if pos <= frac:
            hits.append((k, "low", pos))
        elif pos >= 1 - frac:
            hits.append((k, "high", pos))
    return hits


def local_grid(c, factor=GRID_FACTOR, dbias=GRID_DBIAS):
    """Stage 1 step 3: 27 points, sr and input x {1/f, 1, f}, bias +- dbias."""
    fs = (1 / factor, 1.0, factor)
    return [{"spectral_radius": c["spectral_radius"] * a, "input_strength": c["input_strength"] * b,
             "bias": c["bias"] + db} for a in fs for b in fs for db in (-dbias, 0.0, dbias)]


def tie_candidates(points, frac=TIE_FRAC, nmax=TIE_MAX):
    """Stage 1 step 4: evaluated points (dicts with 'value', None for failed)
    within frac of the best value, at most nmax, best first."""
    ok = sorted((p for p in points if p.get("value") is not None), key=lambda p: p["value"])
    if not ok:
        return []
    best = ok[0]["value"]
    return [p for p in ok if p["value"] <= best * (1 + frac)][:nmax]


def tie_choose(cands):
    """cands: dicts with 'G' and 'op3' (None if the mg_op2 run failed).
    Drop non-stationary (and failed) points, choose the lowest G. Returns
    (choice or None, dropped list)."""
    keep = [c for c in cands if c.get("op3") is True and c.get("G") is not None]
    drop = [c for c in cands if c not in keep]
    return (min(keep, key=lambda c: c["G"]) if keep else None), drop


def regions(points, factor=GRID_FACTOR, dbias=GRID_DBIAS):
    """Report only (Claude's heuristic, not a plan rule): group points that
    are within one local-grid step of each other in every knob (ln sr / ln f,
    ln input / ln f, bias / dbias), by single linkage. Returns lists of
    indices into points."""
    X = np.array([[math.log(p["spectral_radius"]) / math.log(factor),
                   math.log(p["input_strength"]) / math.log(factor), p["bias"] / dbias] for p in points])
    n, parent = len(points), list(range(len(points)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    for i in range(n):
        for j in range(i + 1, n):
            if np.max(np.abs(X[i] - X[j])) <= 1 + 1e-9:
                parent[find(i)] = find(j)
    groups = {}
    for i in range(n):
        groups.setdefault(find(i), []).append(i)
    return sorted(groups.values(), key=lambda g: min(g))


def spread_summary(values):
    """Best, quartiles, worst of a list of objective values (failed ones
    excluded), for gate G2."""
    v = np.array([x for x in values if x is not None], dtype=float)
    if not len(v):
        return None
    q = np.percentile(v, [0, 25, 50, 75, 100])
    return {"n": int(len(v)), "best": float(q[0]), "q25": float(q[1]), "median": float(q[2]),
            "q75": float(q[3]), "worst": float(q[4])}


# ---------------------------------------------------------------- Stage 3 rules

def to_coords(p):
    """(bias, ln input_strength, ln spectral_radius): the local model's space."""
    return np.array([p["bias"], math.log(p["input_strength"]), math.log(p["spectral_radius"])])


def from_coords(x):
    return {"spectral_radius": float(math.exp(x[2])), "input_strength": float(math.exp(x[1])),
            "bias": float(x[0])}


def key_of(p):
    """Stable identity of a knob setting (12 significant digits)."""
    return tuple(float(f"{p[k]:.12g}") for k in KNOBS)


def bracket(c, factors=BRACKET_FACTORS, dbias=BRACKET_DBIAS):
    """Stage 3 step 2: 27 points around c."""
    return [{"spectral_radius": c["spectral_radius"] * a, "input_strength": c["input_strength"] * b,
             "bias": c["bias"] + db} for a in factors for b in factors for db in (-dbias, 0.0, dbias)]


def bracket_edge(best, c, factors=BRACKET_FACTORS, dbias=BRACKET_DBIAS):
    """True if best (a point of bracket(c)) lies on the bracket's boundary
    in any knob (step 2: then shift the grid that way, i.e. re-centre on it)."""
    lo, hi = min(factors), max(factors)
    on = []
    for k in ("spectral_radius", "input_strength"):
        r = best[k] / c[k]
        on.append(abs(r - lo) < 1e-9 * lo or abs(r - hi) < 1e-9 * hi)
    on.append(abs(abs(best["bias"] - c["bias"]) - dbias) < 1e-9)
    return any(on)


def scale_of_coords(factors=BRACKET_FACTORS, dbias=BRACKET_DBIAS):
    """Normalizing lengths of (bias, ln input, ln sr): one bracket step."""
    s = math.log(max(factors) / 1.0)
    return np.array([dbias, s, s])


def fit_local(pts, best, k_near=10):
    """Least-squares affine model of the stats in coords, over the k_near
    evaluated points nearest best (normalized by one bracket step).
    pts: list of (point dict, stats dict). Returns (a, J, used), stats(x) ~
    a + J x, with rows in STATS order."""
    sc = scale_of_coords()
    xb = to_coords(best)
    order = sorted(pts, key=lambda ps: float(np.max(np.abs((to_coords(ps[0]) - xb) / sc))))
    use = order[:max(4, k_near)]
    X = np.array([np.r_[1.0, to_coords(p)] for p, _ in use])
    Y = np.array([[s[k] for k in STATS] for _, s in use])
    coef, *_ = np.linalg.lstsq(X, Y, rcond=None)
    return coef[0], coef[1:].T, len(use)


def solve_step(a, J, x0, target, keys, mu_secondary=None, trust=2.0):
    """Coordinates x near x0 with model(x)[keys] = target[keys].
    Three keys: least-squares (minimum norm) solve of J dx = r. Two keys
    (F3a, s dropped): the one-parameter family; the member whose modelled
    silent fraction is closest to mu_secondary. The step is clipped to
    `trust` bracket steps per coordinate (Claude's safeguard: s moves in
    steps of 1/400, so the fitted model can be ill-conditioned)."""
    idx = [STATS.index(k) for k in keys]
    r = np.array([target[k] for k in keys]) - (a + J @ x0)[idx]
    Jk = J[idx]
    dx, *_ = np.linalg.lstsq(Jk, r, rcond=None)
    if len(keys) == 2 and mu_secondary is not None:
        _, _, Vt = np.linalg.svd(Jk)
        n = Vt[-1]                                   # null direction of the two rows
        js = J[STATS.index("silent")]
        den = float(js @ n)
        if abs(den) > 1e-12:
            t = (mu_secondary - (a + J @ (x0 + dx))[STATS.index("silent")]) / den
            dx = dx + t * n
    lim = trust * scale_of_coords()
    return x0 + np.clip(dx, -lim, lim)


def candidates(x0, x_star, n=N_CANDIDATES, fractions=(1.0, 0.5, 1.5, 0.75, 1.25, 0.25)):
    """Step 3: up to n candidates along the model step x0 -> x_star."""
    return [from_coords(x0 + f * (x_star - x0)) for f in fractions[:n]]


# ---------------------------------------------------------------- Stage 3 loop

def match_order(evaluate, start, b, *, seed0=CAL_SEEDS[0], seeds=CAL_SEEDS, keys=STATS,
                mean_condition=False, cap=ROUND_CAP, max_retarget=MAX_RETARGET, log=None):
    """Stage 3 steps 1-5 for one order, independent of how runs are made.

    evaluate(jobs) -> list of stats dicts (rate, silent, G, op3) or None for a
    failed run, one per job; jobs is a list of (point, seed), run as one
    parallel batch (the driver runs mg_op2; the tests pass a synthetic model).
    b: the reference's bands. keys: matched statistics (all three, or
    ('rate', 'G') under F3a). mean_condition: the switch (R2); when on, the
    retarget step also fires when the 10-seed means miss mu by more than the
    floors, so the switch can change the knobs found.

    Rounds: the bracket is round 1, every bracket shift and every refinement
    batch is one more, up to cap. Retargets are counted separately (at most
    max_retarget). Returns a dict with 'status' in {'matched', 'cap',
    'retarget_exhausted', 'no_runs'} and the full history."""
    log = log if log is not None else []
    seen = {}                                      # key -> (point, stats) on seed0
    rounds = 0

    def run(points):
        new = [p for p in points if key_of(p) not in seen]
        if new:
            for p, s in zip(new, evaluate([(q, seed0) for q in new])):
                seen[key_of(p)] = (p, s)
        return [seen[key_of(p)] for p in points]

    def best_of(pairs):
        good = [(p, s) for p, s in pairs if s is not None]
        stat = [(p, s) for p, s in good if s.get("op3") is True]   # F7
        pool = stat or good
        if not pool:
            return None, None, False
        p, s = min(pool, key=lambda ps: distance(ps[1], b, keys))
        return p, s, bool(stat)

    center = dict(start)
    best = bs = None
    matched_seed0 = False
    while rounds < cap:                              # bracket, with shifts
        pairs = run(bracket(center))
        rounds += 1
        best, bs, stationary = best_of(pairs)
        if best is None:
            return {"status": "no_runs", "rounds": rounds, "log": log, "evaluated": list(seen.values())}
        d = distance(bs, b, keys)
        log.append({"round": rounds, "kind": "bracket", "center": center, "best": best, "d": d,
                    "stationary": stationary})
        if d <= 1 and stationary:
            matched_seed0 = True
            break
        if bracket_edge(best, center) and rounds < cap:
            center = dict(best)
            continue
        break
    while not matched_seed0 and rounds < cap:         # refine
        pts = [(p, s) for p, s in seen.values() if s is not None]
        a, J, nused = fit_local(pts, best)
        x0 = to_coords(best)
        xs = solve_step(a, J, x0, {k: b[k]["mu"] for k in STATS}, keys,
                        mu_secondary=b["silent"]["mu"] if "silent" not in keys else None)
        run(candidates(x0, xs))
        rounds += 1
        best, bs, stationary = best_of(list(seen.values()))
        d = distance(bs, b, keys)
        log.append({"round": rounds, "kind": "refine", "best": best, "d": d, "model_points": nused,
                    "stationary": stationary})
        if d <= 1 and stationary:
            matched_seed0 = True
    if not matched_seed0:
        return {"status": "cap", "rounds": rounds, "best": best, "best_d": distance(bs, b, keys),
                "log": log, "evaluated": list(seen.values())}

    retargets = 0
    while True:                                       # 10-seed check, retargets
        per = {}
        if key_of(best) in seen and seed0 in seeds:
            per[seed0] = seen[key_of(best)][1]
        todo = [(best, s) for s in seeds if s not in per]
        for (_, s), x in zip(todo, evaluate(todo)):
            per[s] = x
        if per.get(seed0) is not None:
            seen.setdefault(key_of(best), (best, per[seed0]))   # feeds later local models
        failed = [s for s, x in per.items() if x is None]
        if failed:
            v = {"rows": [], "per_seed_pass": False, "misses": [f"seed {s}: run failed" for s in failed],
                 "mean_ok": False, "with_mean_pass": False, "mean_misses": []}
        else:
            v = verdicts(per, b, keys)
        log.append({"kind": "check", "retargets": retargets, "point": best, "verdict": v})
        aim = v["with_mean_pass"] if mean_condition else v["per_seed_pass"]
        if aim:
            return {"status": "matched", "rounds": rounds, "retargets": retargets, "point": best,
                    "per_seed": per, "verdict": v, "log": log, "evaluated": list(seen.values())}
        if retargets >= max_retarget or failed:
            return {"status": "retarget_exhausted", "rounds": rounds, "retargets": retargets,
                    "point": best, "per_seed": per, "verdict": v, "log": log,
                    "evaluated": list(seen.values())}
        # Step 5: one local-model step moving the 10-seed means onto mu.
        pts = [(p, s) for p, s in seen.values() if s is not None]
        a, J, _ = fit_local(pts, best)
        x0 = to_coords(best)
        mean = {k: float(np.mean([per[s][k] for s in per])) for k in STATS}
        # Shift the model so that it predicts the 10-seed mean at x0, then solve.
        a10 = a + (np.array([mean[k] for k in STATS]) - (a + J @ x0))
        xs = solve_step(a10, J, x0, {k: b[k]["mu"] for k in STATS}, keys,
                        mu_secondary=b["silent"]["mu"] if "silent" not in keys else None)
        best = from_coords(xs)
        retargets += 1
        log.append({"kind": "retarget", "retargets": retargets, "new_point": best})


# ---------------------------------------------------------------- WO1

def tconv(m, window=WO1_WINDOW, n_plateau=WO1_PLATEAU, tol=WO1_TOL, mode="both"):
    """WO1's convergence time of one measure (Stage 2 step 5).
    m: the measure per window (None/NaN allowed). Plateau P: median of the
    last n_plateau windows. T_conv: the start (in steps) of the first window
    after which every window satisfies the criterion:
      mode 'both'  |m_w - P| <= tol P   (the plan's "within 10% of its plateau")
      mode 'upper' m_w <= (1 + tol) P   (decayed to within 10% above it)
    If even the last window fails, T_conv is None (never). A NaN window
    fails. Returns (T_conv, P)."""
    x = np.array([np.nan if v is None else v for v in m], dtype=float)
    if len(x) < n_plateau:
        raise ValueError("fewer windows than the plateau length")
    P = float(np.median(x[-n_plateau:]))
    if not math.isfinite(P):
        return None, P
    ok = (np.abs(x - P) <= tol * P) if mode == "both" else (x <= (1 + tol) * P)
    ok &= np.isfinite(x)
    if not ok[-1]:
        return None, P
    w = len(x)
    while w > 0 and ok[w - 1]:
        w -= 1
    return w * window, P


def wo1_verdict(wo1_jsons, washout=LENGTHS["washout"], n_plateau=WO1_PLATEAU, tol=WO1_TOL):
    """Per seed and measure: T_conv under both readings and the plateau.
    Pass if T_conv under the one-sided reading (mode 'upper': at most 10%
    above the plateau) <= washout for every seed and measure; the two-sided
    reading (mode 'both', the plan's wording before 2026-12-28) is reported
    alongside and decides nothing. User, gate G0, 2026-12-28: "Use the
    one-sided reading for pass/fail, but record the two-sided reading as
    well" (DEBT TD5)."""
    rows, ok_all = [], True
    for j in wo1_jsons:
        w = j["wo1"]
        for meas in ("rate", "V", "y"):
            t, P = tconv(w[meas], w["window"], n_plateau, tol, "upper")
            tb, _ = tconv(w[meas], w["window"], n_plateau, tol, "both")
            ok = t is not None and t <= washout
            ok_all &= ok
            rows.append({"seed": j["seed"], "measure": meas, "T_conv": t, "T_conv_two_sided": tb,
                         "plateau": P, "pass": ok})
    return {"rows": rows, "pass": ok_all, "washout": washout, "tol": tol, "n_plateau": n_plateau,
            "pass_reading": "one-sided (at most tol above the plateau)"}


# ---------------------------------------------------------------- configs

def cfg_text(alpha, p, lam="auto", header=(), lengths=LENGTHS, fault_fracs="0"):
    """A Mackey-Glass config for (alpha, knobs). Values exact (17 digits);
    the lengths written explicitly so the config doesn't depend on code
    defaults. header: comment lines (without '#')."""
    lines = [f"# {h}" if h else "#" for h in header]
    lines += [f"alpha = {alpha:.17g}",
              f"bias = {p['bias']:.17g}",
              f"input_strength = {p['input_strength']:.17g}",
              f"spectral_radius = {p['spectral_radius']:.17g}"]
    lines += [f"{k} = {v}" for k, v in lengths.items()]
    lines += [f"lambda = {lam}", f"fault_fracs = {fault_fracs}"]
    return "\n".join(lines) + "\n"


def read_cfg_knobs(path):
    kv = {}
    for line in open(path):
        line = line.split("#", 1)[0].strip()
        if "=" in line:
            k, v = (s.strip() for s in line.split("=", 1))
            kv[k] = v
    return float(kv["alpha"]), {k: float(kv[k]) for k in KNOBS}, kv


def load_json(path):
    try:
        with open(path) as f:
            return json.load(f)
    except (OSError, ValueError) as e:
        raise BadRun(f"{path}: {e}")
