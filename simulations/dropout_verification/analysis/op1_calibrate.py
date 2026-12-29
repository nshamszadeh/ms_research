#!/usr/bin/env python3
"""OP1 calibration by method D, Mackey-Glass (simulation_plan.md §5.2).

Each stage is one subcommand and stops at its gate; the user runs the next
one after the gate (handoffs/HANDOFF_calibration_method_D.md). Resumable:
every run JSON that exists is reused (analysis/op1_runner.py), the search
resumes from its journal (analysis/op1_search.py).

  stage1  --out ROOT                       reference search, local grid, tie-break
  stage2  --out ROOT                       reference on the calibration seeds,
                                           lambda, bands, reported measures, WO1;
                                           prints what gate G2 shows
  stage3  --out ROOT --alpha A --start CFG [--mean-condition on|off]
                                           match one order; writes
                                           experiments/mackey_glass/alpha_<A>.cfg
  activity --out ROOT --alpha A [--points ...]
                                           R5's early check: mean rate and
                                           silent fraction only; NRMSE withheld

ROOT is the results folder (results/op1/mackey_glass/ on ORCA). Exit codes:
0 done; 3 stop for the user (F1, F3b, F6, F9, all tie-break candidates
non-stationary); 1 error.

Every PROPOSED number (op1_lib.py) is an option here and is written into the
stage summaries. Never selects on test NRMSE.
"""
import argparse
import hashlib
import json
import math
import os
import sys
import time

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import op1_lib as L                      # noqa: E402
from op1_runner import Runner            # noqa: E402

SIM = os.path.dirname(HERE)
BUILD = os.path.join(SIM, "build")
EXPERIMENTS = os.path.join(SIM, "experiments", "mackey_glass")
BASELINES = {"persistence": 0.819, "best memoryless": 0.732, "linear on 4 past values": 0.198}


def pname(p):
    """File stem for a knob setting: a hash of its exact values."""
    return "p" + hashlib.sha1(repr(L.key_of(p)).encode()).hexdigest()[:12]


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.exists(path):
        if open(path).read() != text:
            raise SystemExit(f"{path} exists with different content; refusing to overwrite")
        return
    with open(path, "w") as f:
        f.write(text)


def dump(path, obj):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(obj, f, indent=1, default=float)


def provenance(args):
    from op1_search import optuna_version
    return {"time_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "argv": sys.argv,
            "options": vars(args), "optuna": optuna_version(), "numpy": np.__version__,
            "python": sys.version.split()[0], "host": os.uname().nodename}


def run_check(d):
    L.validation_table(d)          # raises BadRun on a failed / non-finite NRMSE


def op2_check(d):
    L.stats_from_op2(d)


class Stage:
    def __init__(self, args):
        self.a = args
        self.root = os.path.abspath(args.out)
        self.R = Runner(self.root, args.build, args.jobs)

    def cfg(self, sub, alpha, p, lam="auto", header=()):
        rel = os.path.join(sub, pname(p) + ".cfg")
        write(os.path.join(self.root, rel), L.cfg_text(alpha, p, lam, header))
        return rel

    def mg_runs(self, sub, alpha, pts, seeds):
        """mg_run (lambda = auto) for every (point, seed); dict key -> {seed: json|None}."""
        jobs, idx = [], []
        for p in pts:
            c = self.cfg(sub, alpha, p)
            for s in seeds:
                jobs.append(dict(prog="mg_run", cfg_rel=c, seed=s,
                                 out_rel=c[:-4] + f"_s{s}_run.json", check=run_check))
                idx.append((L.key_of(p), s))
        out = {}
        for (k, s), d in zip(idx, self.R.many(jobs)):
            out.setdefault(k, {})[s] = d
        return out

    def op2_runs(self, sub, alpha, jobs_ps):
        jobs = []
        for p, s in jobs_ps:
            c = self.cfg(sub, alpha, p)
            jobs.append(dict(prog="mg_op2", cfg_rel=c, seed=s,
                             out_rel=c[:-4] + f"_s{s}_op2.json", check=op2_check))
        return self.R.many(jobs)


