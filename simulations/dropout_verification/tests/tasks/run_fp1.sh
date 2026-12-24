#!/usr/bin/env bash
# FP1 (simulation_plan.md, Phase 0): the fault protocol.
#   harness level: fp1_protocol (FP1a-e, see its header)
#   run level, on mg_run's JSON:
#     FP1f  the same pi_s (dropped order and fault stream) and the same W for
#           alpha 0.5 and 1.0 and for other task data, at seed 1 (paired design)
#     FP1g  seed 2 has a different pi_s, W and task stream
#     FP1i  a calibrated-style config (alpha 1.0, other spectral_radius and
#           input_strength) at seed 1: same pi_s and shape hash, different
#           full hash; seed 2's shape hash differs (DEBT.md TD8)
#     FP1h  k = round(f N) at every level; NRMSE finite at every level
#
# Usage, from this folder:  ./run_fp1.sh [outdir]     (about 10 s)
set -uo pipefail
ROOT=../..
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s all || exit 1
B=$ROOT/build
fails=0

"$B/fp1_protocol" || fails=$((fails+1))

"$B/mg_run" fp1_a05.cfg 1 "$OUT/a05_s1.json" &
"$B/mg_run" fp1_a10.cfg 1 "$OUT/a10_s1.json" &
"$B/mg_run" fp1_task.cfg 1 "$OUT/task_s1.json" &
"$B/mg_run" fp1_a05.cfg 2 "$OUT/a05_s2.json" &
"$B/mg_run" fp1_a10_cal.cfg 1 "$OUT/cal_s1.json" &
wait
"$PY" - "$OUT" <<'EOF' || fails=$((fails+1))
import json, math, sys
o = sys.argv[1]
r = {k: json.load(open(f"{o}/{k}.json")) for k in ("a05_s1", "a10_s1", "task_s1", "a05_s2", "cal_s1")}
bad = 0
def check(ok, msg):
    global bad
    bad += not ok
    print(f"{msg}  {'pass' if ok else 'FAIL'}")
base = r["a05_s1"]
for k in ("a10_s1", "task_s1"):
    x = r[k]
    check(x["dropped_order"] == base["dropped_order"] and x["streams"]["fault"] == base["streams"]["fault"]
          and x["reservoir_hash"] == base["reservoir_hash"],
          f"FP1f seed 1, {k} vs a05_s1: same dropped order, fault stream and W")
check(r["task_s1"]["mg"]["x_hist"] != base["mg"]["x_hist"], "FP1f task data really differ (x_hist)")
s2 = r["a05_s2"]
check(s2["dropped_order"] != base["dropped_order"] and s2["reservoir_hash"] != base["reservoir_hash"]
      and s2["streams"]["task"] != base["streams"]["task"], "FP1g seed 2: different dropped order, W and task stream")
cal = r["cal_s1"]
check(cal["dropped_order"] == base["dropped_order"] and cal["streams"]["fault"] == base["streams"]["fault"]
      and cal["reservoir_shape_hash"] == base["reservoir_shape_hash"]
      and cal["reservoir_hash"] != base["reservoir_hash"]
      and r["a10_s1"]["reservoir_shape_hash"] == base["reservoir_shape_hash"]
      and s2["reservoir_shape_hash"] != base["reservoir_shape_hash"],
      "FP1i calibrated-style config, seed 1: same dropped order and shape hash, different full hash;"
      " seed 2's shape hash differs")
for k, x in r.items():
    ks = [e["k"] for e in x["results"]]
    want = [round(e["f"] * x["reservoir"]["N"]) for e in x["results"]]
    fin = all(math.isfinite(e["nrmse"]) for e in x["results"])
    check(ks == want and fin and len(x["dropped_order"]) == ks[-1],
          f"FP1h {k}: k = {ks}, NRMSE finite at every level")
print("FP1 (run level): all checks passed" if not bad else f"FP1 (run level): {bad} FAILURE(S)")
sys.exit(1 if bad else 0)
EOF
echo
[ $fails -eq 0 ] && echo "FP1: all checks passed" || echo "FP1: $fails part(s) FAILED"
exit $fails
