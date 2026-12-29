#!/usr/bin/env python3
"""Plumbing test for analysis/op1_calibrate.py: Stages 2 and 3 and the
activity check, end to end, with fake mg_run / mg_op2 / mg_wo1 programs that
write synthetic JSONs (no simulation; Stage 1 needs Optuna and is covered by
test_op1_search.py). The fakes make the statistics linear in (bias,
ln input, ln sr) plus a small seed effect, so the driver must find a known
match.

Checks: Stage 2 writes the bands, lambda, both activity sources agreeing,
WO1 verdict and the F6 flags; Stage 3 matches alpha = 0.9, writes the config
with the plan's header items, and reports both verdicts; a second Stage 3 run
reuses every JSON (no new runs); the activity check never prints NRMSE.

Run: /home/spacebar/venv/bin/python3 -I tests/analysis/test_op1_driver.py
"""
import json
import os
import re
import subprocess
import sys
import tempfile

SIM = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(SIM, "analysis"))
import op1_lib as L   # noqa: E402

FAKE = r'''#!{py}
import json, math, sys, os
prog = os.path.basename(sys.argv[0])
cfg, seed, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
kv = {{}}
for ln in open(cfg):
    ln = ln.split("#", 1)[0]
    if "=" in ln:
        k, v = (s.strip() for s in ln.split("=", 1)); kv[k] = v
a, b, i, s = (float(kv[k]) for k in ("alpha", "bias", "input_strength", "spectral_radius"))
e = (seed - 10005.5) * 1e-4 if seed > 1000 else 0.0
x = (b, math.log(i), math.log(s))
rate = 0.02 + 0.8 * x[0] + 0.02 * x[1] + 0.03 * x[2] + 0.02 * (1 - a) + e
silent = 0.06 - 0.3 * x[0] - 0.01 * x[1] + 0.04 * x[2] + 0.5 * e
G = 0.70 + 0.5 * x[0] - 0.1 * x[1] + 0.6 * x[2] - 0.05 * (1 - a) + 2 * e
nsil = round(silent * 400)
silent = nsil / 400
r = [0.0] * nsil + [rate * 400 / (400 - nsil)] * (400 - nsil)
rate = sum(r) / 400
grid = [10.0 ** k for k in range(-14, 3)]
val = [[g, 0.3 + 0.01 * abs(k - 10) + 0.001 * (seed % 7) + 0.2 * abs(i - 2.0)] for k, g in enumerate(grid)]
common = {{"seed": seed, "config_file": cfg, "reservoir": {{"alpha": a}}, "lengths": {{"train": 20000}},
          "task": "mackey_glass", "mg": {{"a": 0.2}}, "reservoir_hash": f"h{{seed}}_{{b}}_{{i}}_{{s}}"}}
if prog == "mg_run":
    d = dict(common, readout={{"lambda_mode": kv["lambda"] if kv["lambda"] == "auto" else "fixed",
                               "validation": val, "bias": 0.1, "w_norm": 1.0}},
             activity_train={{"mean_rate": rate, "frac_silent": silent}}, results=[{{"f": 0, "nrmse": 0.42}}])
elif prog == "mg_op2":
    d = dict(common, op2={{"rate": r, "Vbar": [0.5 + 6 * q for q in r], "flag": [0] * 400, "g0_GDC": G,
                           "mean_rate": rate, "frac_silent": silent, "frac_in_band_0.02_0.15": 0.7,
                           "frac_active_gamma_ok": 0.9,
                           "td9_variants": {{"g0_GDC_median": G, "g0_GDC_slope_2h": G, "g0_GDC_flagged_zero": G,
                                             "g0_GDC_silent_zero": G}}}},
             op3={{"pass": True}}, regime={{"cv_mean": 0.8, "corr_mean_by_bin": {{"1": 0.01, "10": 0.05}}}})
else:
    n = 49
    m = [0.05 + math.exp(-w * 512 / 1500.0) for w in range(n)]
    d = dict(common, wo1={{"window": 512, "rate": m, "V": m, "y": m, "prefix_steps": 5120}})
json.dump(d, open(out, "w"))
'''

FAILS = []


def check(ok, msg):
    print(f"{'pass' if ok else 'FAIL'}  {msg}")
    if not ok:
        FAILS.append(msg)