def objective_of(runs):
    if any(d is None for d in runs.values()):
        return None
    try:
        return L.pooled_objective(list(runs.values()))
    except (L.BadRun, ValueError):
        return None


# ---------------------------------------------------------------- Stage 1

def stage1(args):
    import op1_search as S
    st = Stage(args)
    seeds = tuple(args.search_seeds)
    sub = "stage1/trials"
    evaluated = {}

    def evaluate_batch(b, plist):
        res = st.mg_runs(sub, 1.0, plist, seeds)
        vals = []
        for p in plist:
            o = objective_of(res[L.key_of(p)])
            evaluated[L.key_of(p)] = {"params": p, "objective": o}
            vals.append(None if o is None else o["value"])
        print(f"batch {b}: {sum(v is not None for v in vals)}/{len(vals)} trials valued; "
              f"best in this batch {min((v for v in vals if v is not None), default=float('nan')):.4f}", flush=True)
        return vals

    ranges = stage1_ranges(args.range)
    journal = os.path.join(st.root, "stage1", "stage1.journal")
    os.makedirs(os.path.dirname(journal), exist_ok=True)
    imported = None
    if args.import_trials:                            # fallback F1: widened search
        src = os.path.abspath(args.import_trials)
        if os.path.commonpath([src, st.root]) == st.root:
            raise SystemExit("--import-trials must come from another results folder (it is never modified)")
        old = json.load(open(src))
        if tuple(old["seeds"]) != seeds:
            raise SystemExit(f"imported search used seeds {old['seeds']}, this one {list(seeds)}")
        n = S.import_trials(journal, "op1_stage1_mg", ranges, old["trials"], src)
        imported = {"from": src, "sha1": hashlib.sha1(open(src, "rb").read()).hexdigest(),
                    "n_imported": n, "their_ranges": old["ranges"]}
        print(f"imported {n} trials from {src}; ranges now {ranges}", flush=True)
    study = S.search(journal, "op1_stage1_mg", ranges, evaluate_batch, seed=args.sampler_seed,
                     batch=args.batch, n_batches=args.batches, n_startup=args.n_startup,
                     enqueue=None if args.no_enqueue else L.PROBE_POINT)
    recs = S.trial_records(study)
    for r in recs:                                    # objectives of trials evaluated earlier
        k = L.key_of(r["params"])
        if k not in evaluated and "imported" not in r:   # imported: runs live in the source folder
            evaluated[k] = {"params": r["params"], "objective": objective_of(st.mg_runs(sub, 1.0, [r["params"]], seeds)[k])}
    valued = [r for r in recs if r["value"] is not None]
    if not valued:
        raise SystemExit("no trial has a value")
    best = min(valued, key=lambda r: r["value"])
    summary = {"stage": 1, "provenance": provenance(args), "seeds": seeds,
               "ranges": ranges, "imported": imported, "n_trials": len(recs), "n_failed": len(recs) - len(valued),
               "trials": recs, "best_trial": best, "runner_failures": st.R.failures,
               "objective_spread": L.spread_summary([r["value"] for r in recs])}
    hits = L.edge_hits(best["params"], ranges, args.edge_frac)
    summary["edge_hits"] = hits
    print(f"\nbest trial {best['number']}: {fmt(best['params'])}, pooled validation NRMSE {best['value']:.4f}")
    if hits:
        summary["stop"] = "F1"
        dump(os.path.join(st.root, "stage1", "stage1_summary.json"), summary)
        print("F1: the best trial is at a range edge; stop and ask the user:")
        for k, side, pos in hits:
            print(f"  {k} near its {side} end (position {pos:.3f} of the range)")
        return 3

    grid = L.local_grid(best["params"], args.grid_factor, args.grid_dbias)
    gres = st.mg_runs("stage1/grid", 1.0, grid, seeds)
    gpts = []
    for p in grid:
        o = objective_of(gres[L.key_of(p)])
        gpts.append({"params": p, "value": None if o is None else o["value"], "objective": o, "from": "grid"})
    gv = [g["value"] for g in gpts if g["value"] is not None]
    flat = {"best_trial_value": best["value"], "grid_min": min(gv) if gv else None,
            "grid_max": max(gv) if gv else None,
            "grid_within_5pct_of_best": sum(v <= best["value"] * 1.05 for v in gv),
            "grid_failed": len(gpts) - len(gv)}
    summary["local_grid"] = gpts
    summary["flatness"] = flat
    print(f"local grid: {len(gv)}/27 valued, range {flat['grid_min']:.4f}-{flat['grid_max']:.4f}; "
          f"{flat['grid_within_5pct_of_best']} within 5% of the best trial")

    allpts = [{"params": r["params"], "value": r["value"], "from": f"trial {r['number']}"} for r in valued]
    allpts += [g for g in gpts if g["value"] is not None]
    cands = L.tie_candidates(allpts, args.tie_frac, args.tie_max)
    o2 = st.op2_runs("stage1/tiebreak", 1.0, [(c["params"], seeds[0]) for c in cands])
    for c, d in zip(cands, o2):
        s = L.stats_from_op2(d) if d is not None else None
        c["G"] = s["G"] if s else None
        c["op3"] = s["op3"] if s else None
        c["rate"] = s["rate"] if s else None
        c["silent"] = s["silent"] if s else None
    choice, dropped = L.tie_choose(cands)
    groups = L.regions([c["params"] for c in cands])
    summary["tie_break"] = {"candidates": cands, "dropped": dropped, "choice": choice,
                            "regions": groups, "op2_seed": seeds[0]}
    print(f"tie-break: {len(cands)} candidates within {args.tie_frac:.0%} of the best; "
          f"{len(dropped)} dropped (non-stationary or failed); {len(groups)} region(s)")
    for c in cands:
        print(f"  {c['from']:<10} {fmt(c['params'])}  NRMSE {c['value']:.4f}  G {c['G']}  OP3 {c['op3']}")
    if choice is None:
        summary["stop"] = "every tie-break candidate fails OP3"
        dump(os.path.join(st.root, "stage1", "stage1_summary.json"), summary)
        print("STOP: every candidate fails OP3 (plan §5.2, Stage 1 step 4)")
        return 3
    ref = os.path.join(st.root, "reference", "alpha_1_reference.cfg")
    write(ref, L.cfg_text(1.0, choice["params"], "auto", header=[
        "OP1 method D, Mackey-Glass: the alpha = 1 reference (Stage 1)",
        f"chosen from {choice['from']}, pooled validation NRMSE {choice['value']:.6g} on seeds {list(seeds)}",
        f"tie-break: lowest G among {len(cands) - len(dropped)} stationary candidates; G {choice['G']:.6g} (seed {seeds[0]})",
        "lambda = auto here; Stage 2 fixes it"]))
    summary["reference_cfg"] = os.path.relpath(ref, st.root)
    dump(os.path.join(st.root, "stage1", "stage1_summary.json"), summary)
    print(f"\nreference: {fmt(choice['params'])} -> {summary['reference_cfg']}")
    return 0


