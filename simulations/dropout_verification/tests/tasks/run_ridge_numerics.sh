#!/usr/bin/env bash
# Ridge numerics at small lambda (DEBT.md TD7): the harness's normal-equation
# ridge against an SVD solve on the real feature matrix, at every lambda of
# mg_run's grid. See ridge_numerics_check.py for the criteria.
#
# Usage, from this folder:  ./run_ridge_numerics.sh [outdir] [config seed ...]
#   default: the three TK1c configs at seed 1 (untuned stand-ins; rerun on the
#   calibrated configs after OP1, e.g. ./run_ridge_numerics.sh out cal.cfg 1 cal.cfg 2)
set -uo pipefail
ROOT=../..
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
shift $(( $# > 0 ? 1 : 0 ))
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s all || exit 1
B=$ROOT/build
[ $# -eq 0 ] && set -- tk1c_states.cfg 1 tk1c_states_input.cfg 1 tk1c_linear.cfg 1
files=()
while [ $# -ge 2 ]; do
    f="$OUT/$(basename "$1" .cfg)_s$2.bin"
    "$B/ridge_numerics_dump" "$1" "$2" "$f" &
    files+=("$f")
    shift 2
done
wait
"$PY" ridge_numerics_check.py "${files[@]}"