def main():
    d = tempfile.mkdtemp(prefix="op1_driver_test_")
    build = os.path.join(d, "build")
    os.makedirs(build)
    for prog in ("mg_run", "mg_op2", "mg_wo1"):
        p = os.path.join(build, prog)
        open(p, "w").write(FAKE.format(py=sys.executable))
        os.chmod(p, 0o755)
    root = os.path.join(d, "res")
    ref = {"spectral_radius": 1.0, "input_strength": 2.0, "bias": 0.10}
    os.makedirs(os.path.join(root, "reference"))
    os.makedirs(os.path.join(root, "stage1"))
    open(os.path.join(root, "reference", "alpha_1_reference.cfg"), "w").write(L.cfg_text(1.0, ref))
    json.dump({"trials": [{"value": 0.3 + 0.01 * k} for k in range(20)], "local_grid": [{"value": 0.31}]},
              open(os.path.join(root, "stage1", "stage1_summary.json"), "w"))
    drv = [sys.executable, "-I", os.path.join(SIM, "analysis", "op1_calibrate.py")]
    com = ["--out", root, "--build", build, "--jobs", "8"]

    r = subprocess.run(drv + ["stage2"] + com, capture_output=True, text=True)
    s2p = os.path.join(root, "stage2", "stage2_summary.json")
    ok = os.path.exists(s2p)
    s2 = json.load(open(s2p)) if ok else {}
    check(r.returncode in (0, 3) and ok, f"stage2 runs and writes its summary (exit {r.returncode}) {r.stderr[-300:]}")
    if not ok:
        return finish()
    check(s2["lambda"] == 1e-4 and set(s2["bands"]) == set(L.STATS) and s2["self_check"]["per_seed_pass"],
          "stage2: pooled lambda, three bands, reference seeds inside their own bands")
    check(len(s2["activity_sources_agree"]) == 10 and all(a["agree"] for a in s2["activity_sources_agree"]),
          "stage2: the two activity sources compared per seed, at mg_run's printed precision")
    check(s2["wo1"]["pass"] is False and "F9" in r.stdout and r.returncode == 3,
          "stage2: a slow WO1 decay (T_conv > washout) gives F9 and exit 3")
    check(len(s2["measures"]) == 10 and "iqr_lnrate" in s2["measures"][0] and s2["F6"]["seeds_mostly_mean_driven"],
          "stage2: B/C measures via score_activity_rules; F6 flags mostly mean-driven seeds")
    fx = os.path.join(root, "reference", "alpha_1_reference_fixed.cfg")
    check(L.read_cfg_knobs(fx)[2]["lambda"] == "1e-04", "stage2: fixed-lambda reference config written")

    exp = os.path.join(d, "experiments")
    args3 = drv + ["stage3", "--alpha", "0.9", "--start", fx, "--experiments", exp, "--gate-note", "TEST"] + com
    r = subprocess.run(args3, capture_output=True, text=True)
    cfg = os.path.join(exp, "alpha_0.9.cfg")
    check(r.returncode == 0 and os.path.exists(cfg), f"stage3 alpha 0.9 matches and writes its config (exit {r.returncode}) {r.stdout[-400:]}{r.stderr[-400:]}")
    if os.path.exists(cfg):
        txt = open(cfg).read()
        need = ["method D", "reference:", "targets (mu) and bands (h)", "fallback: none", "mean-level switch",
                "rounds", "lambda", "Mackey-Glass gate: TEST", "achieved per seed", "misses:"]
        check(all(n in txt for n in need), f"stage3 config header has every item ({[n for n in need if n not in txt]} missing)")
        n_ach = len(re.findall(r"^#   1000\d+:|^#   10010:", txt, re.M))
        check(n_ach == 10, f"stage3 config lists the achieved values of all 10 seeds ({n_ach})")
        s3 = json.load(open(os.path.join(root, "stage3", "a0.9", "stage3_summary.json")))
        check("per_seed_pass" in s3["verdict_all"] and "with_mean_pass" in s3["verdict_all"],
              "stage3 reports both verdicts (per seed; with the mean-level condition)")
    n_json = sum(f.endswith(".json") for _, _, fs in os.walk(root) for f in fs)
    r2 = subprocess.run(args3, capture_output=True, text=True)
    n_json2 = sum(f.endswith(".json") for _, _, fs in os.walk(root) for f in fs)
    check(r2.returncode == 0 and n_json2 == n_json, f"stage3 rerun reuses every run JSON ({n_json} -> {n_json2})")

    r = subprocess.run(drv + ["activity", "--alpha", "0.1", "--points", "0.3,0.3,0.11", "--seeds", "10001", "10002"] + com,
                       capture_output=True, text=True)
    check(r.returncode == 0 and "rate" in r.stdout and "nrmse" not in r.stdout.lower().replace("nrmse withheld", ""),
          "activity check prints rate and silent fraction only, no NRMSE")
    try:
        import optuna  # noqa: F401
    except ImportError:
        print("skip  stage1 plumbing: Optuna is not installed here (run on ORCA)")
    else:
        root1 = os.path.join(d, "res1")
        r = subprocess.run(drv + ["stage1", "--out", root1, "--build", build, "--jobs", "8",
                                  "--batches", "3", "--batch", "6", "--n-startup", "6"], capture_output=True, text=True)
        p1 = os.path.join(root1, "stage1", "stage1_summary.json")
        s1 = json.load(open(p1)) if os.path.exists(p1) else {}
        check(r.returncode in (0, 3) and s1.get("n_trials") == 18,
              f"stage1 plumbing: 3 batches of 6 trials (exit {r.returncode}) {r.stderr[-300:]}")
        if r.returncode == 0:
            check(len(s1["local_grid"]) == 27 and s1["tie_break"]["choice"] is not None
                  and os.path.exists(os.path.join(root1, "reference", "alpha_1_reference.cfg")),
                  "stage1 plumbing: local grid, tie-break and reference config")
        else:
            check(s1.get("stop") == "F1", f"stage1 plumbing: stopped at {s1.get('stop')}")
        r2 = subprocess.run(drv + ["stage1", "--out", root1, "--build", build, "--jobs", "8",
                                   "--batches", "3", "--batch", "6", "--n-startup", "6"], capture_output=True, text=True)
        s1b = json.load(open(p1))
        check(r2.returncode == r.returncode and s1b["trials"] == s1["trials"],
              "stage1 plumbing: rerun resumes from the journal and reproduces the trials")
        widen_checks(drv, build, root1, p1, s1, d)
    print(f"\nfiles in {d}")
    return finish()


