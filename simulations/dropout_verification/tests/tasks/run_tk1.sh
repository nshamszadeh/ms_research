#!/usr/bin/env bash
# TK1 (simulation_plan.md, Phase 0): the Mackey-Glass pipeline.
#   TK1a  generator vs an independent reference (tk1_mg_reference.py)
#   TK1b  NRMSE of the constant prediction ybar is exactly 1 (tk1_unit)
#   ridge harness readout vs an independent formulation (tk1_ridge_check.py)
#   TK1c  fault-free alpha = 1 reservoir, plan readout: NRMSE < 0.1 (sanity);
#         plus two reported-only variants and a determinism check. The 0.1
#         was set for a 1-step horizon; since 2026-12-17 the task defaults
#         are horizon 6 and input tanh(x - 1), so the threshold must be
#         restated after OP1 (DEBT.md TD3, TD5). The runs must report those
#         defaults (checked).
#
# Usage, from this folder:  ./run_tk1.sh [outdir]     (about 1 minute)
set -uo pipefail
ROOT=../..
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s all || exit 1
B=$ROOT/build
fails=0

"$B/tk1_mg_dump" "$OUT/mg.bin" && "$PY" tk1_mg_reference.py "$OUT/mg.bin" || fails=$((fails+1))
"$B/tk1_unit" "$OUT/ridge.bin" || fails=$((fails+1))
"$PY" tk1_ridge_check.py "$OUT/ridge.bin" || fails=$((fails+1))

# TK1c runs (seed 1), in parallel; the plan-readout run twice for determinism.
"$B/mg_run" tk1c_states.cfg 1 "$OUT/states.json" "$OUT/states_pred.txt" &
"$B/mg_run" tk1c_states.cfg 1 "$OUT/states_rerun.json" &
"$B/mg_run" tk1c_states_input.cfg 1 "$OUT/states_input.json" &
"$B/mg_run" tk1c_linear.cfg 1 "$OUT/linear.json" &
wait
"$PY" - "$OUT" <<'EOF' || fails=$((fails+1))
import json, sys
o = sys.argv[1]
d = {k: json.load(open(f"{o}/{k}.json")) for k in ("states", "states_rerun", "states_input", "linear")}
def line(k):
    r = d[k]; a = r["activity_train"]
    return (f"NRMSE {r['results'][0]['nrmse']:.4f} (train {r['readout']['nrmse_train']:.4f}),"
            f" lambda {r['readout']['lambda']:g}{' (grid edge)' if r['readout'].get('lambda_at_grid_edge') else ''},"
            f" mean rate {a['mean_rate']:.3f}, in band {a['frac_in_band_0.02_0.15']:.2f}, silent {a['frac_silent']:.2f}")
s = d["states"]
ok = s["results"][0]["nrmse"] < 0.1
print(f"TK1c (plan readout: post-reset V + bias): {line('states')}  {'pass' if ok else 'FAIL'}")
same = (s["results"] == d["states_rerun"]["results"] and s["reservoir_hash"] == d["states_rerun"]["reservoir_hash"]
        and s["readout"] == d["states_rerun"]["readout"])
print(f"TK1c determinism (same config and seed twice): {'identical' if same else 'DIFFERENT'}")
print(f"report, readout + input u_n: {line('states_input')}")
print(f"report, linear reservoir control: {line('linear')}")
print(f"constant prediction NRMSE in the run: {s['nrmse_constant_prediction']!r}")
dflt = all(d[k]["mg"]["input_encoding"] == "tanh(x-1)" and d[k]["lengths"]["horizon"] == 6 for k in d)
print(f"task defaults in every run (input tanh(x-1), horizon 6): {'yes' if dflt else 'NO'}")
sys.exit(0 if ok and same and dflt else 1)
EOF
echo
[ $fails -eq 0 ] && echo "TK1: all checks passed" || echo "TK1: $fails part(s) FAILED"
exit $fails
