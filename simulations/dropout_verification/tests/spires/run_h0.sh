#!/usr/bin/env bash
# H0 (simulation_plan.md, Phase 0): the SPIRES additions are opt-in. A program
# that uses only baseline API calls (h0_dump.c) must give byte-identical
# output when linked against the baseline commit and against the current
# working tree.
#
# Usage, from this folder:  ./run_h0.sh [base-commit] [outdir]
#   base-commit  default 811d1a0, the fault-injection port before the linear
#                neuron, A1, A2 and A5
#   outdir       default: a temp dir. The baseline is extracted there with
#                `git archive`, which reads the SPIRES repository and changes
#                nothing in it.
set -euo pipefail
S=$(cd ../../../../../spires-rl-1.0 && pwd)
BASE=${1:-811d1a0}
OUT=${2:-$(mktemp -d)}
mkdir -p "$OUT/base"
LIBS="-fopenmp -lopenblas -llapacke -lm"

echo "=== baseline $BASE: extract and build"
git -C "$S" archive "$BASE" | tar -x -C "$OUT/base"
make -C "$OUT/base" CC=gcc > "$OUT/base_build.log" 2>&1
gcc -O2 -std=c11 -I"$OUT/base/include" h0_dump.c "$OUT/base/lib/libspires.a" $LIBS -o "$OUT/h0_base"

echo "=== current working tree ($(git -C "$S" rev-parse --short HEAD)$(git -C "$S" diff --quiet -- src include || echo ', with uncommitted changes'))"
gcc -O2 -std=c11 -I"$S/include" h0_dump.c "$S/lib/libspires.a" $LIBS -o "$OUT/h0_current"

export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
"$OUT/h0_base" "$OUT/base.bin"
"$OUT/h0_current" "$OUT/current.bin"
if cmp -s "$OUT/base.bin" "$OUT/current.bin"; then
  echo "H0: pass, $(stat -c %s "$OUT/current.bin") bytes identical (W, V, spikes; fault at 400, restore at 700; alpha 0.3 and 1.0)"
else
  echo "H0: FAIL, outputs differ"; cmp "$OUT/base.bin" "$OUT/current.bin" | head -1
  exit 1
fi