def stage1_ranges(overrides):
    """L.RANGES with each `KNOB=LO,HI` override applied (fallback F1: widening
    needs the user's approval). Keeps each knob's log/linear scale."""
    ranges = dict(L.RANGES)
    for o in overrides or ():
        k, _, v = o.partition("=")
        if k not in ranges:
            raise SystemExit(f"--range: unknown knob {k!r}")
        lo, hi = (float(x) for x in v.split(","))
        log = ranges[k][2]
        if not (lo < hi and (lo > 0 or not log)):
            raise SystemExit(f"--range {o}: need lo < hi (and lo > 0 for a log-scaled knob)")
        ranges[k] = (lo, hi, log)
    return ranges


def fmt(p):
    return f"sr {p['spectral_radius']:.4g}, input {p['input_strength']:.4g}, bias {p['bias']:.4g}"


# ---------------------------------------------------------------- Stage 2

def stage2(args):
    import score_activity_rules as SAR
    st = Stage(args)
    ref = os.path.join(st.root, "reference", "alpha_1_reference.cfg")
    alpha, p, _ = L.read_cfg_knobs(ref)
    seeds = tuple(args.cal_seeds)
    runs = st.mg_runs("stage2", alpha, [p], seeds)[L.key_of(p)]
    o2 = dict(zip(seeds, st.op2_runs("stage2", alpha, [(p, s) for s in seeds])))
    bad = [s for s in seeds if runs[s] is None or o2[s] is None]
    if bad:
        print(f"runs failed at seeds {bad}: see the .failed files; stop")
        return 1
    pooled = L.pooled_objective([runs[s] for s in seeds])
    lam = pooled["lambda"]
    per, agree = {}, []
    for s in seeds:
        x = L.stats_from_run(runs[s])
        y = L.stats_from_op2(o2[s])
        per[s] = {"rate": x["rate"], "silent": x["silent"], "G": y["G"], "op3": y["op3"]}
        # mg_run writes mean_rate with 6 significant digits (%.6g) and
        # frac_silent with 4 decimals (exact for N = 400); mg_op2's per-neuron
        # rates have 10. So "agree" means: same reservoir, same silent
        # fraction, and mean rates equal to mg_run's printed precision.
        rel = abs(x["rate"] - y["rate"]) / max(abs(y["rate"]), 1e-300)
        agree.append({"seed": s, "rate_run": x["rate"], "rate_op2": y["rate"], "rate_rel_diff": rel,
                      "silent_run": x["silent"], "silent_op2": y["silent"],
                      "same_hash": runs[s]["reservoir_hash"] == o2[s]["reservoir_hash"],
                      "agree": (rel <= 5e-6 and abs(x["silent"] - y["silent"]) < 1e-9
                                and runs[s]["reservoir_hash"] == o2[s]["reservoir_hash"])})
    b = L.bands(list(per.values()), L.STATS, args.k_sigma)
    v = L.verdicts(per, b)
    cfg_rel = os.path.relpath(os.path.join(st.root, "stage2", pname(p) + ".cfg"), st.root)
    measures = []
    for s in seeds:
        m = SAR.measures(os.path.join(st.root, cfg_rel[:-4] + f"_s{s}_op2.json"), st.root)
        o = o2[s]["op2"]
        m.update(frac_active_gamma_ok=o["frac_active_gamma_ok"], g0_GDC_variants=o["td9_variants"],
                 mean_driven_of_active=m["mean_driven"] / max(1e-300, 1 - m["silent"]))
        measures.append(m)
    nrmse = {s: {"validation_pooled_lambda": pooled["per_seed"][s],
                 "validation_own_min": pooled["per_seed_own_min"][s],
                 "test_at_own_lambda": runs[s]["results"][0]["nrmse"]} for s in seeds}

    fixed = os.path.join(st.root, "reference", "alpha_1_reference_fixed.cfg")
    write(fixed, L.cfg_text(alpha, p, f"{lam:.0e}", header=[
        "OP1 method D, Mackey-Glass: the alpha = 1 reference with the pooled lambda (Stage 2 step 2)",
        f"lambda pooled over seeds {list(seeds)} (mg_pick_lambda.py rule)"]))
    wseeds = tuple(args.wo1_seeds)
    wjobs = [dict(prog="mg_wo1", cfg_rel=os.path.relpath(fixed, st.root), seed=s,
                  out_rel=f"stage2/wo1_s{s}.json", extra=(args.wo1_window,)) for s in wseeds]
    wj = st.R.many(wjobs)
    wv = L.wo1_verdict([j for j in wj if j is not None], L.LENGTHS["washout"], args.wo1_plateau, args.wo1_tol) \
        if all(j is not None for j in wj) else {"pass": False, "rows": [], "note": "WO1 runs failed"}

    s1 = json.load(open(os.path.join(st.root, "stage1", "stage1_summary.json")))
    vals = [t["value"] for t in s1["trials"]] + [g["value"] for g in s1.get("local_grid", [])]
    f6 = {"mean_driven_of_active_by_seed": {m["seed"]: m["mean_driven_of_active"] for m in measures},
          "op2_acceptance_by_seed": {m["seed"]: m["frac_active_gamma_ok"] for m in measures}}
    mostly_mean = [s for s, x in f6["mean_driven_of_active_by_seed"].items() if x > 0.5]
    accept_miss = [s for s, x in f6["op2_acceptance_by_seed"].items() if x < 0.8]
    summary = {"stage": 2, "provenance": provenance(args), "reference_cfg": "reference/alpha_1_reference.cfg",
               "reference_fixed_cfg": os.path.relpath(fixed, st.root), "knobs": p, "seeds": seeds,
               "lambda": lam, "lambda_at_grid_edge_F5": pooled["lambda_at_grid_edge"],
               "pooled_validation": pooled["value"], "nrmse": nrmse, "per_seed": per,
               "activity_sources_agree": agree, "bands": b, "self_check": v,
               "k_sigma": args.k_sigma, "floors": L.FLOORS, "measures": measures,
               "F6": {**f6, "seeds_mostly_mean_driven": mostly_mean, "seeds_missing_acceptance_F8": accept_miss},
               "wo1": wv, "wo1_seeds": wseeds,
               "gate_G2_shows": {"stage1_spread": L.spread_summary(vals), "baselines": BASELINES},
               "runner_failures": st.R.failures}
    dump(os.path.join(st.root, "stage2", "stage2_summary.json"), summary)

    print(f"reference {fmt(p)}; lambda {lam:.0e}{'  (F5: at the grid edge)' if pooled['lambda_at_grid_edge'] else ''}")
    print(f"pooled validation NRMSE {pooled['value']:.4f}")
    print("seed   val(pooled lambda)  test   rate     silent  G       OP3")
    for s in seeds:
        print(f"{s}  {nrmse[s]['validation_pooled_lambda']:.4f}              {nrmse[s]['test_at_own_lambda']:.4f} "
              f"{per[s]['rate']:.5f}  {per[s]['silent']:.4f}  {per[s]['G']:.4f}  {per[s]['op3']}")
    for k in L.STATS:
        print(f"band {k}: mu {b[k]['mu']:.6g} sigma {b[k]['sigma']:.4g} h {b[k]['h']:.4g}"
              f"{' (floor)' if b[k]['floor_binding'] else ''}")
    print("reference seeds inside their own bands: " + ("all" if v["per_seed_pass"] else "NO"))
    for m in v["misses"]:
        print("  miss: " + m)
    da = [a for a in agree if not a["agree"]]
    print(f"mg_run and mg_op2 activity agree on every seed (largest relative rate difference "
          f"{max(a['rate_rel_diff'] for a in agree):.1e}, mg_run prints 6 digits)" if not da
          else f"activity sources DIFFER: {da}")
    print(f"WO1: {'pass' if wv['pass'] else 'FAIL'}")
    for r in wv["rows"]:
        print(f"  seed {r['seed']} {r['measure']:<4} T_conv {r['T_conv']} (one-sided, decides; two-sided {r['T_conv_two_sided']}),"
              f" plateau {r['plateau']:.4g}  {'pass' if r['pass'] else 'FAIL'}")
    stop = []
    if mostly_mean or accept_miss:
        stop.append("F6")
        print(f"F6: mostly mean-driven at seeds {mostly_mean}; OP2 acceptance < 80% at seeds {accept_miss}")
    if not wv["pass"]:
        stop.append("F9")
        print("F9: WO1 fails; stop and ask the user")
    print("Gate G2: the user reviews this before any matching.")
    return 3 if stop else 0


