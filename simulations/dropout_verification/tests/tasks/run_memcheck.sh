#!/usr/bin/env bash
# Known-answer tests for mg_memcheck, the memory check at alpha = 1
# (technical_documents/fault_theoretical_analysis/memory_check_note.md):
#   recon   V rebuilt from the logged currents with the alpha = 1 update
#           equals SPIRES's V at every step, and the spikes agree: both
#           exactly (memcheck_states.cfg, seed 1)
#   readout the readout on V gives mg_run's validation curve exactly, and
#           the reservoir hash is mg_run's (same config and seed)
#   zero    tau_m = 1 (leak factor exactly 0): carried share 0 for every
#           active neuron, R2 of the twin >= 1 - 1e-12, every spike a twin
#           spike and no extra ones, twin readout = V readout to 1e-9
#           (memcheck_tau1.cfg)
#   repeat  the same (config, seed) twice gives identical measures
#   guard   alpha != 1, t_ref != 0, the linear neuron, a fixed lambda and
#           readout_input are refused with exit 2 and no output
#   summary analysis/memcheck_summary.py runs on the outputs
# Also prints the measures of memcheck_states.cfg (a test config, not a
# result).
# Usage, from this folder:  ./run_memcheck.sh [outdir]     (about 2 min, 5 runs)
# SPIRES=<path> builds against another SPIRES tree (as the Makefile's SPIRES).
set -uo pipefail
ROOT=../..
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s ${SPIRES:+SPIRES=$SPIRES} build/mg_memcheck build/mg_run || exit 1
B=$ROOT/build

"$B/mg_memcheck" memcheck_states.cfg 1 "$OUT/mc.json" &
"$B/mg_memcheck" memcheck_states.cfg 1 "$OUT/mc_repeat.json" &
"$B/mg_memcheck" memcheck_tau1.cfg 1 "$OUT/mc_tau1.json" &
"$B/mg_run" memcheck_states.cfg 1 "$OUT/run.json" &
wait

guard_bad=0
guard() {   # name, extra config lines
    { cat memcheck_states.cfg | grep -v '^alpha'; printf '%b\n' "$2"; } > "$OUT/guard_$1.cfg"
    "$B/mg_memcheck" "$OUT/guard_$1.cfg" 1 "$OUT/guard_$1.json" 2> "$OUT/guard_$1.err"
    local rc=$?
    if [ "$rc" -eq 2 ] && [ ! -e "$OUT/guard_$1.json" ]; then
        echo "guard $1 refused (exit 2): $(head -1 "$OUT/guard_$1.err")  pass"
    else
        echo "guard $1: exit $rc  FAIL"; guard_bad=1
    fi
}
guard alpha09 "alpha = 0.9"
guard tref "alpha = 1.0\nt_ref = 1"
guard linear "alpha = 1.0\nneuron = flif_gl_linear"
guard lamfixed "alpha = 1.0\nlambda = 1e-6"
guard input "alpha = 1.0\nreadout_input = 1"

"$PY" -I - "$OUT" "$ROOT/analysis" "$guard_bad" <<'EOF'
import json, math, sys
o, an, gbad = sys.argv[1], sys.argv[2], int(sys.argv[3])
sys.path.insert(0, an)
import memcheck_summary as S
mc = json.load(open(f"{o}/mc.json")); rp = json.load(open(f"{o}/mc_repeat.json"))
t1 = json.load(open(f"{o}/mc_tau1.json")); r = json.load(open(f"{o}/run.json"))
bad = gbad
def check(ok, msg):
    global bad
    bad += not ok
    print(f"{msg}  {'pass' if ok else 'FAIL'}")
for name, j in (("tau_m 10", mc), ("tau_m 1", t1)):
    rc = j["memcheck"]["reconstruction"]
    check(rc["max_abs_diff_V"] == 0 and rc["spike_mismatches"] == 0 and rc["steps_checked"] == 25120,
          f"recon ({name}): V and spikes rebuilt exactly over {rc['steps_checked']} steps "
          f"(max diff {rc['max_abs_diff_V']}, spike mismatches {rc['spike_mismatches']})")
check(mc["memcheck"]["readouts"]["V"] == r["readout"]["validation"],
      "readout: V readout's validation curve = mg_run's, every lambda")
check(mc["reservoir_hash"] == r["reservoir_hash"], "readout: reservoir hash = mg_run's")
m = t1["memcheck"]
act = [i for i, x in enumerate(m["rate"]) if x > 0]
check(m["leak_factor"] == 0.0, "zero: leak factor exactly 0 at tau_m = 1")
check(len(act) > 0 and all(m["carried_share"][i] == 0 for i in act),
      f"zero: carried share 0 for all {len(act)} active neurons")
r2 = [m["r2_twin"][i] for i in act if m["r2_twin"][i] is not None]
check(len(r2) > 0 and min(r2) >= 1 - 1e-12, f"zero: twin R2 >= 1 - 1e-12 (min {min(r2):.17g})")
check(all(m["hit_frac"][i] == 1 and m["extra_frac"][i] == 0 for i in act), "zero: twin fires exactly the real spikes")
dv = max(abs(a[1] - b[1]) / max(abs(b[1]), 1e-300) for a, b in zip(m["readouts"]["twin"], m["readouts"]["V"]))
check(dv <= 1e-9, f"zero: twin readout = V readout (max relative difference {dv:.2e})")
check(mc["memcheck"] == rp["memcheck"], "repeat: identical measures from a second run")
try:
    pts = S.summarize([mc])
    S.print_table(pts)
    check(True, "summary: runs on the outputs")
except Exception as e:
    check(False, f"summary: {e!r}")
sys.exit(1 if bad else 0)
EOF
