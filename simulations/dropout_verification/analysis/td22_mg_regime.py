#!/usr/bin/env python3
"""DEBT TD22: two measurements on Mackey-Glass's Stage 1 (viability study,
handoffs/HANDOFF_narma_viability.md, steps 1 and 8). Not calibration: no
config from here becomes a reference, and nothing here is an OP1 result.

regime   mg_op2 at alpha = 1 on a sample of Stage 1 trials, seeds 10001-10003,
         and V4's measures from score_activity_rules.measures(). The sample
         (rule fixed before any run, user 2026-12-29):
           A  the rate-cap table's six bests (RESULTS "OP1 Stage 1": best
              pooled validation NRMSE among trials whose mean rate is at most
              the cap on every seed; caps 0.10 0.15 0.20 0.25 0.30 none);
           B  input_strength >= 16: the best trial in each bias band of width
              0.1 from -0.3 to 0.5 (8 bands);
           C  mean rate (mean of seeds) in [0.10, 0.15) and in [0.30, 0.36),
              crossed with input_strength < 2, [2, 8), >= 8: the best of each.
         Duplicates are run once. Validation NRMSE only (Stage 1's stored
         objective); test NRMSE is never read.

match    activity only (mean rate and silent fraction, mg_run's training
         window) at alpha = 0.3 and 0.1, for two alpha = 1 reference points:
           best   Stage 1's best trial (rate cap none);
           cap15  the best trial with mean rate <= 0.15 on every seed.
         Bands: method D item 3 (op1_lib.bands; mu +- max(3 sigma, floor),
         floors 2% of mu for the rate, 0.005 for the silent fraction), mu and
         sigma from the reference's three Stage 1 runs.
         Pass 1 (V6 as agreed in TD22): 27 points around the DC-normalized
         start (alpha = 1 knobs x G_DC(1)/G_DC(alpha)): spectral_radius x
         0.25, 0.5, 1; input_strength x 0.5, 1, 2; bias (alpha = 1 units)
         -0.1, 0, +0.1, then x the same scale.
         Pass 2 (extra, reported apart from V6): if no pass-1 point is inside
         the bands on every seed, 27 points around the pass-1 point with the
         smallest worst-seed distance: x 2^-0.5, 1, 2^0.5 on spectral_radius and
         input_strength, bias +-0.05 (alpha = 1 units, x scale).
         mg_run writes NRMSE into its JSON regardless; this script never reads
         it at alpha < 1 (G2 rule), and the summary holds activity only.

Usage:
  td22_mg_regime.py select --stage1 DIR            (prints the sample; no runs)
  td22_mg_regime.py regime --stage1 DIR --out DIR [--jobs 60]
  td22_mg_regime.py match  --stage1 DIR --out DIR [--jobs 60] [--dry]
Options: --sim DIR (simulation folder holding analysis/ and build/; default
the folder above this script).
"""
import argparse
import hashlib
import json
import math
import os
import sys
import time

import numpy as np

SEEDS = (10001, 10002, 10003)
CAPS = (0.10, 0.15, 0.20, 0.25, 0.30, None)
B_BANDS = [(round(-0.3 + 0.1 * i, 1), round(-0.2 + 0.1 * i, 1)) for i in range(8)]
C_RATE = [(0.10, 0.15), (0.30, 0.36)]
C_INP = [(0.0, 2.0), (2.0, 8.0), (8.0, math.inf)]
ALPHAS = (0.3, 0.1)
P1_SR, P1_INP, P1_DB = (0.25, 0.5, 1.0), (0.5, 1.0, 2.0), (-0.1, 0.0, 0.1)
R2 = 2 ** 0.5
P2_SR, P2_INP, P2_DB = (1 / R2, 1.0, R2), (1 / R2, 1.0, R2), (-0.05, 0.0, 0.05)
KEYS = ("rate", "silent")


def libs(sim):
    sys.path.insert(0, os.path.join(sim, "analysis"))
    import op1_lib as L
    from op1_probe import gdc
    from op1_runner import Runner
    import score_activity_rules as SAR
    return L, gdc, Runner, SAR


def pname(L, p):
    return "p" + hashlib.sha1(repr(L.key_of(p)).encode()).hexdigest()[:12]


