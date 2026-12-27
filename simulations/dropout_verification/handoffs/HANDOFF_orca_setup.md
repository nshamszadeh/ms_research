# Handoff: getting ORCA ready for calibration (Optuna search and method D)

**For:** an agent session that makes ORCA, PSU's Slurm cluster, a working platform for calibration (OP1). The job: the code there and built, the tests passing, the determinism and throughput check (H1) passing, a Python environment with numpy, scipy and Optuna, Slurm job templates, and measured run times. **No calibration runs.** Those belong to the calibration session (`handoffs/HANDOFF_calibration_method_D.md`), which starts once this one is done.

**Written:** 2026-12-24 by Claude, in the decisions session, at the user's request ("Let's get orca ready … create a handoff for an agent to work on setting up orca for optuna search and calibration").

**Status: DONE (2026-12-24, ORCA setup session).** ORCA is ready for calibration. Results: `RESULTS.md`, "ORCA setup and H1 on ORCA". What the calibration session needs: `handoffs/HANDOFF_calibration_method_D.md`, "ORCA: what is ready". Scripts: `orca/README.md`. Session log: `ms_research/ai_usage_logs/2026-12-24.md`, "ORCA setup session".
- **What was done differently from the plan below:**
  - The Optuna resume check was extended from "stop after 2 batches" to every batch boundary, plus a control. Stopping after 2 batches (40 trials) is exactly where TPE takes over from the startup trials, so it can't detect the lost sampler state.
  - Only the per-batch reseeding scheme passes, so the driver must use it.
  - The SPIRES build gained `ARFLAGS=rcsD RANLIB="ranlib -D"`.
  - The timing configs are tracked copies in `orca/timing/`, so the untracked `results/` folder was never copied to ORCA.
- **Left for the user:**
  - ~~approve or edit the drafted plan text in DEBT TD12~~: approved and applied 2026-12-25;
  - commit this session's files (done 2026-12-25, c0cf396).

**Paths:** relative to `ms_research/simulations/dropout_verification/` (the simulation folder) unless they start with `ms_research/`. The **plan** is `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`.

## Read first

1. **This file.**
2. **`handoffs/HANDOFF_general_simulations.md`, "Rules that are not obvious from the code".** They all apply.
3. **`handoffs/HANDOFF_open_decisions.md`, "How the user wants to work".** In short:
   - ask plain questions, one at a time, with no abbreviation-heavy multiple choice;
   - label recommendations as such and don't press;
   - judge per seed and list every miss;
   - check before you claim.
4. **Plan §5.7**: option (e) ORCA, "Rough expectation, to be measured" and its prerequisites, and the **platform rule**.
5. **Plan §5.2, "Implementing method D"**: the first rule (all of OP1 on ORCA), the code table, the known-answer tests, Stage 0, and Stage 1 (the Optuna search: synchronous batches of 20 trials × 3 seeds = 60 runs on one node).
6. **`README.md`**, "Requirements" and "Build": what the code needs and how provenance is recorded.
7. **`RESULTS.md`**, "H1: determinism and throughput (2026-12-15)": the laptop's results, which ORCA's are compared with.
8. **`DEBT.md`**: TD12 (platform; the ORCA prerequisites) and TD20's Optuna draft (why batches are synchronous).

## Rules for this task (in addition to the general ones)

- **The user owns the ORCA account, does all git, and submits every Slurm job.** Unless the user gives you a shell on ORCA, you write scripts and exact commands, the user runs them and pastes the output, and you judge it. Ask the user at the start which way they want to work.
- **Ask before installing anything**, even in the user's home directory. Say what, where and why. Never install system-wide.
- **Record every version:** gcc, OpenBLAS, LAPACKE, Python, numpy, scipy, Optuna, Slurm, the node's CPU model and the module list. Once calibration starts, these are frozen for the phase. A change means rerunning H1 and telling the user.
- **Keep the compiler flags exactly as the Makefile has them** (`-O2 -std=c11 -Wall -Wextra`). Don't add `-march=native` or similar flags: they change rounding (fused multiply-add), so results would no longer be comparable with the tests' recorded numbers. Pass library locations through the environment (`CPATH`, `LIBRARY_PATH`, `LD_LIBRARY_PATH`), not by editing `CFLAGS`, so the recorded flags stay the same.
- **Don't use the GPUs.** These runs are CPU-only.
- **Nothing run here is an OP1 result.** Timing runs and test runs are reported in `RESULTS.md` as setup checks only.
- **Don't change the code's defaults.** In particular, the change of the training window to 20 000 steps belongs to the calibration session. For timing at 20 000 steps, set `train = 20000` in a copy of a test config.

## ORCA facts (checked on ORCA itself on 2026-12-24; the site, read 2026-12-15, was wrong in places)

