#!/usr/bin/env bash
# WO1 tool checks (simulation_plan.md §5.2, Stage 2 step 5; mg_wo1.c):
#   same    prefix 0: copy B is an exact copy of A, so every windowed
#           measure is exactly 0, and T_conv 0, plateau 0 (op1_lib.tconv)
#   readout mg_wo1's readout (fitted on copy A's training window, fixed
#           lambda) equals mg_run's for the same (config, seed): bias and
#           weight norm identical
#   hash    both copies have mg_run's reservoir hash (fresh builds from the
#           same weight stream)
#   report  the default prefix (the washout): T_conv and plateau per measure
#           on this untuned config (characterization; WO1 is judged at the
#           calibrated reference in Stage 2)
# Usage, from this folder:  ./run_wo1.sh [outdir]     (about 2 min, 3 runs)
set -uo pipefail
ROOT=../..
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s all || exit 1
B=$ROOT/build

"$B/mg_wo1" wo1_states.cfg 1 "$OUT/wo1_same.json" 512 0 &
"$B/mg_wo1" wo1_states.cfg 1 "$OUT/wo1.json" &
"$B/mg_run" wo1_states.cfg 1 "$OUT/run.json" &
wait
"$PY" -I - "$OUT" "$ROOT/analysis" <<'EOF'
import json, sys
o, an = sys.argv[1], sys.argv[2]
sys.path.insert(0, an)
import op1_lib as L
s = json.load(open(f"{o}/wo1_same.json")); w = json.load(open(f"{o}/wo1.json")); r = json.load(open(f"{o}/run.json"))
bad = 0
def check(ok, msg):
    global bad
    bad += not ok
    print(f"{msg}  {'pass' if ok else 'FAIL'}")
zero = all(x == 0 for m in ("rate", "V", "y") for x in s["wo1"][m])
tc = [L.tconv(s["wo1"][m]) for m in ("rate", "V", "y")]
check(zero and all(t == (0, 0.0) for t in tc), "WO1 same start: every windowed measure 0, T_conv 0, plateau 0")
ro = w["wo1"]["readout"]
check(ro["bias"] == r["readout"]["bias"] and f"{ro['w_norm']:.6g}" == f"{r['readout']['w_norm']:.6g}",
      f"WO1 readout = mg_run's (bias {ro['bias']:.17g}, |w| {ro['w_norm']:.6g})")
check(w["reservoir_hash"] == w["reservoir_hash_B"] == r["reservoir_hash"], "WO1 copies have mg_run's reservoir hash")
v = L.wo1_verdict([w])
for x in v["rows"]:
    print(f"report: {x['measure']:<4} T_conv {x['T_conv']} (one-sided, decides; two-sided {x['T_conv_two_sided']}), plateau {x['plateau']:.4g}")
print(f"report: prefix {w['wo1']['prefix_steps']} steps from x_hist {w['wo1']['prefix_x_hist']:.6f}; "
      f"{w['wo1']['n_windows']} windows of {w['wo1']['window']}, {w['wo1']['dropped_tail_steps']} tail steps dropped")
sys.exit(1 if bad else 0)
EOF
