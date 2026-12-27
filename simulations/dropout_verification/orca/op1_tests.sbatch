#!/bin/bash -l
# OP1 driver known-answer tests on ORCA, no simulations (plan §5.2,
# "Known-answer tests before any run"). Submit from the simulation folder:
#
#   sbatch orca/op1_tests.sbatch
#
#   tests/analysis/test_op1.py         the driver's rules on synthetic inputs
#                                      (also runs on the laptop)
#   tests/analysis/test_op1_driver.py  the driver end to end with fake
#                                      mg_run/mg_op2/mg_wo1 programs (Stage 1's
#                                      part needs Optuna)
#   tests/analysis/test_op1_search.py  the Optuna search on a synthetic
#                                      objective: minimum found, replay,
#                                      resume, killed mid-batch (needs Optuna)
# The simulation checks of mg_wo1 (tests/tasks/run_wo1.sh) are separate: they
# run simulations, so they come after gate G0.
#SBATCH --job-name=dv_op1_tests
#SBATCH --partition=short
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=2
#SBATCH --mem=8G
#SBATCH --time=01:00:00
#SBATCH --output=orca/logs/%x_%j.out

set -eo pipefail
source "${ORCA_ROOT:-$HOME/research}/ms_research/simulations/dropout_verification/orca/env.sh"
set -u
orca_provenance
cd "$SIM_DIR"
rc=0
export TMPDIR="$SIM_DIR/orca/logs/${SLURM_JOB_NAME}_${SLURM_JOB_ID}"
mkdir -p "$TMPDIR"
"$PY" -I tests/analysis/test_op1.py || rc=1
"$PY" -I tests/analysis/test_op1_driver.py || rc=1
"$PY" -I tests/analysis/test_op1_search.py || rc=1
echo "==== done $(date -Is), exit $rc"
exit $rc
