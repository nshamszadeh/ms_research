# Running the dropout simulations on ORCA

ORCA is PSU's Slurm cluster (https://orca.pdx.edu/). Calibration (OP1) runs entirely here (plan §5.2, first rule; §5.7, platform rule): results from ORCA and from the laptop are never mixed within a phase. The setup is described in `handoffs/HANDOFF_orca_setup.md`; its results are in `RESULTS.md`, "ORCA setup and H1 on ORCA".

## Layout on ORCA

```
~/research/
  ms_research/       clone of ms_research (this folder: simulations/dropout_verification/)
  spires-rl-1.0/     clone of SPIRES, branch nshamsza/fault-simulations
  orca_lib/          liblapacke.so -> the OpenBLAS module's libopenblas.so (see below)
~/venv/              Python 3.12.12 with numpy, scipy, optuna
```

The Makefile expects SPIRES at `../../../spires-rl-1.0` from this folder, so the two repositories sit side by side, as on the laptop. `env.sh` takes the root from `ORCA_ROOT` (default `~/research`).

## Environment (`env.sh`)

Every job sources `orca/env.sh`. It:
- loads `gcc/13.4.0`, `openblas/0.3.30-gcc-13.4.0` and `python/3.12.12-gcc-13.4.0`, after `module purge`;
- sets `CPATH`, `LIBRARY_PATH` and `LD_LIBRARY_PATH` for OpenBLAS, which the module doesn't set. The compiler flags stay the Makefile's (`-O2 -std=c11 -Wall -Wextra`): no `-march=native`, which would change rounding;
- sets `PY=~/venv/bin/python3` for the test scripts, and `OMP_NUM_THREADS=1`, `OPENBLAS_NUM_THREADS=1`;
- defines `orca_provenance`, which prints host, CPU, modules, versions and both repositories' commits at the top of each job log.

**Why `orca_lib/`.** ORCA's OpenBLAS has LAPACKE built in and no separate `liblapacke`, but the Makefile and the test scripts link with `-llapacke`. `orca_lib/liblapacke.so` is a symbolic link to the module's `libopenblas.so`, so `-llapacke` resolves to the same library and nothing in the code changes. It was created by hand on 2026-12-24:

```bash
mkdir -p ~/research/orca_lib
ln -s /software/spack/v1.1.1/opt/spack/linux-zen4/openblas-0.3.30-3hq57wwe4medd2x4xv5fozozjuakacdt/lib/libopenblas.so \
      ~/research/orca_lib/liblapacke.so
```

**Frozen for the phase.** The modules, the OpenBLAS path, the Python and the binaries in `build/` stay fixed once calibration starts. A change means rebuilding, rerunning H1 and telling the user.

## Jobs

Submit from the simulation folder. Logs go to `orca/logs/` (not tracked).

| Script | What | Resources |
|---|---|---|
| `node_job.sbatch` | template for OP1 jobs: one whole node, provenance header, refuses a stale build; copy it and fill in the WORK section. Not run as is | `short`, whole node (`--exclusive`), 4 h |
| `build.sbatch` | builds SPIRES and the harness on a compute node, then checks one run's provenance | `short`, 8 cores, 30 min |
| `h1.sbatch` | H1: determinism at 1 and 4 threads, throughput alone and under 1–64 concurrent copies | `short`, whole node (`--exclusive`), 1 h |
| `tests.sbatch` | the eight test scripts in turn (TK1, FP1, OP2 tooling, ridge numerics, H6, mean shift, LF1, LF6/LF9); refuses to run if `build/` is missing or out of date; ends with one line per script (exit code, wall time). TK1 and LF6/LF9 exit nonzero by design (TK1c, DEBT TD3; LF6, DEBT TD2) | `short`, 32 cores, 1 h |
| `timing.sbatch` | run times for cost estimates: `mg_run` and `mg_op2` on `timing/t_a1.cfg` and `t_a03.cfg` (α = 1 and 0.3, `train = 20000`, `lambda = auto`; copies of two probe configs), alone and 60 at once; seeds 1–60, not calibration seeds. Timing only | `short`, whole node (`--exclusive`), 1.5 h |
| `op1_tests.sbatch` | the OP1 driver's known-answer tests, no simulations: `tests/analysis/test_op1.py`, `test_op1_driver.py`, `test_op1_search.py` (the Optuna search: minimum, replay, resume, killed mid-batch) | `short`, 2 cores, 1 h |
| `op1_stage.sbatch` | one OP1 stage: `sbatch orca/op1_stage.sbatch <stage> [options]` runs `analysis/op1_calibrate.py` with `--out results/op1/mackey_glass --jobs 60`; refuses a stale build; exit 3 means "stop for the user" | `short`, whole node (`--exclusive`), 4 h |
| `optuna_smoke.sbatch` | runs `optuna_smoke.py check`: Stage 1's Optuna settings on a synthetic objective (no simulations); replay (same seed, same trials) and resume (stop after 2 batches, restart from the journal) for two seeding schemes: one sampler per process, and a fresh sampler per batch seeded with seed + batch index | `short`, 1 core, 20 min |

`build.sbatch` builds SPIRES with `ARFLAGS=rcsD RANLIB="ranlib -D"`. ORCA's `ar` and `ranlib` otherwise stamp the archive with times and user ids, so `libspires.a`, and the `spires_lib_sha` that every run records, would change on each rebuild of the same code. The job builds SPIRES twice and stops if the two libraries differ.

Build on a compute node, never the login node: the login node is an Intel Xeon, the compute nodes are AMD EPYC 9534, and OpenBLAS picks its kernels for the CPU it runs on.

## H1: the cross-node check

Run `h1.sbatch` once on each node type:

```bash
sbatch --constraint=l40s orca/h1.sbatch
sbatch --constraint=a30  orca/h1.sbatch
```

Then compare the determinism hashes of the two jobs (replace the job ids):

```bash
diff <(grep ^HASH orca/logs/h1_<jobA>/det_1.txt) <(grep ^HASH orca/logs/h1_<jobB>/det_1.txt) && echo "nodes agree"
```

Pass: identical. If they differ, stop: calibration would have to be pinned to one node type.

## Measured (2026-12-24; RESULTS "ORCA setup and H1 on ORCA")

- One copy at L = 1024: 1 451 steps/s. The node total is 7.5–8.1 × 10⁴ steps/s at 60–64 copies, and scaling is perfect to 32 copies.
- Run times, 20 000-step training window:
  - `mg_run`: 25 s alone, 30.5 s with 60 running at once;
  - `mg_op2`: 135 s alone, 149 s with 60 at once.
- **Optuna:** use a fresh `TPESampler` before every batch, seeded 20261222 + batch index. With one sampler per process, a search resumed from its journal does not repeat the uninterrupted one (`optuna_smoke.py`).

## ORCA facts (checked 2026-12-24)

- 25 compute nodes, `orcaga01`–`orcaga25`, each one AMD EPYC 9534 (64 cores, 1 thread per core, 4 NUMA nodes) with about 570 GB of memory. GPU types: `l40s` on orcaga01–06, `a30` on orcaga07–25 (not used here). Login node: Intel Xeon Gold 6542Y.
- Rocky Linux 9.9; Slurm 25.05.9; Lmod with Spack-built modules.
- Partitions: `short` 4 h, `normal` (default) 1 day, `long` 7 days, `osg` 3 days. No per-user limits are set on the account.
