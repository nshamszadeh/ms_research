#!/usr/bin/env bash
# H1 (simulation_plan.md, Phase 0): runs t_h1_determinism at 1 and 4 threads
# and compares the per-case hashes (the cross-thread check), then runs the
# throughput benchmark alone and under concurrent load.
#
# Usage, from this folder:  ./run_h1.sh [outdir]
# Binaries and logs go to outdir (default: a temp dir).
# H1_COPIES sets the copy counts of the load test, space-separated; the
# default is the laptop's list. On ORCA (64 cores): H1_COPIES="1 16 32 48 60 64".
set -euo pipefail
S=../../../../../spires-rl-1.0
OUT=${1:-$(mktemp -d)}
H1_COPIES=${H1_COPIES:-"1 6 12 16 22"}
mkdir -p "$OUT"
LIBS="$S/lib/libspires.a -fopenmp -lopenblas -llapacke -lm"

gcc -O2 -std=c11 -I$S/include t_h1_determinism.c $LIBS -o "$OUT/t_h1"
gcc -O2 -std=c11 -I$S/include b_h1_throughput.c $LIBS -o "$OUT/b_h1"

echo "=== H1a/H1b determinism"
for t in 1 4; do
  OMP_NUM_THREADS=$t OPENBLAS_NUM_THREADS=$t "$OUT/t_h1" > "$OUT/det_$t.txt"
  tail -1 "$OUT/det_$t.txt" | sed "s/^/  $t thread(s): /"
done
if diff <(grep ^HASH "$OUT/det_1.txt") <(grep ^HASH "$OUT/det_4.txt") > /dev/null; then
  echo "  1 vs 4 threads: all $(grep -c ^HASH "$OUT/det_1.txt") hashes identical"
else
  echo "  1 vs 4 threads: HASHES DIFFER"
  diff <(grep ^HASH "$OUT/det_1.txt") <(grep ^HASH "$OUT/det_4.txt") || true
fi

echo "=== H1c throughput, one process, single-threaded"
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
printf "  %-15s %5s %6s %8s %12s %10s\n" type L inputs reset steps/s ms/step
for L in 64 256 1024; do
  for nin in 1 8 578; do
    "$OUT/b_h1" spiking $L $nin 0
  done
done
"$OUT/b_h1" linear 1024 8 0
"$OUT/b_h1" spiking 1024 578 60

echo "=== H1c throughput under load: k concurrent copies of (spiking, L=1024, 8 inputs)"
for k in $H1_COPIES; do
  for i in $(seq 1 $k); do "$OUT/b_h1" spiking 1024 8 0 > "$OUT/load_${k}_$i.txt" & done
  wait
  awk -v k=$k '{s+=$5; if (min==""||$5<min) min=$5; if ($5>max) max=$5}
       END {printf "  %2d copies: per copy mean %.0f, min %.0f, max %.0f steps/s; total %.0f steps/s\n", k, s/k, min, max, s}' \
      "$OUT"/load_${k}_*.txt
done
echo "Logs in $OUT"
