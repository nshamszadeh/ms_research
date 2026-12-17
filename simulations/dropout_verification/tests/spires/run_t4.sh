#!/usr/bin/env bash
# T4 (simulation_plan.md, Phase 0): FLIF_GL_LINEAR reservoir vs an independent
# numpy implementation of eq:linfor.
#
# Usage, from this folder:  ./run_t4.sh [outdir]
# The dumps (about 35 MB) and the binary go to outdir (default: a temp dir).
set -euo pipefail
S=../../../../../spires-rl-1.0
PY=${PY:-/home/spacebar/venv/bin/python3}
OUT=${1:-$(mktemp -d)}
mkdir -p "$OUT"
gcc -O2 -std=c11 -I$S/include t4_linear_dump.c $S/lib/libspires.a \
    -fopenmp -lopenblas -llapacke -lm -o "$OUT/t4_dump"
OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 "$OUT/t4_dump" "$OUT"
"$PY" t4_reference.py "$OUT"/t4a_0.3.bin "$OUT"/t4a_0.7.bin "$OUT"/t4a_1.0.bin \
    "$OUT"/t4b.bin "$OUT"/t4c.bin "$OUT"/t4d.bin
