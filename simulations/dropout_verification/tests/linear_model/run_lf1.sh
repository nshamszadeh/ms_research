#!/usr/bin/env bash
# LF1 (simulation_plan.md, Phase 1): survivors' mean shift in a FLIF_GL_LINEAR
# reservoir vs delta*_L(S), alpha = 0.1..1.0, L in {256, 1024}, gain modes
# matched and fixed. 40 independent processes, each single-threaded.
#
# Usage, from this folder:  ./run_lf1.sh [outdir] [jobs]
# Dumps (about 1.3 MB each, 52 MB total) and the binary go to outdir
# (default: a temp dir). About 4 minutes with 16 jobs on the laptop.
set -euo pipefail
S=../../../../../spires-rl-1.0
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
JOBS=${2:-16}
mkdir -p "$OUT"
gcc -O2 -std=c11 -I$S/include lf1_mean_shift.c $S/lib/libspires.a \
    -fopenmp -lopenblas -llapacke -lm -o "$OUT/lf1_dump"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
# Steps: the slowest scalar mode at g G_DC = 0.8 is within 1e-10 of its fixed
# point after about 9,400 steps (L = 256) and 29,500 steps (L = 1024).
for mode in matched fixed; do
  for a in 0.1 0.2 0.3 0.4 0.5 0.6 0.7 0.8 0.9 1.0; do
    echo "$a 256 15000 $mode"
    echo "$a 1024 40000 $mode"
  done
done | xargs -P "$JOBS" -L 1 sh -c \
  '"$0/lf1_dump" "$1" "$2" "$3" "$4" "$0/lf1_$4_L$2_a$1.bin"' "$OUT"
"$PY" lf1_check.py "$OUT"/lf1_*.bin
