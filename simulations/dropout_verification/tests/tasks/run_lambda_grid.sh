#!/usr/bin/env bash
# Known-answer tests for the configurable lambda grid (task keys lambda_lo,
# lambda_hi; mg_task.h; technical_documents/fault_theoretical_analysis/
# lambda_rescore_note.md), on memcheck_states.cfg (alpha = 1), seed 1:
#   default   no keys and explicit default keys (-14, 2) give the same JSON
#             (meta and wall time aside), with no lambda_grid_exponents key;
#             17 values 1e-14 .. 1e2. For mg_run and mg_memcheck.
#   shared    with lambda_hi = 10 the first 17 validation values equal the
#             default run's exactly, then 8 more (1e3 .. 1e10); the JSON records
#             the exponents. For mg_run and for all three mg_memcheck readouts.
#   top       at 1e10 the readout is all but the constant prediction:
#             validation NRMSE in [0.95, 1.5] and the largest on the grid
#   picked    mg_run's chosen lambda is the grid's argmin (first on ties), and
#             lambda_at_grid_edge matches it; mg_pick_lambda.py accepts the
#             25-point grid (seeds 1 and 2) and picks the pooled argmin
#   guard     lambda_lo > lambda_hi, a non-integer exponent and more than 32
#             values are refused (exit 2, no output)
# The comparison with runs made before the change is the ORCA job's
# cross-check against Stage 1's saved validation values (same configs, seeds
# and build), and was done by hand on the laptop on 2026-12-30 (RESULTS).
# Usage, from this folder:  ./run_lambda_grid.sh [outdir]   (about 1 min, 6 runs)
# SPIRES=<path> builds against another SPIRES tree (as the Makefile's SPIRES).
set -uo pipefail
ROOT=../..
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s ${SPIRES:+SPIRES=$SPIRES} build/mg_memcheck build/mg_run || exit 1
B=$ROOT/build

{ cat memcheck_states.cfg; printf 'lambda_lo = -14\nlambda_hi = 2\n'; } > "$OUT/explicit.cfg"
{ cat memcheck_states.cfg; printf 'lambda_hi = 10\n'; } > "$OUT/wide.cfg"
"$B/mg_run" memcheck_states.cfg 1 "$OUT/run_default.json" &
"$B/mg_run" "$OUT/explicit.cfg" 1 "$OUT/run_explicit.json" &
"$B/mg_run" "$OUT/wide.cfg" 1 "$OUT/run_wide.json" &
"$B/mg_run" "$OUT/wide.cfg" 2 "$OUT/run_wide_s2.json" &
"$B/mg_memcheck" memcheck_states.cfg 1 "$OUT/mc_default.json" &
"$B/mg_memcheck" "$OUT/wide.cfg" 1 "$OUT/mc_wide.json" &
wait

guard_bad=0
guard() {   # name, extra config lines
    { cat memcheck_states.cfg; printf '%b\n' "$2"; } > "$OUT/guard_$1.cfg"
    "$B/mg_run" "$OUT/guard_$1.cfg" 1 "$OUT/guard_$1.json" 2> "$OUT/guard_$1.err"
    local rc=$?
    if [ "$rc" -eq 2 ] && [ ! -e "$OUT/guard_$1.json" ]; then
        echo "guard $1 refused (exit 2): $(head -1 "$OUT/guard_$1.err")  pass"
    else
        echo "guard $1: exit $rc  FAIL"; guard_bad=1
    fi
}
guard order "lambda_lo = 3\nlambda_hi = 2"
guard nonint "lambda_hi = 2.5"
guard toomany "lambda_lo = -30\nlambda_hi = 2"

"$PY" -I - "$OUT" "$ROOT/tasks/mackey_glass/mg_pick_lambda.py" "$guard_bad" "$PY" <<'EOF'
import json, subprocess, sys
o, pick, gbad, py = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
L = lambda n: json.load(open(f"{o}/{n}.json"))
rd, rx, rw, rw2, md, mw = (L(n) for n in ("run_default", "run_explicit", "run_wide", "run_wide_s2", "mc_default", "mc_wide"))
bad = gbad
def check(ok, msg):
    global bad
    bad += not ok
    print(f"{msg}  {'pass' if ok else 'FAIL'}")
strip = lambda j: {k: v for k, v in j.items() if k not in ("meta", "wall_s", "config_file")}
check(strip(rd) == strip(rx), "default: no keys = explicit default keys (mg_run JSON, meta/wall/config path aside)")
check("lambda_grid_exponents" not in rd["readout"] and "lambda_grid_exponents" not in md["memcheck"]["readouts"],
      "default: no lambda_grid_exponents key in either program's JSON")
g = [v[0] for v in rd["readout"]["validation"]]
check(len(g) == 17 and g[0] == 1e-14 and g[-1] == 1e2, f"default: 17 values 1e-14 .. 1e2")
vw = rw["readout"]["validation"]
check(vw[:17] == rd["readout"]["validation"] and len(vw) == 25 and vw[-1][0] == 1e10,
      "shared: mg_run's first 17 values equal the default run's exactly; 25 values to 1e10")
check(rw["readout"].get("lambda_grid_exponents") == [-14, 10], "shared: mg_run records the exponents [-14, 10]")
ok = all(mw["memcheck"]["readouts"][k][:17] == md["memcheck"]["readouts"][k] and len(mw["memcheck"]["readouts"][k]) == 25
         for k in ("V", "twin", "drive"))
check(ok and mw["memcheck"]["readouts"].get("lambda_grid_exponents") == [-14, 10],
      "shared: mg_memcheck's three readouts, first 17 equal, 25 values, exponents recorded")
check(mw["memcheck"]["readouts"]["V"] == vw, "shared: mg_memcheck's V readout = mg_run's on the wide grid")
vals = [v[1] for v in vw]
check(0.95 <= vals[-1] <= 1.5 and vals[-1] == max(vals),
      f"top: validation NRMSE at 1e10 is {vals[-1]:.4f}, near the constant prediction and the largest")
j = vals.index(min(vals))
check(rw["readout"]["lambda"] == float(f"{vw[j][0]:.3g}") and
      rw["readout"]["lambda_at_grid_edge"] == (j in (0, len(vals) - 1)),
      f"picked: mg_run chose {rw['readout']['lambda']:g}, the grid's argmin; edge flag {rw['readout']['lambda_at_grid_edge']}")
p = subprocess.run([py, "-I", pick, f"{o}/run_wide.json", f"{o}/run_wide_s2.json"], capture_output=True, text=True)
import numpy as np
V = np.array([[v[1] for v in r["readout"]["validation"]] for r in (rw, rw2)])
jj = int(np.argmin(np.mean(V ** 2, axis=0)))
check(p.returncode == 0 and p.stdout.strip().endswith(f"lambda = {vw[jj][0]:.0e}"),
      f"picked: mg_pick_lambda.py on the 25-point grid gives the pooled argmin {vw[jj][0]:.0e}")
print(f"report: wide-grid validation NRMSE, seed 1: " + " ".join(f"{v[0]:.0e}:{v[1]:.4f}" for v in vw[14:]))
sys.exit(1 if bad else 0)
EOF
