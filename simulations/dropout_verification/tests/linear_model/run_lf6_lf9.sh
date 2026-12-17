#!/usr/bin/env bash
# LF6 (gain shrinkage) and LF9 (A5 rescaling restores the gain),
# simulation_plan.md Phase 1. SPIRES-style matrices in C (lf6_lf9_gain.c),
# Gaussian matrices and the summary in numpy (lf6_check.py).
#
# Usage, from this folder:  ./run_lf6_lf9.sh [outdir]
# Writes two 8 MB-or-smaller dumps and the per-case lines to outdir
# (default: a temp dir).
set -euo pipefail
S=../../../../../spires-rl-1.0
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
gcc -O2 -std=c11 -I$S/include lf6_lf9_gain.c $S/lib/libspires.a \
    -fopenmp -lopenblas -llapacke -lm -o "$OUT/lf6_lf9"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
"$OUT/lf6_lf9" 400 "$OUT" > "$OUT/lf6_N400.txt" & p1=$!
"$OUT/lf6_lf9" 1000 "$OUT" > "$OUT/lf6_N1000.txt" & p2=$!
wait $p1; wait $p2
"$PY" lf6_check.py "$OUT" "$OUT/lf6_N400.txt" "$OUT/lf6_N1000.txt"
