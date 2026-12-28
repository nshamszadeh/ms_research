# Dropout simulations: build and run

Code and tests for the thesis experiments on neuron dropout in fractional-order (GL-FLIF) spiking reservoirs. The design is in `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`.

This file covers how to build and run. For the rest:
- where the work stands and what is next: `handoffs/HANDOFF_general_simulations.md`. Handoffs for sessions with a narrower job are in the same folder; `handoffs/README.md` lists them;
- what was tested, with numbers: `RESULTS.md`;
- deferred items: `DEBT.md`;
- SPIRES defects and workarounds: `SPIRES_BUGS.md`;
- test IDs, abbreviations and symbols in plain words: `GLOSSARY.md`.

## Requirements

- SPIRES at `../../../spires-rl-1.0` (override with `make SPIRES=...`), built first:
  `(cd ../../../spires-rl-1.0 && make CC=gcc)`.
- `gcc`, OpenBLAS, LAPACKE, OpenMP.
- Python with numpy and scipy: `/home/spacebar/venv/bin/python3` on the laptop (the system Python has no numpy). Scripts take another one through `PY=...`.
- Run single-threaded: `export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`. The scripts set this themselves.

## Build

```
make          # everything into build/
make clean
```

Every binary embeds its provenance, and every run's JSON reports it under `"meta"`:
- the commit of SPIRES and whether its source differs from it (ignoring the rebuilt `lib/libspires.a`), with a hash of any such difference;
- a hash of the `libspires.a` that was linked;
- the commit of `ms_research` and whether this folder's code differs from it;
- a hash of the binary's own source files;
- the compiler flags, host, CPU and thread settings.

The Makefile header says exactly how each value is computed. Results are bitwise reproducible only on the same machine and build: don't mix laptop and ORCA runs within one experiment phase.

## Layout

```
README.md            this file
Makefile
RESULTS.md, DEBT.md, SPIRES_BUGS.md, GLOSSARY.md
handoffs/            HANDOFF_<purpose>.md, one per kind of agent session; README.md lists them
harness/             harness.{h,c}  fresh reservoir per run, seed streams, config files,
                                    nested faults, ridge readout, NRMSE, run metadata
                     op2.{h,c}      operating point of a fault-free run (rates, gamma by replay, g0)
                     op3.{h,c}      stationarity of the firing rates
                     regime.{h,c}   irregularity (CV of ISIs) and synchrony (pairwise count correlation)
tasks/mackey_glass/  mg.{h,c}       Mackey-Glass generator
                     mg_task.{h,c}  series, segments and task config keys (shared)
                     mg_run.c       one (config, seed): readout, then NRMSE at each fault fraction
                     mg_op2.c       one (config, seed): OP2, OP3 and the regime descriptors on the golden run
                     mg_wo1.c       one (config, seed): WO1 washout convergence, two copies from different starts
                     mg_pick_lambda.py  one lambda per alpha from the calibration seeds' runs
analysis/            mean_shift.py  predicted mean shift delta*_L(S), its output effect m(S), M(alpha)
                     op1_probe.py   OP1 mapping probe: highest g0*G_DC with the activity rule met (DEBT TD20)
                     op1_calibrate.py  OP1 method D driver, one subcommand per stage (plan §5.2)
                     op1_lib.py     method D's rules as pure functions (bands, d, verdicts, matching loop, WO1)
                     op1_search.py  Stage 1/5 Optuna search: synchronous batches, per-batch reseeding, resume
                     op1_runner.py  resumable parallel runner: retry once, then a failed run
tests/spires/        SPIRES-level tests (Phase 0)
tests/linear_model/  linear-model tests (Phase 1)
tests/tasks/         task, protocol and harness tests (Phase 0 and 2)
tests/analysis/      OP1 driver tests on synthetic inputs (no simulation)
build/, results/     generated; ignored by git (.gitignore)
```

Not there yet, but listed in the plan (§7): `tasks/nmnist/`, `tasks/cartpole/`, the rest of `analysis/` (S(f), f₅₀, bootstrap, rankings), `figures/` and `experiments/` (one calibrated config per task and α).

## Running one experiment run

```
build/mg_run <config> <seed> <out.json> [pred.txt|- [W.bin]]
build/mg_op2 <config> <seed> <out.json> [tol]
```

To get the predicted mean shift of one (config, seed), run both with the same config and seed, with `W.bin` given to `mg_run`, then:

