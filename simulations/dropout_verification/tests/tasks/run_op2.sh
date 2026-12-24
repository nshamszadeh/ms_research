#!/usr/bin/env bash
# OP2 tooling checks (simulation_plan.md §5.6; the OP2 test itself runs per
# (task, alpha) on calibrated configs during OP1).
#   H5     single-neuron reference: SPIRES FLIF_GL = the supplement's neuron
#          bitwise; op2's rate and gamma within 3% (h5_single_neuron)
#   tool   mg_op2 on tk1c_states.cfg, seed 1:
#            replay identity (H3) on every neuron and step: 0 mismatches
#            mean-input identity (A2): relative error <= 1e-6
#            activity identical to mg_run's training window (same run)
#          reported: gamma step-size agreement (plan target >= 80% of active
#          neurons; judged on calibrated configs, not here), g0 * G_DC
#   OP3    stationarity tool (harness/op3.h): op3_unit on synthetic spikes
#          with a known answer, recomputed by op3_check.py; on the mg_op2 run
#          above, reported only (judged on calibrated configs)
#   Regime irregularity and synchrony (harness/regime.h; DEBT TD20):
#          regime_unit on synthetic spikes with known answers, recomputed by
#          regime_check.py; on the mg_op2 run above, reported only
#
# Usage, from this folder:  ./run_op2.sh [outdir]     (about 70 s)
set -uo pipefail
ROOT=../..
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s all || exit 1
B=$ROOT/build
fails=0

"$B/h5_single_neuron" || fails=$((fails+1))
"$B/op3_unit" "$OUT/op3.bin" && "$PY" op3_check.py "$OUT/op3.bin" || fails=$((fails+1))
"$B/regime_unit" "$OUT/regime.bin" && "$PY" regime_check.py "$OUT/regime.bin" || fails=$((fails+1))
"$B/mg_op2" tk1c_states.cfg 1 "$OUT/op2.json" > /dev/null &
"$B/mg_run" tk1c_states.cfg 1 "$OUT/run.json" &
wait
"$PY" - "$OUT" <<'EOF' || fails=$((fails+1))
import json, sys
o = sys.argv[1]
p = json.load(open(f"{o}/op2.json")); r = json.load(open(f"{o}/run.json"))
d = p["op2"]; a = r["activity_train"]
bad = 0
def check(ok, msg):
    global bad
    bad += not ok
    print(f"{msg}  {'pass' if ok else 'FAIL'}")
check(d["replay_mismatch"] == 0, f"OP2 replay identity: {d['replay_mismatch']} mismatches over {r['reservoir']['N']} neurons")
check(d["mean_input_rel_err"] <= 1e-6,
      f"OP2 mean-input identity: rel err {d['mean_input_rel_err']:.1e} (without the edge term {d['mean_input_rel_err_unshifted']:.1e})")
same = (p["reservoir_hash"] == r["reservoir_hash"] and abs(d["mean_rate"] - a["mean_rate"]) < 1e-12
        and d["frac_in_band_0.02_0.15"] == a["frac_in_band_0.02_0.15"] and d["frac_silent"] == a["frac_silent"])
check(same, "OP2 golden run = mg_run's training window (hash and activity)")
print(f"report: g0*G_DC {d['g0_GDC']:.4f}; active {d['n_active']}; gamma step sizes agree for"
      f" {100 * d['frac_active_gamma_ok']:.1f}% of active (flags: {d['n_flag_disagree']} disagree,"
      f" {d['n_flag_zero_slope']} zero slope); wall {p['wall_s']:.0f} s")
q = p["op3"]
sens = ", ".join(f"{100 * s['frac_active']:.1f}% at {s['batches_per_half']}" for s in p["op3_sensitivity"])
print(f"report: OP3 {q['agree_active']}/{q['n_active']} active neurons stationary"
      f" ({100 * q['frac_active']:.1f}%, plan needs 90%; {'would pass' if q['pass'] else 'would fail'});"
      f" batches per half: {sens}; max |z| {q['max_abs_z']:.1f}")
g = p["regime"]
print(f"report: regime: mean CV {g['cv_mean']:.3f} over {g['n_cv']} neurons; mean pairwise count correlation"
      f" by bin {g['corr_mean_by_bin']}")
sys.exit(1 if bad else 0)
EOF
echo
[ $fails -eq 0 ] && echo "OP2 tooling: all checks passed" || echo "OP2 tooling: $fails part(s) FAILED"
exit $fails
