#!/bin/bash -l
# Run times for calibration's cost estimates (HANDOFF_orca_setup.md, step 8).
# Timing only: nothing here is an OP1 result, and the seeds (1-60) are not
# calibration seeds. Submit from the simulation folder, after build.sbatch:
#
#   sbatch orca/timing.sbatch
#
# On one whole node, for each of orca/timing/t_a1.cfg (alpha = 1) and
# t_a03.cfg (alpha = 0.3), both with train = 20000 and lambda = auto:
#   alone      one mg_run, then one mg_op2, nothing else running
#   loaded     60 mg_run at once (seeds 1-60), as in one Stage 1 batch;
#              then 60 mg_op2 at once (the most any stage runs together)
# Each run's wall time comes from /usr/bin/time; the job log ends with a
# table (min, median, max per case) and the batch's wall time. JSONs and the
# per-run times go to orca/logs/timing_<jobid>/.
#SBATCH --job-name=dv_timing
#SBATCH --partition=short
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=64
#SBATCH --exclusive
#SBATCH --mem=128G
#SBATCH --time=01:30:00
#SBATCH --output=orca/logs/%x_%j.out

# -u only after env.sh: Lmod's module function reads unset variables.
set -eo pipefail
source "${ORCA_ROOT:-$HOME/research}/ms_research/simulations/dropout_verification/orca/env.sh"
set -u
orca_provenance

cd "$SIM_DIR"
if ! make -q all; then
    echo "build/ is missing or out of date: run orca/build.sbatch first"; exit 1
fi
OUT="$SIM_DIR/orca/logs/timing_${SLURM_JOB_ID}"
mkdir -p "$OUT"
N=60

one() {  # binary cfg seed tag: run once, append "tag seed wall_s" to $OUT/times.txt
    local bin=$1 cfg=$2 seed=$3 tag=$4
    /usr/bin/time -f "$tag $seed %e" -a -o "$OUT/times.txt" \
        "build/$bin" "orca/timing/$cfg.cfg" "$seed" "$OUT/${tag}_s$seed.json" > /dev/null
}

batch() {  # binary cfg tag: N copies at once; prints the batch's wall time
    local bin=$1 cfg=$2 tag=$3 t0=$SECONDS
    for s in $(seq 1 $N); do one "$bin" "$cfg" "$s" "$tag" & done
    wait
    echo "$tag batch of $N: $((SECONDS - t0)) s wall" | tee -a "$OUT/batches.txt"
}

echo "==== alone"
for cfg in t_a1 t_a03; do
    one mg_run "$cfg" 1 "run_${cfg}_alone"
    one mg_op2 "$cfg" 1 "op2_${cfg}_alone"
done
echo "==== loaded: $N at once"
for cfg in t_a1 t_a03; do batch mg_run "$cfg" "run_${cfg}_x$N"; done
for cfg in t_a1 t_a03; do batch mg_op2 "$cfg" "op2_${cfg}_x$N"; done

echo "==== per-run wall time (s)"
"$PY" - "$OUT/times.txt" <<'EOF'
import sys, statistics as st
from collections import defaultdict
t = defaultdict(list)
for line in open(sys.argv[1]):
    tag, seed, wall = line.split()
    t[tag].append(float(wall))
print(f"  {'case':<22} {'runs':>4} {'min':>7} {'median':>7} {'max':>7}")
for tag in sorted(t):
    v = t[tag]
    print(f"  {tag:<22} {len(v):>4} {min(v):7.1f} {st.median(v):7.1f} {max(v):7.1f}")
EOF
echo "==== batches"; sed 's/^/  /' "$OUT/batches.txt"
echo "==== done $(date -Is)"