# ---------------------------------------------------------------- Stage 3

def stage3(args):
    st = Stage(args)
    s2 = json.load(open(os.path.join(st.root, "stage2", "stage2_summary.json")))
    b = s2["bands"]
    alpha = args.alpha
    a0, start, _ = L.read_cfg_knobs(args.start)
    if args.start_scale == "dc":
        start = {k: v * L.gdc(a0) / L.gdc(alpha) for k, v in start.items()}
    seeds = tuple(args.cal_seeds)
    sub = f"stage3/a{alpha:g}"

    def evaluate(jobs):
        out = st.op2_runs(sub, alpha, jobs)
        return [L.stats_from_op2(d) if d is not None else None for d in out]

    attempts = []
    keys = L.STATS
    res = L.match_order(evaluate, start, b, seed0=seeds[0], seeds=seeds, keys=keys,
                        mean_condition=args.mean_condition == "on", cap=args.cap,
                        max_retarget=args.max_retarget)
    attempts.append({"keys": keys, "status": res["status"]})
    fallback = None
    if res["status"] != "matched":
        fallback = "F3a"
        p0 = res.get("point") or res.get("best") or start
        keys = ("rate", "G")
        res = L.match_order(evaluate, p0, b, seed0=seeds[0], seeds=seeds, keys=keys,
                            mean_condition=args.mean_condition == "on", cap=args.cap,
                            max_retarget=args.max_retarget)
        attempts.append({"keys": keys, "status": res["status"]})
    summary = {"stage": 3, "alpha": alpha, "provenance": provenance(args), "start": start,
               "start_cfg": args.start, "mean_condition": args.mean_condition, "attempts": attempts,
               "fallback": fallback, "result": {k: v for k, v in res.items() if k != "evaluated"},
               "n_evaluated_seed0": len(res.get("evaluated", [])), "runner_failures": st.R.failures}
    if res["status"] != "matched":
        summary["stop"] = "F3b"
        dump(os.path.join(st.root, sub, "stage3_summary.json"), summary)
        print(f"alpha {alpha:g}: no match after F3a ({res['status']}). F3b: stop and ask the user.")
        return 3
    p = res["point"]
    v = res["verdict"]
    per = res["per_seed"]
    v_all = L.verdicts(per, b, L.STATS)               # both verdicts, all three statistics, reported
    runs = st.mg_runs(sub, alpha, [p], seeds)[L.key_of(p)]
    if any(d is None for d in runs.values()):
        dump(os.path.join(st.root, sub, "stage3_summary.json"), summary)
        print("lambda runs failed; stop")
        return 1
    pooled = L.pooled_objective([runs[s] for s in seeds])
    lam = pooled["lambda"]
    label = "D" if fallback is None else "D-partial"
    hdr = [f"OP1 method {label}, Mackey-Glass, alpha = {alpha:g} (plan §5.2, Stage 3)",
           f"reference: {s2['reference_fixed_cfg']} ({fmt(s2['knobs'])})",
           "targets (mu) and bands (h): " + "; ".join(f"{k} {b[k]['mu']:.6g} +- {b[k]['h']:.4g}" for k in L.STATS),
           f"matched statistics: {', '.join(keys)}; fallback: {fallback or 'none'}",
           f"mean-level switch during matching: {args.mean_condition}; verdict per seed: "
           f"{'pass' if v_all['per_seed_pass'] else 'FAIL'}; with the mean-level condition: "
           f"{'pass' if v_all['with_mean_pass'] else 'FAIL'}",
           f"rounds {res['rounds']}, retargets {res['retargets']}; start {args.start} (scale {args.start_scale})",
           f"lambda {lam:.0e} pooled over seeds {list(seeds)}{' (F5: grid edge)' if pooled['lambda_at_grid_edge'] else ''}",
           f"Mackey-Glass gate: {args.gate_note}",
           "achieved per seed (rate, silent, G, OP3):"]
    hdr += [f"  {r['seed']}: {r['rate']:.6g}, {r['silent']:.4f}, {r['G']:.6g}, {r['op3']}" for r in v_all["rows"]]
    hdr += ["misses: " + ("none" if not v_all["misses"] else "")] + [f"  {m}" for m in v_all["misses"]]
    text = L.cfg_text(alpha, p, f"{lam:.0e}", header=hdr)
    out = os.path.join(args.experiments, f"alpha_{alpha:g}.cfg")
    write(out, text)
    summary.update(point=p, lambda_=lam, verdict_matched_keys=v, verdict_all=v_all, label=label,
                   config=out, validation=pooled["value"],
                   test_nrmse={s: runs[s]["results"][0]["nrmse"] for s in seeds})
    dump(os.path.join(st.root, sub, "stage3_summary.json"), summary)
    print(f"alpha {alpha:g}: {label} match at {fmt(p)} after {res['rounds']} rounds, "
          f"{res['retargets']} retargets; per seed {'pass' if v_all['per_seed_pass'] else 'FAIL'}, "
          f"with mean condition {'pass' if v_all['with_mean_pass'] else 'FAIL'} -> {out}")
    for m in v_all["misses"] + v_all["mean_misses"]:
        print("  miss: " + m)
    return 0


