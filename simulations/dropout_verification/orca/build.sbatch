#!/bin/bash -l
# Build SPIRES and the harness on a compute node, then check one run's
# provenance. Submit from the simulation folder:
#
#   sbatch orca/build.sbatch
#
# Not on the login node: it has a different CPU (Intel Xeon), and OpenBLAS
# chooses its kernels by CPU at run time. The binaries built here are kept
# fixed for the phase.
#SBATCH --job-name=dv_build
#SBATCH --partition=short
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=8
#SBATCH --mem=16G
#SBATCH --time=00:30:00
#SBATCH --output=orca/logs/%x_%j.out

# -u only after env.sh: Lmod's module function reads unset variables.
set -eo pipefail
source "${ORCA_ROOT:-$HOME/research}/ms_research/simulations/dropout_verification/orca/env.sh"
set -u
orca_provenance

echo "==== SPIRES"
# ARFLAGS=rcsD and RANLIB="ranlib -D": ORCA's GNU ar and ranlib (2.35)
# otherwise store timestamps and uid/gid in the archive, so libspires.a, and
# the spires_lib_sha every run records, would change on every rebuild of
# identical code. D writes zeros, as the laptop's tools do by default. Both
# are needed: tested 2026-12-24, ranlib without -D re-stamps an archive that
# ar built with D. Not compiler flags: the code is unchanged.
spires_build() { (cd "$SPIRES_DIR" && make clean >/dev/null && make CC=gcc ARFLAGS=rcsD RANLIB="ranlib -D" -j "$SLURM_CPUS_PER_TASK"); }
spires_build
first=$(sha256sum "$SPIRES_DIR/lib/libspires.a" | cut -d' ' -f1)
# Build it again a few seconds later: the library must be byte-identical.
sleep 2
spires_build > /dev/null 2>&1
second=$(sha256sum "$SPIRES_DIR/lib/libspires.a" | cut -d' ' -f1)
ar tv "$SPIRES_DIR/lib/libspires.a" | head -2 | sed 's/^/  ar member: /'
echo "libspires.a sha256: $first"
if [ "$first" = "$second" ]; then
    echo "  rebuilt: identical (reproducible)"
else
    echo "  rebuilt: DIFFERENT ($second); the library is not reproducible"; exit 1
fi

echo "==== harness"
cd "$SIM_DIR"
make clean >/dev/null
make -j "$SLURM_CPUS_PER_TASK"
ls -l build/
sha256sum build/* | sed 's/^/  /'

echo "==== provenance check: mg_run on tests/tasks/fp1_task.cfg, seed 1"
out="orca/logs/build_check_${SLURM_JOB_ID}.json"
( cd tests/tasks && /usr/bin/time -f "wall %e s, max RSS %M KB" "$SIM_DIR/build/mg_run" fp1_task.cfg 1 "$SIM_DIR/$out" )
"$PY" -c 'import json, sys; d = json.load(open(sys.argv[1])); print(json.dumps(d.get("meta"), indent=2))' "$out"
echo "==== done $(date -Is)"
