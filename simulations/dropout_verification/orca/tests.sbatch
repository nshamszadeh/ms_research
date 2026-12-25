#!/bin/bash -l
# The test suite on ORCA (HANDOFF_orca_setup.md, step 7). Submit from the
# simulation folder, after build.sbatch:
#
#   sbatch orca/tests.sbatch
#
# Runs the eight test scripts one after another, each from its own folder,
# with PY from env.sh. A failing script doesn't stop the job: TK1c (DEBT TD3)
# and LF6 (DEBT TD2) are expected to fail. Every script's full output goes to
# orca/logs/tests_<jobid>/<name>.log and its outputs to .../<name>/; the job
# log ends with one line per script (exit code and wall time). Pass: every
# verdict matches the laptop's in RESULTS.md, judged by reading the logs.
#
# Sequential on purpose: each script calls make, and parallel makes on one
# build/ folder would race. LF1 runs its 40 processes 32 at a time.
#SBATCH --job-name=dv_tests
#SBATCH --partition=short
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=32
#SBATCH --mem=32G
#SBATCH --time=01:00:00
#SBATCH --output=orca/logs/%x_%j.out

# -u only after env.sh: Lmod's module function reads unset variables.
set -eo pipefail
source "${ORCA_ROOT:-$HOME/research}/ms_research/simulations/dropout_verification/orca/env.sh"
set -u
orca_provenance

OUT="$SIM_DIR/orca/logs/tests_${SLURM_JOB_ID}"
mkdir -p "$OUT"

# The build must already exist and be current: make -q exits nonzero if
# anything would be rebuilt, which would mean the binaries changed mid-phase.
if ! make -C "$SIM_DIR" -q all; then
    echo "build/ is missing or out of date: run orca/build.sbatch first"; exit 1
fi

summary=()
run() {  # name, folder, script, args...
    local name=$1 dir=$2; shift 2
    echo; echo "==================== $name ($dir/$1)"
    local t0=$SECONDS rc=0
    ( cd "$SIM_DIR/$dir" && "$@" ) 2>&1 | tee "$OUT/$name.log" || rc=$?
    summary+=("$(printf '%-16s exit %-3s %5d s' "$name" "$rc" $((SECONDS - t0)))")
}

set +e
run tk1             tests/tasks        ./run_tk1.sh            "$OUT/tk1"
run fp1             tests/tasks        ./run_fp1.sh            "$OUT/fp1"
run op2             tests/tasks        ./run_op2.sh            "$OUT/op2"
run ridge_numerics  tests/tasks        ./run_ridge_numerics.sh "$OUT/ridge_numerics"
run h6              tests/tasks        ./run_h6.sh
run mean_shift      tests/tasks        ./run_mean_shift.sh     "$OUT/mean_shift"
run lf1             tests/linear_model ./run_lf1.sh            "$OUT/lf1" 32
run lf6_lf9         tests/linear_model ./run_lf6_lf9.sh        "$OUT/lf6_lf9"
set -e

echo; echo "==================== summary (exit 0 = the script's own checks passed)"
printf '  %s\n' "${summary[@]}"
echo "  expected nonzero: tk1 (TK1c, DEBT TD3) and lf6_lf9 (LF6, DEBT TD2)"
echo "logs in $OUT"
echo "==== done $(date -Is)"
