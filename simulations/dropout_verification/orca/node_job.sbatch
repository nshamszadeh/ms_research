#!/bin/bash -l
# Template for one whole-node job (HANDOFF_orca_setup.md, step 5): copy it,
# rename the job, and replace the WORK section. Submit from the simulation
# folder:
#
#   sbatch orca/<your copy>.sbatch
#
# Every OP1 job uses one node, runs single-threaded processes side by side
# (up to 60 at once: H1 and timing.sbatch measured the slowdown), never the
# GPUs, and refuses to start on a stale build. The provenance header
# (orca_provenance, from env.sh) goes at the top of the log.
#SBATCH --job-name=dv_node
#SBATCH --partition=short
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=64
#SBATCH --exclusive
#SBATCH --mem=128G
#SBATCH --time=04:00:00
#SBATCH --output=orca/logs/%x_%j.out

# -u only after env.sh: Lmod's module function reads unset variables.
set -eo pipefail
source "${ORCA_ROOT:-$HOME/research}/ms_research/simulations/dropout_verification/orca/env.sh"
set -u
orca_provenance

cd "$SIM_DIR"
# The binaries are fixed for the phase: stop if make would rebuild anything.
if ! make -q all; then
    echo "build/ is missing or out of date: run orca/build.sbatch first"; exit 1
fi
OUT="$SIM_DIR/orca/logs/${SLURM_JOB_NAME}_${SLURM_JOB_ID}"
mkdir -p "$OUT"

# ---- WORK: replace with the job's runs. Example: 60 mg_run at once. ----
# for s in $(seq 1 60); do
#     build/mg_run path/to/config.cfg "$s" "$OUT/run_s$s.json" > /dev/null &
# done
# wait
echo "template: no work defined"
# ---- end WORK ----

echo "==== done $(date -Is)"