# ---------------------------------------------------------------- R5 activity check

def activity(args):
    st = Stage(args)
    pts = [dict(zip(L.KNOBS, map(float, s.split(",")))) for s in args.points]
    res = st.mg_runs(f"activity/a{args.alpha:g}", args.alpha, pts, args.seeds)
    rows = []
    print(f"alpha {args.alpha:g}: activity only (NRMSE withheld until gate G2)")
    for p in pts:
        for s, d in res[L.key_of(p)].items():
            x = L.stats_from_run(d) if d is not None else None
            rows.append({"point": p, "seed": s, **(x or {"failed": True})})
            print(f"  {fmt(p)} seed {s}: " + (f"rate {x['rate']:.5f}, silent {x['silent']:.4f}" if x else "failed"))
    dump(os.path.join(st.root, f"activity/a{args.alpha:g}/activity_summary.json"),
         {"provenance": provenance(args), "rows": rows, "note": "NRMSE not reported (plan §5.2, Gate G2)"})
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    for name in ("stage1", "stage2", "stage3", "activity"):
        q = sp.add_parser(name)
        q.add_argument("--out", required=True)
        q.add_argument("--build", default=BUILD)
        q.add_argument("--jobs", type=int, default=60)
        q.add_argument("--cal-seeds", type=int, nargs="+", default=list(L.CAL_SEEDS))
        q.add_argument("--k-sigma", type=float, default=L.K_SIGMA)
    s1 = sp.choices["stage1"]
    s1.add_argument("--search-seeds", type=int, nargs="+", default=list(L.SEARCH_SEEDS))
    s1.add_argument("--sampler-seed", type=int, default=20261222)
    s1.add_argument("--batch", type=int, default=20)
    s1.add_argument("--batches", type=int, default=L.N_BATCHES)
    s1.add_argument("--n-startup", type=int, default=L.N_STARTUP)
    s1.add_argument("--no-enqueue", action="store_true")
    s1.add_argument("--edge-frac", type=float, default=L.EDGE_FRAC)
    s1.add_argument("--grid-factor", type=float, default=L.GRID_FACTOR)
    s1.add_argument("--grid-dbias", type=float, default=L.GRID_DBIAS)
    s1.add_argument("--tie-frac", type=float, default=L.TIE_FRAC)
    s1.add_argument("--tie-max", type=int, default=L.TIE_MAX)
    s1.add_argument("--range", action="append", metavar="KNOB=LO,HI",
                    help="F1: replace one knob's search range (user-approved widening)")
    s1.add_argument("--import-trials", metavar="STAGE1_SUMMARY",
                    help="F1: start a new search from an earlier one's trials (its stage1_summary.json, "
                         "in another results folder; read only)")
    s2 = sp.choices["stage2"]
    s2.add_argument("--wo1-seeds", type=int, nargs="+", default=list(L.SEARCH_SEEDS))
    s2.add_argument("--wo1-window", type=int, default=L.WO1_WINDOW)
    s2.add_argument("--wo1-plateau", type=int, default=L.WO1_PLATEAU)
    s2.add_argument("--wo1-tol", type=float, default=L.WO1_TOL)
    s3 = sp.choices["stage3"]
    s3.add_argument("--alpha", type=float, required=True)
    s3.add_argument("--start", required=True, help="previous order's calibrated config, or the reference")
    s3.add_argument("--start-scale", choices=("none", "dc"), default="none")
    s3.add_argument("--mean-condition", choices=("on", "off"), default="off")
    s3.add_argument("--cap", type=int, default=L.ROUND_CAP)
    s3.add_argument("--max-retarget", type=int, default=L.MAX_RETARGET)
    s3.add_argument("--experiments", default=EXPERIMENTS)
    s3.add_argument("--gate-note", default="not yet set (gate G2)")
    s4 = sp.choices["activity"]
    s4.add_argument("--alpha", type=float, required=True)
    s4.add_argument("--points", nargs="+", required=True, help="sr,input,bias in this order's units")
    s4.add_argument("--seeds", type=int, nargs="+", default=[10001])
    args = ap.parse_args()
    return {"stage1": stage1, "stage2": stage2, "stage3": stage3, "activity": activity}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
