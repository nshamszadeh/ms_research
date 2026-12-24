# ORCA environment for the dropout simulations. Source it; don't run it.
#
#   source orca/env.sh            (from the simulation folder, or any path)
#
# Sets the modules, library paths and thread counts every ORCA job uses, and
# defines orca_provenance, which prints a header for the job log. Frozen for a
# phase: changing a module or path here means rerunning H1 (orca/README.md).

# Folder layout on ORCA: both repositories side by side under one root, as on
# the laptop. ORCA_ROOT can be overridden; the default is where they were
# cloned on 2026-12-24.
ORCA_ROOT="${ORCA_ROOT:-$HOME/research}"
SIM_DIR="$ORCA_ROOT/ms_research/simulations/dropout_verification"
SPIRES_DIR="$ORCA_ROOT/spires-rl-1.0"

module purge
module load gcc/13.4.0 openblas/0.3.30-gcc-13.4.0 python/3.12.12-gcc-13.4.0

# The OpenBLAS module sets no compiler paths, so give them through the
# environment (never through CFLAGS, whose recorded value must stay the
# Makefile's). Its LAPACKE is built into libopenblas; there is no separate
# liblapacke, so orca_lib/ holds liblapacke.so -> libopenblas.so for the
# Makefile's and test scripts' -llapacke.
OPENBLAS_PREFIX=/software/spack/v1.1.1/opt/spack/linux-zen4/openblas-0.3.30-3hq57wwe4medd2x4xv5fozozjuakacdt
export CPATH="$OPENBLAS_PREFIX/include${CPATH:+:$CPATH}"
export LIBRARY_PATH="$ORCA_ROOT/orca_lib:$OPENBLAS_PREFIX/lib${LIBRARY_PATH:+:$LIBRARY_PATH}"
export LD_LIBRARY_PATH="$OPENBLAS_PREFIX/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

# Python for the test checkers and Optuna (numpy, scipy, optuna); the test
# scripts take it as PY=.
export PY="$HOME/venv/bin/python3"

# One thread per process unless a job says otherwise. Parallelism comes from
# running copies side by side.
export OMP_NUM_THREADS="${OMP_NUM_THREADS:-1}"
export OPENBLAS_NUM_THREADS=1

orca_provenance() {
    echo "==== provenance: $(date -Is)"
    echo "host: $(hostname)  job: ${SLURM_JOB_ID:-none}  partition: ${SLURM_JOB_PARTITION:-none}  cpus: ${SLURM_CPUS_PER_TASK:-?}"
    lscpu | grep -E '^(Model name|CPU\(s\)|Thread\(s\) per core|Core\(s\) per socket|Socket\(s\)|NUMA node\(s\))'
    echo "cpu flags sha256: $(lscpu | grep '^Flags' | sha256sum | cut -c1-16)"
    echo "kernel: $(uname -r)"
    echo "modules:"; module -t list 2>&1 | sed 's/^/  /'
    echo "gcc: $(gcc --version | head -1)"
    echo "openblas: $(grep -o 'OpenBLAS [0-9.]*' "$OPENBLAS_PREFIX/include/openblas_config.h" | head -1)  prefix: $OPENBLAS_PREFIX"
    echo "liblapacke.so -> $(readlink -f "$ORCA_ROOT/orca_lib/liblapacke.so")"
    echo "slurm: $(sinfo --version 2>/dev/null)"
    echo "python: $("$PY" -c 'import sys, numpy, scipy, optuna; print(sys.version.split()[0], "numpy", numpy.__version__, "scipy", scipy.__version__, "optuna", optuna.__version__)' 2>&1)"
    echo "ms_research: $(git -C "$ORCA_ROOT/ms_research" rev-parse HEAD) $(git -C "$ORCA_ROOT/ms_research" status --porcelain --untracked-files=no | grep -q . && echo dirty || echo clean)"
    echo "spires-rl-1.0: $(git -C "$SPIRES_DIR" rev-parse HEAD) $(git -C "$SPIRES_DIR" status --porcelain --untracked-files=no -- . ':(exclude)lib/libspires.a' | grep -q . && echo dirty || echo clean)"
    echo "OMP_NUM_THREADS=$OMP_NUM_THREADS OPENBLAS_NUM_THREADS=$OPENBLAS_NUM_THREADS"
    echo "===="
}