```
/home/spacebar/venv/bin/python3 analysis/mean_shift.py predict run.json W.bin op2.json -o pred.json
/home/spacebar/venv/bin/python3 analysis/mean_shift.py score pred_seed*.json      # M(alpha), one config
```

The linear neuron needs no `op2.json`. The header of `mean_shift.py` lists its formulas and the choices still open (DEBT TD17, TD19).

A config file is `key = value` lines, with `#` starting a comment. Unknown keys are an error, which catches typos. The keys are listed in:
- `harness/harness.h` (`hr_config_read`) for the reservoir;
- `tasks/mackey_glass/mg_task.h` for the task.

`tests/tasks/tk1c_states.cfg` is a small example.

The seed sets three independent random streams: the weights, the task data and the fault order. So a given seed gives the same weights and fault order at every α; that pairing is what lets α be compared seed by seed.

To fix λ once per α (plan §5.3):
1. run the calibration seeds of one calibrated config with `lambda = auto`;
2. run `tasks/mackey_glass/mg_pick_lambda.py` on their JSON files;
3. put the line it prints into the config.

## Tests

Each script runs from its own folder, rebuilds as needed and prints pass or fail per check. Outputs go to the given folder, or to a temporary one if none is given.

| Script (folder) | What it checks | Time |
|---|---|---|
| `run_h0.sh` (`tests/spires`) | H0: SPIRES additions leave old behaviour bitwise unchanged | not recorded |
| `run_h1.sh` (`tests/spires`) | H1: determinism across threads; throughput | not recorded |
| `run_t4.sh` (`tests/spires`) | T4: linear reservoir against numpy | not recorded |
| other `tests/spires/*.c` | T5, T6, A1, A2, A5, step 5, allocation failure; build line in each file's header | not recorded |
| `run_lf1.sh` (`tests/linear_model`) | LF1: mean shift of the survivors | ~4 min with 16 jobs |
| `run_lf6_lf9.sh` (`tests/linear_model`) | LF6 (gain shrinkage, **fails**, see RESULTS) and LF9 (rescaling) | ~2 min |
| `run_tk1.sh` (`tests/tasks`) | TK1: Mackey-Glass generator, constant-prediction NRMSE, ridge, fault-free sanity run (TK1c **fails** until rechecked after calibration) | ~1 min |
| `run_fp1.sh` (`tests/tasks`) | FP1: fault order, nested sets, persistence, pairing across α | ~10 s |
| `run_op2.sh` (`tests/tasks`) | H5 (single-neuron reference), OP3 tool, regime tool (`regime_unit`, `regime_check.py`), OP2 tool on one run | ~70 s |
| `run_ridge_numerics.sh` (`tests/tasks`) | readout solve against an SVD reference on real features; give calibrated configs after OP1 | ~30 s |
| `run_h6.sh` (`tests/tasks`) | H6: linear neuron's step response against the plan's Appendix A table | ~1 s |
| `run_mean_shift.sh` (`tests/tasks`) | the mean-shift tool: δ* against LF1's steady states, the whole chain on a linear reservoir; spiking preview reported | ~75 s |
| `run_wo1.sh` (`tests/tasks`) | the WO1 tool: identical copies give 0, its readout equals `mg_run`'s, both copies have `mg_run`'s hash; T_conv reported on an untuned config | ~2 min |
| `test_op1.py` (`tests/analysis`) | OP1 driver rules on synthetic inputs: objective and pooling (against `mg_pick_lambda.py`), bands and floors, d, both verdicts, edge, tie-break, matching loop (cap, shifts, retargets, mean switch, F3a, F7), WO1's T_conv, runner retry | ~2 s |
| `test_op1_driver.py` (`tests/analysis`) | the driver end to end with fake `mg_run`/`mg_op2`/`mg_wo1` programs; Stage 1's part needs Optuna | ~1 min |
| `test_op1_search.py` (`tests/analysis`) | the Optuna search on a synthetic objective: minimum, replay, resume, killed mid-batch; needs Optuna (ORCA: `orca/op1_tests.sbatch`) | under 1 min on ORCA (whole job 376164: 1 min) |

Run any binary directly only with `OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1` set. Without them, SPIRES's OpenMP loop spins one thread per core around every step. A one-neuron test that takes 0.15 s ran for over 8 minutes at 2000% CPU before it was stopped.

The test IDs are explained in `GLOSSARY.md`, and the criteria are in plan §6.