def load_stage1(L, d):
    """Trials with pooled validation NRMSE and per-seed activity (mg_run)."""
    s = json.load(open(os.path.join(d, "stage1_summary.json")))
    out = []
    for t in s["trials"]:
        if t["state"] != "COMPLETE" or t["value"] is None:
            continue
        p = t["params"]
        stem = os.path.join(d, "trials", pname(L, p))
        act = {}
        for sd in SEEDS:
            a = json.load(open(f"{stem}_s{sd}_run.json"))["activity_train"]
            act[sd] = {"rate": float(a["mean_rate"]), "silent": float(a["frac_silent"])}
        out.append({"number": t["number"], "p": p, "value": float(t["value"]), "act": act,
                    "rate_mean": float(np.mean([act[x]["rate"] for x in SEEDS])),
                    "rate_max": max(act[x]["rate"] for x in SEEDS), "cfg": stem + ".cfg"})
    return out


def best(ts):
    return min(ts, key=lambda t: t["value"]) if ts else None


def select(trials):
    """The sample rule in the docstring. Returns [(label, trial)], deduplicated
    by trial number (first label kept, the others listed)."""
    picks = []
    for c in CAPS:
        picks.append((f"A cap {c if c is not None else 'none'}",
                      best([t for t in trials if c is None or t["rate_max"] <= c])))
    hi = [t for t in trials if t["p"]["input_strength"] >= 16]
    for lo, up in B_BANDS:
        last = up >= 0.5
        picks.append((f"B inp>=16 bias [{lo:+.1f},{up:+.1f}{']' if last else ')'}",
                      best([t for t in hi if lo <= t["p"]["bias"] < up or (last and t["p"]["bias"] == up)])))
    for rl, ru in C_RATE:
        for il, iu in C_INP:
            picks.append((f"C rate [{rl:.2f},{ru:.2f}) inp [{il:g},{iu:g})",
                          best([t for t in trials if rl <= t["rate_mean"] < ru
                                and il <= t["p"]["input_strength"] < iu])))
    seen, out = {}, []
    for lab, t in picks:
        if t is None:
            out.append((lab, None))
        elif t["number"] in seen:
            seen[t["number"]].append(lab)
        else:
            seen[t["number"]] = [lab]
            out.append((lab, t))
    return out, seen


def fmt(p):
    return (f"sr {p['spectral_radius']:.4g} inp {p['input_strength']:.4g} "
            f"bias {p['bias']:+.4f}")


def cmd_select(a, L):
    trials = load_stage1(L, a.stage1)
    picks, seen = select(trials)
    print(f"{len(trials)} trials; sample:")
    for lab, t in picks:
        if t is None:
            print(f"  {lab}: no trial")
        else:
            print(f"  {lab}: trial {t['number']} {fmt(t['p'])} val {t['value']:.4f} "
                  f"rate {t['rate_mean']:.3f} (also {', '.join(seen[t['number']][1:]) or '-'})")
    n = sum(1 for _, t in picks if t is not None)
    print(f"{n} distinct trials, {n * len(SEEDS)} mg_op2 runs")
    return trials, picks, seen