- **Nodes:** 25 compute nodes, `orcaga01`–`orcaga25`. Each has one AMD EPYC 9534 (64 cores, 1 thread per core, 4 NUMA nodes), about 570 GB of memory and 4 GPUs. There are two GPU types, given as Slurm features: `l40s` on orcaga01–06 and `a30` on orcaga07–25. The CPU was confirmed on orcaga01 only; H1's cross-node check covers one node of each type.
- **Login node:** an Intel Xeon Gold 6542Y, a different CPU, so build and run only on compute nodes.
- **OS and scheduler:** Rocky Linux 9.9, Slurm 25.05.9.
- **Partitions:** `short` 4 h, `normal` (the default) 1 day, `long` 7 days, `osg` 3 days. The site said `normal` 7 days and `long` 20 days. Job arrays work. A job gets one core unless it asks for more. No per-user limits are set on the account. On 2026-12-24 only 0–2 nodes were completely free at a time, so whole-node jobs may queue.
- **Toolchain:** Lmod with Spack-built modules. gcc is 13.4.0, loaded by default (the site said 13.2.0).
  - OpenBLAS: module `openblas/0.3.30-gcc-13.4.0`. Single-threaded build, CPU kernels chosen at run time. LAPACKE and CBLAS are built into `libopenblas.so`, and there is no separate `liblapacke`. `~/research/orca_lib/liblapacke.so` links to the module's `libopenblas.so`, so `-llapacke` works without code changes (`orca/README.md`).
  - The module sets no `CPATH` or `LIBRARY_PATH`; `orca/env.sh` sets them.
- **Python:** the system Python (3.9) and the `python/3.12.12` and `python/3.14.0` modules have no numpy. The user's existing `~/venv` (built on `python/3.12.12-gcc-13.4.0`) has numpy 2.5.2, scipy 1.18.1 and Optuna 4.9.0.
- **Storage:** `/home` 100 GB, backed up; `/scratch` via `ws_allocate`, 30 days at most, 5 extensions. OP1's outputs are small JSONs, so `/home` is enough. (Storage not rechecked.)

## Order of work

**1. Getting the code onto ORCA.** Two repositories are needed: `ms_research` (this folder lives in it) and `spires-rl-1.0` (SPIRES). The Makefile expects SPIRES at `../../../spires-rl-1.0` relative to this folder, and `tests/spires/run_h1.sh` at `../../../../../spires-rl-1.0` relative to its own folder. So keep the same layout on ORCA: both repositories side by side under one directory.
- **On 2026-12-24 much of the harness and task code was uncommitted** (`git status` in `ms_research` lists modified files in `harness/`, `tasks/` and `tests/`). SPIRES had only its rebuilt `lib/libspires.a` modified, which is a build product.
- **Two ways to proceed, for the user to choose:**
  - (a) the user commits and pushes both repositories, then clones them on ORCA. The run JSONs then record clean commits. This is Claude's recommendation.
  - (b) the user copies the working trees, with their `.git` folders, by `rsync`. The JSONs then record "dirty" with a hash of the difference. That is traceable, but less clean.
- Run `git status` in both repositories and give the user the list of changed files, whichever way they choose.

**2. Toolchain.**
- `module avail` for gcc, OpenBLAS and LAPACK/LAPACKE (and `spack find` if Spack is there). The build needs `lapacke.h`, `cblas.h`, `libopenblas` and `liblapacke`, and gcc with OpenMP.
- If OpenBLAS or LAPACKE is missing, the fallback is to build OpenBLAS from source in the user's home, which includes LAPACKE by default. **Ask first**, and record the version and build options.
- Write down the exact module-load lines. Every job script will use them.

**3. Build.** Do it on a compute node, in a short interactive or batch job, not on the login node, which may have another CPU. Keep the resulting binaries fixed for the phase.
- `(cd ../../../spires-rl-1.0 && make CC=gcc)`, then `make` in this folder.
- Check one binary's provenance: `build/mg_run` on a test config writes `"meta"` with commits, dirty flags, hashes, host and CPU. Report it.

**4. Python.**
- Check `python3 -c "import numpy, scipy, optuna; print(numpy.__version__, scipy.__version__, optuna.__version__)"` with whatever Python the modules give. The user believes Optuna is installed on their ORCA account. This is not verified.
- If something is missing, propose a venv in the user's home and **ask** before creating it.
- The test scripts default to the laptop's Python (`PY=/home/spacebar/venv/bin/python3`). On ORCA, pass `PY=<the ORCA Python>`.

**5. Slurm templates** (new folder `orca/`, with a `README.md`):
- `orca/node_job.sbatch`, a template for one full node: `--nodes=1 --ntasks=1 --cpus-per-task=64`, partition `short` by default, the module loads, `OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`, and a provenance header in the log (`hostname`, `lscpu`, `module list`, the versions from step 4, `git -C … rev-parse HEAD` for both repositories).
- `orca/h1.sbatch` (step 6) and `orca/tests.sbatch` (step 7), built on that template.
- Keep the scripts free of the user's personal details beyond what the scheduler needs.