def tree_digest(root):
    import hashlib
    h = hashlib.sha1()
    for dp, _, fs in sorted(os.walk(root)):
        for f in sorted(fs):
            p = os.path.join(dp, f)
            h.update(p.encode())
            h.update(open(p, "rb").read())
    return h.hexdigest()


def widen_checks(drv, build, root1, p1, s1, d):
    """Fallback F1's widened search (--range, --import-trials): a new search in
    another folder, started from the earlier trials, with input_strength's top
    end doubled."""
    before = tree_digest(root1)
    root2 = os.path.join(d, "res_w1")
    w = ["stage1", "--build", build, "--jobs", "8", "--batches", "2", "--batch", "6",
         "--sampler-seed", "20261229", "--no-enqueue", "--range", "input_strength=0.05,40",
         "--import-trials", p1]
    r = subprocess.run(drv + w + ["--out", root2], capture_output=True, text=True)
    p2 = os.path.join(root2, "stage1", "stage1_summary.json")
    s2 = json.load(open(p2)) if os.path.exists(p2) else {}
    ok = r.returncode in (0, 3) and s2.get("n_trials") == len(s1["trials"]) + 12
    check(ok, f"widen: {len(s1['trials'])} imported + 2 batches of 6 (exit {r.returncode}) {r.stderr[-300:]}")
    if not ok:
        return
    imp = [t for t in s2["trials"] if "imported" in t]
    new = [t for t in s2["trials"] if "imported" not in t]
    old = {t["number"]: t for t in s1["trials"]}
    check(len(imp) == len(s1["trials"]) and s2["imported"]["n_imported"] == len(imp)
          and all(old[t["src_number"]]["params"] == t["params"] and old[t["src_number"]]["value"] == t["value"]
                  for t in imp),
          "widen: every earlier trial imported with its parameters and value")
    check(s2["ranges"]["input_strength"][:2] == [0.05, 40.0] and s2["imported"]["their_ranges"] == s1["ranges"]
          and all(0.05 <= t["params"]["input_strength"] <= 40 for t in new)
          and sorted(t["batch"] for t in new) == [0] * 6 + [1] * 6,
          "widen: new ranges recorded and used; new trials in batches 0-1")
    hits = [list(h) for h in L.edge_hits(s2["best_trial"]["params"],
                                         {k: tuple(v) for k, v in s2["ranges"].items()})]
    check(hits == s2["edge_hits"], "widen: the edge rule uses the widened ranges")
    n_run = sum(f.endswith("_run.json") for f in os.listdir(os.path.join(root2, "stage1", "trials")))
    check(n_run == 12 * 3, f"widen: only the new trials are run ({n_run} run JSONs, expected 36)")
    check(tree_digest(root1) == before, "widen: the earlier search's folder is unchanged")
    r2 = subprocess.run(drv + w + ["--out", root2], capture_output=True, text=True)
    s2b = json.load(open(p2))
    check(r2.returncode == r.returncode and s2b["trials"] == s2["trials"],
          "widen: rerun resumes without importing again and reproduces the trials")
    r3 = subprocess.run(drv + w + ["--out", root1], capture_output=True, text=True)
    check(r3.returncode not in (0, 3) and "another results folder" in (r3.stdout + r3.stderr)
          and tree_digest(root1) == before, "widen: refuses to import into the source's own folder")
    r4 = subprocess.run(drv + w + ["--out", os.path.join(d, "res_w2"), "--search-seeds", "10001", "10002"],
                        capture_output=True, text=True)
    check(r4.returncode not in (0, 3) and "seeds" in r4.stderr, "widen: refuses an import made on other seeds")
    r5 = subprocess.run(drv + ["stage1", "--build", build, "--jobs", "8", "--batches", "1", "--batch", "6",
                               "--n-startup", "6", "--out", os.path.join(d, "res_w3")], capture_output=True, text=True)
    r6 = subprocess.run(drv + w + ["--out", os.path.join(d, "res_w3")], capture_output=True, text=True)
    check(r5.returncode in (0, 3) and r6.returncode not in (0, 3) and "of its own" in r6.stderr,
          "widen: refuses to import into a study that already has its own trials")
    r7 = subprocess.run(drv + ["stage1", "--build", build, "--out", os.path.join(d, "res_w4"),
                               "--range", "gain=1,2"], capture_output=True, text=True)
    check(r7.returncode not in (0, 3) and "unknown knob" in r7.stderr, "widen: refuses an unknown knob in --range")


def finish():
    print(f"{len(FAILS)} failed" if FAILS else "all pass")
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
