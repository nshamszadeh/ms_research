#!/bin/bash -l
# H1 on ORCA (plan §5.7 prerequisite): determinism at 1 and 4 threads, then
# throughput alone and under load, on one whole node. Submit from the
# simulation folder, once per node type, for the cross-node check:
#
#   sbatch --constraint=l40s orca/h1.sbatch
#   sbatch --constraint=a30  orca/h1.sbatch
#
# Then compare the two jobs' determinism hashes (orca/README.md, "H1").
# Logs and binaries go to orca/logs/h1_<jobid>/.
#SBATCH --job-name=dv_h1
#SBATCH --partition=short
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=64
#SBATCH --exclusive
#SBATCH --mem=64G
#SBATCH --time=01:00:00
#SBATCH --output=orca/logs/%x_%j.out

# -u only after env.sh: Lmod's module function reads unset variables.
set -eo pipefail
source "${ORCA_ROOT:-$HOME/research}/ms_research/simulations/dropout_verification/orca/env.sh"
set -u
orca_provenance

OUT="$SIM_DIR/orca/logs/h1_${SLURM_JOB_ID}"
cd "$SIM_DIR/tests/spires"
H1_COPIES="1 16 32 48 60 64" ./run_h1.sh "$OUT"

echo "==== determinism hashes (1 thread), for the cross-node comparison"
grep ^HASH "$OUT/det_1.txt" | sha256sum | cut -c1-16 | sed 's/^/  sha256 of the HASH lines: /'
echo "==== done $(date -Is)"
