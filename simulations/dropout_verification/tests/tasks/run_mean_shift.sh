#!/usr/bin/env bash
# Checks of the mean-shift prediction tool, analysis/mean_shift.py (DEBT.md
# TD17); details in td17_check.py.
#   lf1     delta_star() against LF1's measured steady states (4 dumps:
#           alpha 0.5 and 1.0, L = 256, matched and fixed modes)
#   linear  the whole chain (mg_run JSON and W, readout, direct channel) on a
#           FLIF_GL_LINEAR reservoir at alpha = 1, seeds 1 and 2: within 1%
#   report  the same reservoir at alpha = 0.5, and the untuned spiking TK1c
#           config with mg_op2 (seed 1): printed, not judged
#
# Usage, from this folder:  ./run_mean_shift.sh [outdir]     (about 2 minutes)
set -uo pipefail
ROOT=../..
SP=../../../../../spires-rl-1.0
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s all || exit 1
B=$ROOT/build
MS=$ROOT/analysis/mean_shift.py

gcc -O2 -std=c11 -I$SP/include ../linear_model/lf1_mean_shift.c $SP/lib/libspires.a \
    -fopenmp -lopenblas -llapacke -lm -o "$OUT/lf1_dump" || exit 1
for a in 0.5 1.0; do for mode in matched fixed; do
  "$OUT/lf1_dump" $a 256 15000 $mode "$OUT/lf1_${mode}_a$a.bin" > /dev/null &
done; done
"$B/mg_run" td17_linear_a10.cfg 1 "$OUT/lin10_s1.json" - "$OUT/lin10_s1.W" &
"$B/mg_run" td17_linear_a10.cfg 2 "$OUT/lin10_s2.json" - "$OUT/lin10_s2.W" &
"$B/mg_run" td17_linear_a05.cfg 1 "$OUT/lin05_s1.json" - "$OUT/lin05_s1.W" &
"$B/mg_run" td17_states.cfg 1 "$OUT/st_s1.json" - "$OUT/st_s1.W" &
"$B/mg_op2" td17_states.cfg 1 "$OUT/st_s1_op2.json" > /dev/null &
wait

fails=0
for s in 1 2; do
  "$PY" $MS predict "$OUT/lin10_s$s.json" "$OUT/lin10_s$s.W" --golden test -o "$OUT/lin10_s${s}_pred.json" > /dev/null || fails=$((fails+1))
done
"$PY" $MS predict "$OUT/lin05_s1.json" "$OUT/lin05_s1.W" --golden test -o "$OUT/lin05_s1_pred.json" > /dev/null || fails=$((fails+1))
"$PY" $MS predict "$OUT/st_s1.json" "$OUT/st_s1.W" "$OUT/st_s1_op2.json" -o "$OUT/st_s1_pred.json" > /dev/null || fails=$((fails+1))
"$PY" $MS predict "$OUT/lin10_s1.json" "$OUT/lin10_s1.W" -o "$OUT/lin10_s1_pred_train.json" > /dev/null || fails=$((fails+1))
"$PY" td17_check.py --lf1 "$OUT"/lf1_*.bin --linear "$OUT"/lin10_s[12]_pred.json \
    --report "$OUT/lin10_s1_pred_train.json" "$OUT/lin05_s1_pred.json" "$OUT/st_s1_pred.json" || fails=$((fails+1))
echo
[ $fails -eq 0 ] && echo "mean-shift tool: all checks passed" || echo "mean-shift tool: $fails part(s) FAILED"
exit $fails
