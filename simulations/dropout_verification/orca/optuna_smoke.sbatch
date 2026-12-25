#!/bin/bash -l
# Optuna replay and resume checks (HANDOFF_orca_setup.md, step 9; no
# simulations). Submit from the simulation folder:
#
#   sbatch orca/optuna_smoke.sbatch
#
# Journals and the trial sequences go to orca/logs/optuna_<jobid>/.
#SBATCH --job-name=dv_optuna
#SBATCH --partition=short
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=4G
#SBATCH --time=00:20:00
#SBATCH --output=orca/logs/%x_%j.out

# -u only after env.sh: Lmod's module function reads unset variables.
set -eo pipefail
source "${ORCA_ROOT:-$HOME/research}/ms_research/simulations/dropout_verification/orca/env.sh"
set -u
orca_provenance

"$PY" "$SIM_DIR/orca/optuna_smoke.py" check "$SIM_DIR/orca/logs/optuna_${SLURM_JOB_ID}"
echo "==== done $(date -Is)"