def cmd_regime(a, L, Runner, SAR):
    trials, picks, seen = cmd_select(a, L)
    root = os.path.abspath(a.out)
    os.makedirs(os.path.join(root, "regime"), exist_ok=True)
    jobs = []
    for _, t in picks:
        if t is None:
            continue
        rel = os.path.join("regime", os.path.basename(t["cfg"]))
        dst = os.path.join(root, rel)
        txt = open(t["cfg"]).read()
        if os.path.exists(dst) and open(dst).read() != txt:
            sys.exit(f"{dst} exists with different content")
        open(dst, "w").write(txt)
        for sd in SEEDS:
            jobs.append(dict(prog="mg_op2", cfg_rel=rel, seed=sd,
                             out_rel=rel[:-4] + f"_s{sd}_op2.json",
                             check=lambda d: L.stats_from_op2(d)))
    R = Runner(root, os.path.join(a.sim, "build"), a.jobs)
    t0 = time.time()
    res = R.many(jobs)
    rows = []
    for j, d in zip(jobs, res):
        if d is None:
            rows.append({"out": j["out_rel"], "failed": True})
            continue
        m = SAR.measures(os.path.join(root, j["out_rel"]), root)
        o = d["op2"]
        r, V = np.array(o["rate"]), np.array(o["Vbar"])
        act = r > 0
        m["mean_driven_of_active"] = float(np.mean(V[act] >= 1.0)) if act.any() else None
        m["mean_rate"] = float(r.mean())
        m["Vbar_median_active"] = float(np.median(V[act])) if act.any() else None
        rows.append(m)
    by_cfg = {}
    for _, t in picks:
        if t is not None:
            by_cfg[os.path.basename(t["cfg"])] = t
    for m in rows:
        if "file" in m:
            t = by_cfg[os.path.basename(m["file"]).rsplit("_s", 1)[0] + ".cfg"]
            m.update(trial=t["number"], labels=seen[t["number"]], val_pooled=t["value"])
    summ = {"what": "TD22 step 1: mg_op2 on Stage 1 trials (alpha = 1)", "seeds": SEEDS,
            "stage1": os.path.abspath(a.stage1), "n_runs": len(jobs),
            "failures": R.failures, "wall_s": time.time() - t0, "rows": rows}
    json.dump(summ, open(os.path.join(root, "regime_summary.json"), "w"), indent=1, default=float)
    print(f"\n{'trial':>5} {'seed':>5} {'val':>6} {'rate':>6} {'silent':>6} {'md_all':>6} "
          f"{'md_act':>6} {'medV':>6} {'cv':>5} {'c1':>6}  labels")
    for m in sorted((m for m in rows if "trial" in m), key=lambda m: (m["val_pooled"], m["seed"])):
        print(f"{m['trial']:>5} {m['seed']:>5} {m['val_pooled']:.4f} {m['mean_rate']:.4f} "
              f"{m['silent']:.4f} {m['mean_driven']:.3f}  {m['mean_driven_of_active']:.3f}  "
              f"{m['Vbar_median_active']:6.3f} {m['cv_mean']:.3f} {m['corr1']:+.3f}  "
              f"{'; '.join(m['labels'])}")
    print(f"failures: {len(R.failures)}; wall {time.time() - t0:.0f} s")


def grid(c, fs, fi, dbs, scale):
    return [{"spectral_radius": c["spectral_radius"] * x, "input_strength": c["input_strength"] * y,
             "bias": c["bias"] + db * scale} for x in fs for y in fi for db in dbs]


