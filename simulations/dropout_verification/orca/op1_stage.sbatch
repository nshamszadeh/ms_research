#!/bin/bash -l
# One OP1 stage on one whole node (plan §5.2; analysis/op1_calibrate.py).
# Submit from the simulation folder, with the stage and its options:
#
#   sbatch orca/op1_stage.sbatch stage1
#   sbatch orca/op1_stage.sbatch stage2
#   sbatch orca/op1_stage.sbatch stage3 --alpha 0.9 --start results/op1/mackey_glass/reference/alpha_1_reference_fixed.cfg
#   sbatch orca/op1_stage.sbatch activity --alpha 0.1 --points 0.3,0.3,0.11
#
# Fallback F1's widened search goes to its own folder, chosen with OP1_RES
# (the earlier search's folder is only read):
#
#   sbatch --export=ALL,OP1_RES=results/op1/mackey_glass_w1 orca/op1_stage.sbatch stage1 \
#       --range input_strength=0.05,40 --import-trials results/op1/mackey_glass/stage1/stage1_summary.json \
#       --batches 12 --sampler-seed 20261229 --no-enqueue
#
# Results go to results/op1/mackey_glass/ (not tracked), or to OP1_RES
# (relative to the simulation folder). Up to 60 runs at a
# time, each single-threaded (timing.sbatch measured the slowdown at 60).
# Stops on a stale build. The driver's exit code 3 means "stop for the user"
# (F1, F3b, F6, F9, or no stationary tie-break candidate).
#SBATCH --job-name=dv_op1
#SBATCH --partition=short
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=64
#SBATCH --exclusive
#SBATCH --mem=128G
#SBATCH --time=04:00:00
#SBATCH --output=orca/logs/%x_%j.out

set -eo pipefail
source "${ORCA_ROOT:-$HOME/research}/ms_research/simulations/dropout_verification/orca/env.sh"
set -u
orca_provenance
cd "$SIM_DIR"
if ! make -q all; then
    echo "build/ is missing or out of date: run orca/build.sbatch first"; exit 1
fi
[ $# -ge 1 ] || { echo "usage: sbatch orca/op1_stage.sbatch <stage> [options]"; exit 1; }
RES="$SIM_DIR/${OP1_RES:-results/op1/mackey_glass}"
mkdir -p "$RES"
echo "==== op1_calibrate.py $*"
set +e
"$PY" -I analysis/op1_calibrate.py "$@" --out "$RES" --jobs 60
rc=$?
set -e
echo "==== done $(date -Is), exit $rc"
exit $rc