**6. H1 on ORCA (plan §5.7 prerequisite).** Run `tests/spires/run_h1.sh` as a job on one full node.
- **The load test's copy counts are the laptop's** (1, 6, 12, 16, 22). Add an option for them, for example an environment variable `H1_COPIES`, defaulting to the old list so laptop behaviour is unchanged. On ORCA, use `1 16 32 48 60 64`.
- **Pass criteria:**
  - determinism: all hashes identical at 1 and 4 threads, as on the laptop;
  - **new: across nodes.** Run the determinism binary on two different nodes (two jobs) and compare the hashes. Pass: identical. All nodes should have the same CPU. If two nodes differ, stop and tell the user, because OP1 would then have to pin one node type.
- **Report only:** whether ORCA's hashes equal the laptop's (`RESULTS.md`, H1). A difference is expected to be possible and is not a failure. It is why phases don't mix platforms.
- **Throughput:** steps/s per copy at each load, and the total. Compare with plan §5.7's expectation of the order of 10⁵ steps/s per node.

**7. Tests on ORCA.** One job running the test scripts with `PY=` set: `tests/tasks/run_tk1.sh`, `run_fp1.sh`, `run_op2.sh`, `run_ridge_numerics.sh`, `run_h6.sh`, `run_mean_shift.sh`; `tests/linear_model/run_lf1.sh`, `run_lf6_lf9.sh`.
- **Pass:** every test's pass or fail matches the laptop's in `RESULTS.md`. Two failures are expected and known: TK1c (DEBT TD3) and LF6 (DEBT TD2).
- Numbers may differ in the last digits. List every difference larger than that, and every changed verdict.

**8. Run times for calibration's cost estimates.** On one node, time:
- `build/mg_run` and `build/mg_op2`, alone and with 60 copies at once, on a copy of a probe config with `train = 20000`, at α = 1 and α = 0.3. The saved probe configs are in `results/op1_probe_2026-12-18/`; their README says which is which.
- From these, give the wall time of one Stage 1 batch (60 `mg_run` at once) and of the whole Stage 1 (12 batches, the local grid, and up to 10 `mg_op2`).

**9. Optuna smoke test** (`orca/optuna_smoke.py`; no simulations). This checks early what the calibration driver relies on. It does not replace that driver's own known-answer tests.
- On a synthetic objective (a quadratic in the log-scaled knobs, over the plan's Stage 1 ranges), use TPE, multivariate, with "constant liar", 40 random startup trials and a fixed seed. Ask for batches of 20 and report the results back in trial order, for 5 batches.
- **Replay:** a second process with the same seed must ask for identical parameters, trial for trial.
- **Resume:** with Optuna's journal file storage, stop after 2 batches, restart, and finish. The sequence must equal the uninterrupted one.
- If either fails, report it to the user before calibration starts: plan §5.2's reproducibility claim rests on it. Record the Optuna version and the storage class you used. The class names changed between Optuna versions, so check them for the installed one.

**10. Record and hand over.**
- `RESULTS.md`: a new entry "ORCA setup and H1 on ORCA" with versions, nodes, hashes, the cross-node result, throughput, the test verdicts and run times. Judge per node and per test, and list every miss.
- `DEBT.md`, TD12: what is done; the measured times. If they change plan §5.7's expectation or the §5.2 cost lines, draft the plan text for the user's approval. Don't edit the plan yourself.
- `handoffs/HANDOFF_calibration_method_D.md`, Stage 0: the ORCA paths, the module-load lines, the Python to use, the job template, and the measured times.

## Done when

- [x] Both repositories on ORCA in the expected layout, with the commits recorded.
- [x] SPIRES and the harness built on a compute node; one run JSON's provenance checked.
- [x] numpy, scipy and Optuna import; versions recorded.
- [x] H1 passes on ORCA, including the cross-node check.
- [x] Every test's verdict matches the laptop's (TK1c and LF6 fail, as known).
- [x] Run times measured; Stage 1's cost estimated.
- [x] The Optuna replay and resume checks pass: with a fresh sampler per batch only. With one sampler per process, resume fails after 1, 3 and 4 batches.
- [x] `orca/` scripts, `RESULTS.md`, DEBT TD12 and the calibration handoff updated.

## Not in scope

- Any calibration run, and the calibration driver itself.
- Changing the code's defaults (the training window belongs to the calibration session).
- SPIRES core code (the user's), the FPGA work (a separate session), and the N-MNIST and cart-pole pipelines.

## Open question for the user, from the decisions session

Optuna is not installed in the laptop's venv (`/home/spacebar/venv`). The calibration session may want it there to develop the driver and run its known-answer tests before using ORCA. Ask the user whether to install it there. Only ORCA runs count, and the replay test must pass on ORCA either way.

**Answered 2026-12-24 (ORCA setup session):** not for now. The user: "Since the check will only count when it runs on ORCA, let's skip running it locally for now." `orca/optuna_smoke.py` runs only on ORCA. The calibration session may ask again if it wants to develop the driver on the laptop.

## At the end of the session

- Log every task in `ms_research/ai_usage_logs/<date>.md`, and list the changed files at the end of each task.
- Mark this file done at the top, and update its row in `handoffs/README.md`.
- Update `handoffs/HANDOFF_general_simulations.md` ("Where things stand", "Next steps").