def cmd_match(a, L, gdc, Runner):
    trials = load_stage1(L, a.stage1)
    refs = {"best": best(trials), "cap15": best([t for t in trials if t["rate_max"] <= 0.15])}
    root = os.path.abspath(a.out)
    R = Runner(root, os.path.join(a.sim, "build"), a.jobs)

    def act_check(d):
        x = L.stats_from_run(d)
        if not all(math.isfinite(v) for v in x.values()):
            raise L.BadRun("non-finite activity")

    def evaluate(sub, alpha, pts):
        jobs, idx = [], []
        for p in pts:
            rel = os.path.join(sub, pname(L, p) + ".cfg")
            txt = L.cfg_text(alpha, p, lam="1e-2", header=(
                "TD22 viability study, activity only (G2 rule: NRMSE not read)",))
            dst = os.path.join(root, rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            if os.path.exists(dst) and open(dst).read() != txt:
                sys.exit(f"{dst} exists with different content")
            open(dst, "w").write(txt)
            for sd in SEEDS:
                jobs.append(dict(prog="mg_run", cfg_rel=rel, seed=sd,
                                 out_rel=rel[:-4] + f"_s{sd}_run.json", check=act_check))
                idx.append((L.key_of(p), sd))
        if a.dry:
            return None
        out = {}
        for (k, sd), d in zip(idx, R.many(jobs)):
            out.setdefault(k, {})[sd] = None if d is None else L.stats_from_run(d)
        return out

    def judge(pts, res, b):
        rows = []
        for p in pts:
            ps = res[L.key_of(p)]
            if any(v is None for v in ps.values()):
                rows.append({"p": p, "failed": True})
                continue
            v = L.verdicts(ps, b, keys=KEYS, need_op3=False)
            dmax = max(r["d"] for r in v["rows"])
            rows.append({"p": p, "per_seed": {s: ps[s] for s in SEEDS}, "d_worst": dmax,
                         "z": {r["seed"]: r["z"] for r in v["rows"]}, "pass": v["per_seed_pass"]})
        return rows

    summ = {"what": "TD22 step 8 (V6) for Mackey-Glass, activity only, alpha < 1", "seeds": SEEDS,
            "nrmse": "withheld (G2 rule): not read from any JSON", "refs": {}}
    t0 = time.time()
    if a.centre:
        # Extra pass (user 2026-12-29): one custom 27-point grid for one
        # reference and one order; centre in that order's config units,
        # bias offsets in alpha = 1 units (x scale), as in passes 1 and 2.
        ref = refs[a.ref]
        b = L.bands([ref["act"][s] for s in SEEDS], keys=KEYS)
        s = gdc(1.0) / gdc(a.alpha)
        sr, inp, bias = (float(v) for v in a.centre.split(","))
        c = {"spectral_radius": sr, "input_strength": inp, "bias": bias}
        f = lambda txt: tuple(float(v) for v in txt.split(","))
        pts = grid(c, f(a.sr_f), f(a.inp_f), f(a.db), s)
        sub = os.path.join("match", a.ref, f"a{a.alpha:g}", a.tag)
        res = evaluate(sub, a.alpha, pts)
        if a.dry:
            for p in pts:
                print("  ", fmt(p))
            return
        rows = [r for r in judge(pts, res, b) if "d_worst" in r]
        rows.sort(key=lambda r: r["d_worst"])
        out = {"what": f"TD22 V6 extra pass {a.tag}, activity only", "ref": a.ref, "alpha": a.alpha,
               "centre": c, "factors": [a.sr_f, a.inp_f, a.db], "bands": b, "rows": rows,
               "pass": any(r["pass"] for r in rows), "failures": R.failures,
               "nrmse": "withheld (G2 rule): not read from any JSON", "wall_s": time.time() - t0}
        json.dump(out, open(os.path.join(root, f"match_{a.ref}_a{a.alpha:g}_{a.tag}.json"), "w"),
                  indent=1, default=float)
        rates = [r["per_seed"][sd]["rate"] for r in rows for sd in SEEDS]
        sil = [r["per_seed"][sd]["silent"] for r in rows for sd in SEEDS]
        print(f"reference {a.ref}: rate mu {b['rate']['mu']:.4f} +-{b['rate']['h']:.4f}, "
              f"silent mu {b['silent']['mu']:.4f} +-{b['silent']['h']:.4f}")
        print(f"alpha {a.alpha:g} {a.tag}: {sum(r['pass'] for r in rows)} of {len(pts)} points inside the "
              f"bands on every seed; rate {min(rates):.4f}-{max(rates):.4f}, silent {min(sil):.4f}-{max(sil):.4f}")
        for r in rows:
            zz = "; ".join(f"{sd}: r {r['per_seed'][sd]['rate']:.4f} s {r['per_seed'][sd]['silent']:.4f}"
                           for sd in SEEDS)
            print(f"  d_worst {r['d_worst']:.2f} {'PASS' if r['pass'] else '    '} {fmt(r['p'])} ({zz})")
        print(f"failures: {len(R.failures)}; wall {time.time() - t0:.0f} s")
        return
    for rname, ref in refs.items():
        per = [ref["act"][s] for s in SEEDS]
        b = L.bands(per, keys=KEYS)
        S = {"trial": ref["number"], "p": ref["p"], "val_pooled_alpha1": ref["value"],
             "per_seed": ref["act"], "bands": b, "orders": {}}
        print(f"\n== reference {rname}: trial {ref['number']} {fmt(ref['p'])}")
        for k in KEYS:
            print(f"   {k}: mu {b[k]['mu']:.4f} sigma {b[k]['sigma']:.4f} band +-{b[k]['h']:.4f}"
                  f"{' (floor)' if b[k]['floor_binding'] else ''}")
        for alpha in ALPHAS:
            s = gdc(1.0) / gdc(alpha)
            c = {k: ref["p"][k] * s for k in L.KNOBS}
            sub = os.path.join("match", rname, f"a{alpha:g}")
            p1 = grid(c, P1_SR, P1_INP, P1_DB, s)
            r1 = evaluate(os.path.join(sub, "pass1"), alpha, p1)
            if a.dry:
                print(f"   alpha {alpha:g}: scale {s:.4f}, start {fmt(c)}; pass 1: 27 points, "
                      f"sr {min(q['spectral_radius'] for q in p1):.3g}-{max(q['spectral_radius'] for q in p1):.3g}, "
                      f"inp {min(q['input_strength'] for q in p1):.3g}-{max(q['input_strength'] for q in p1):.3g}, "
                      f"bias {min(q['bias'] for q in p1):+.3f}-{max(q['bias'] for q in p1):+.3f}")
                continue
            j1 = judge(p1, r1, b)
            O = {"scale": s, "start": c, "pass1": j1, "v6_pass": any(r.get("pass") for r in j1)}
            if not O["v6_pass"]:
                ok = [r for r in j1 if "d_worst" in r]
                near = min(ok, key=lambda r: r["d_worst"])["p"]
                p2 = grid(near, P2_SR, P2_INP, P2_DB, s)
                r2 = evaluate(os.path.join(sub, "pass2"), alpha, p2)
                O["pass2_centre"] = near
                O["pass2"] = judge(p2, r2, b)
                O["pass2_pass"] = any(r.get("pass") for r in O["pass2"])
            S["orders"][f"{alpha:g}"] = O
            for lab in ("pass1", "pass2"):
                if lab not in O:
                    continue
                rows = [r for r in O[lab] if "d_worst" in r]
                rows.sort(key=lambda r: r["d_worst"])
                rates = [r["per_seed"][sd]["rate"] for r in rows for sd in SEEDS]
                sil = [r["per_seed"][sd]["silent"] for r in rows for sd in SEEDS]
                print(f"   alpha {alpha:g} {lab}: {sum(r['pass'] for r in rows)} of {len(O[lab])} points "
                      f"inside the bands on every seed; rate range {min(rates):.4f}-{max(rates):.4f}, "
                      f"silent {min(sil):.4f}-{max(sil):.4f}")
                for r in rows[:3]:
                    zz = "; ".join(f"{sd}: z_rate {r['z'][sd]['rate']:+.2f} z_sil {r['z'][sd]['silent']:+.2f}"
                                   for sd in SEEDS)
                    print(f"      d_worst {r['d_worst']:.2f} at {fmt(r['p'])} ({zz})")
        summ["refs"][rname] = S
    if not a.dry:
        summ["failures"] = R.failures
        summ["wall_s"] = time.time() - t0
        json.dump(summ, open(os.path.join(root, "match_summary.json"), "w"), indent=1, default=float)
        print(f"failures: {len(R.failures)}; wall {time.time() - t0:.0f} s")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=("select", "regime", "match"))
    ap.add_argument("--stage1", required=True)
    ap.add_argument("--out")
    ap.add_argument("--jobs", type=int, default=60)
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--centre", help="match only: extra grid centre sr,inp,bias (order's config units)")
    ap.add_argument("--ref", default="best", choices=("best", "cap15"))
    ap.add_argument("--alpha", type=float, default=0.1)
    ap.add_argument("--sr-f", default="0.5,0.70710678118654757,1")
    ap.add_argument("--inp-f", default="0.5,0.70710678118654757,1")
    ap.add_argument("--db", default="-0.1,-0.05,0", help="bias offsets, alpha = 1 units")
    ap.add_argument("--tag", default="pass3")
    ap.add_argument("--sim", default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    a = ap.parse_args()
    a.sim = os.path.abspath(a.sim)
    L, gdc, Runner, SAR = libs(a.sim)
    if a.cmd == "select":
        cmd_select(a, L)
    elif a.cmd == "regime":
        cmd_regime(a, L, Runner, SAR)
    else:
        if not a.out:
            sys.exit("--out required")
        cmd_match(a, L, gdc, Runner)


if __name__ == "__main__":
    main()
