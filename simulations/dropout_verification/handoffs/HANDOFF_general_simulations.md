# Handoff: dropout simulations (general)

**Update 2026-12-29:** for the user's main session (general thesis work, decisions, coordinating other sessions), start from `handoffs/HANDOFF_main_session.md`; it has the newer state of OP1 (Mackey-Glass kept as the first task, NARMA-n dropped, Stage 1 widened and explored) and the open items. This file's rules still apply; its "Where things stand" is dated where the two differ.

**Read this first.** It says where the work stands and what to do next, for a new agent session. Update it at the end of every session. Sessions with a narrower job have their own handoff in this folder (`handoffs/README.md` lists them); they still follow this file's rules.

**Paths:** relative to `ms_research/simulations/dropout_verification/` (the simulation folder) unless they start with `ms_research/`. This file lives in its `handoffs/` subfolder (moved there 2026-12-21; it was `HANDOFF.md` in the simulation folder).

**Last updated:** 2026-12-17, by Claude (session `badb33c4`); paths and pointers updated 2026-12-21; ORCA readiness added 2026-12-24 (ORCA setup session); plan update noted 2026-12-25.

## The project in one paragraph

The user's MS thesis studies how fractional-order (GL-FLIF) spiking reservoirs tolerate neuron dropout. The hypotheses, from the user's ECE 563 proposal §5:
- **H1:** integer order is more tolerant, measured by $f_{50}$.
- **H2:** the most tolerant α minimizes the linear model's predicted mean shift.
- **H3:** restoring the gain recovers ≥ 50% of lost skill.
- **H4:** fault-free performance and tolerance are anti-correlated.

The tasks are Mackey-Glass, N-MNIST and cart-pole, over α = 0.1–1.0 and fault fractions 0–0.40. Simulations run in SPIRES (`spires-rl-1.0`, branch `nshamsza/fault-simulations`).

## Read next, in this order

1. `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`. The plan: hypotheses, design, decisions (§9), tests (§6), order of work (§10). Read §3.3 (pitfalls) before writing any harness code.
2. `ms_research/technical_documents/metrics/experiment_metrics.tex`. The authority on metric definitions.
3. `RESULTS.md` (simulation folder): what has been tested, with numbers. `README.md` (simulation folder): how to build and run everything.
4. `SPIRES_BUGS.md` (simulation folder): known SPIRES defects and workarounds.
4a. `DEBT.md` (simulation folder): deferred items, meaning open questions, provisional choices, code shortcuts and documents behind the results, each with the milestone by which it must be resolved. Its "Reading guide" section tells the user what to read for each of their decisions. Check it before starting a milestone, and update it when an item appears or is resolved.
4a′. `handoffs/HANDOFF_open_decisions.md`: for a session that helps the user settle their open decisions. How the user wants to be asked, each decision with its current state, and what to change once it is made. `handoffs/HANDOFF_calibration_method_D.md`: for the session that implements and runs calibration (OP1) by method D, which the user chose on 2026-12-22 (DEBT TD20). `handoffs/HANDOFF_orca_setup.md` (2026-12-24): for the session that gets ORCA ready, which comes first, because all of OP1 runs on ORCA (user, 2026-12-22). `handoffs/HANDOFF_regime_rule.md` is done and kept for the record. `handoffs/HANDOFF_narma_viability.md` (2026-12-28): for the session that decides whether NARMA-n replaces Mackey-Glass as the first task; calibration of Mackey-Glass waits on its outcome.
4b. `GLOSSARY.md` (simulation folder): every abbreviation, test ID and symbol, in plain words, with where it is defined. The user asked for plain explanations (2026-12-17): when writing for the user, define terms or point here.
5. `ms_research/technical_documents/fault_theoretical_analysis/spires_additions_A1_A2_A5.md`: the SPIRES additions and the fresh-reservoir rule.
6. `ms_research/ai_usage_logs/` (latest dates): what was asked and done, in order.

## Rules that are not obvious from the code

- **Git:** the user does all source control. Never commit, push, branch, stash, reset or checkout. `git archive`, `log`, `show` and `status` are fine because they read only. At the end of each task, list the files you changed.
- **Who writes code:** the user writes core SPIRES code. Implement in SPIRES only when asked; otherwise specify and test. Tests, harness and analysis code in `ms_research` are the agent's to write.
- **Logging:** after every task, update `ms_research/ai_usage_logs/<YYYY-MM-DD>.md`: key prompts verbatim and a table of what was done, with provenance and files. Edit files with the Edit/Write tools, not shell redirection, so the hook records them.
- **Don't edit** `neuron_dropout_FOR.tex` or its supplement (never Lemma 1). `research/spires` (not `spires-rl-1.0`) is read-only.
- **Fresh reservoir per run** (plan pitfall 11): build from (calibrated config file, seed), destroy at the end, and never call `spires_restore_*` in the harness. Hash $W$ and $W_{\mathrm{in}}$ at build time into the run's JSON.
- **One platform per experiment phase:** results are bitwise-reproducible per machine and build only. Don't mix laptop and ORCA runs within a phase.
- **V_rest = 0** in every run (plan §5.1). **dt = 1** always (pitfall 7 and §5.8). **Pass a zero vector, never NULL**, to `spires_step` (bug B1). **Run single-threaded** (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`).
- **Harness:** all run code goes through `harness/harness.h`, which enforces the rules above (fresh reservoir with hash, V_rest = 0, dt = 1, no NULL step, nested chosen-index faults, readout outside SPIRES). It also owns the neuron parameter array, because SPIRES keeps the caller's pointer and re-reads it on reset (bug B10).
- **Tools:** build SPIRES with `make CC=gcc`, then `make` in this folder (binaries in `build/`). For numpy use `/home/spacebar/venv/bin/python3`; the system Python has none. For PDFs use `mutool draw -F txt`. Figures are pgfplots, not matplotlib.
- **Hardware (FPGA) work** belongs to a separate session. Don't start it here.

## Where things stand

**SPIRES: done for this study, and committed by the user as `fc80df2`.**
- The linear neuron `FLIF_GL_LINEAR`.
- A1 (`spires_read_input_currents`), A2 (`spires_read_input_weights`) and A5 (`spires_scale_recurrent_weights`, small design: a scaled reservoir refuses restore).

**Tests passed** (in `tests/spires/` unless noted; details in `RESULTS.md`; also H6 and the ridge numerics check in `tests/tasks/`, 2026-12-17):
- T5, step 5 and T6 (the linear neuron);
- A1 including the H3 replay, A2, A5;
- H0 (`run_h0.sh`, against `811d1a0`);
- H1 (`run_h1.sh`: determinism and throughput);
- T4 (`run_t4.sh`: the linear reservoir against numpy `eq:linfor`);
- the allocation-failure leak test;
- Phase 1, in `tests/linear_model/`: LF1 (`run_lf1.sh`, ε_δ ≤ 3e-13) and LF9 (`run_lf6_lf9.sh`, g restored to 3e-14).

**LF6 failed** (judged per seed; the user decided on 2026-12-17 not to use seed means). At N = 1000, 2 of 120 cases exceed 5%: Gaussian, heterogeneous γ, f = 0.4, seeds 6 and 10 (−5.0%, −5.8%). Part of each miss is the count-based formula ignoring γ heterogeneity, the rest a single-seed spectral fluctuation. It does not block H3: MX4 uses the measured c, which LF9 validates. See `RESULTS.md`, LF6. No follow-up has been decided.

**TK1 (Mackey-Glass pipeline) failed on TK1c only, which is to be rechecked after OP1** (`RESULTS.md`, TK1; with the new defaults, input tanh(x − 1) and horizon 6, TK1c is 0.595 and its 0.1 threshold must be restated, DEBT TD3). The harness (`harness/`), the generator and the task run (`tasks/mackey_glass/`) and `make` exist. TK1a, TK1b, the ridge check and determinism pass. With the plan's readout (post-reset V + bias), untuned α = 1 spiking reservoirs reach only NRMSE 0.33–0.71, against 0.1; adding the current input u_n as a feature gives 0.07, but changes what S(f) measures. **User decision (2026-12-17):** keep the plan's readout (states only) and recheck TK1c on the calibrated α = 1 configuration after OP1. The summer generator was wrong (wrong delay slots, other parameters) and was not ported.

**Debt work on 2026-12-17** (`DEBT.md`, `RESULTS.md`):
- The readout now solves by SVD with a rounding-noise cut. The normal equations had been inaccurate at small λ. The linear control's NRMSE moved from 0.060 to 0.045; the spiking results are unchanged.
- Runs record full build provenance, and a pairing fingerprint that stays equal across α after calibration (FP1i).
- H6 is saved as a file; OP3 and the λ-per-α tool exist.
- `README.md` was added.

**FP1, H5 and the OP2 tooling pass** (2026-12-17; `RESULTS.md`).
- `tasks/mackey_glass/mg_op2` measures rate, Ī, V̄, γ by replay and g₀·G_DC for one (config, seed) in about 70 s.
- H5 showed SPIRES's FLIF_GL equals the supplement's neuron bitwise, and that OP2's γ reproduces the supplement's values.
- Open definition: "active" for f_act means r > 0 or γ > 0. They differ by 24 of 400 neurons in the TK1c config.

**Finding from LF1:** at the matched operating point (D1), δ* has no direct ε_L dependence: G_DC cancels. H2's α-dependence must come from the measured (r, γ) and the readout.

**Decided:**
- **D1:** matched operating point; calibrate once at f = 0, then freeze.
- **D14:** the FPGA is tentatively N = 100, L = 1024.
- **V_rest = 0** and the fresh-reservoir rule.

**Open decisions** (plan §9):
- D1a–c: the g·G_DC target, per-task calibration, and the option (a) variant.
- D2–D13.
- **D15:** cart-pole runtime. It is ≈ 260 h at L = 1024 on the laptop, and ORCA is the proposed fix pending measurement.

**Measured:** 0.575 ms per step at N = 400, L = 1024, single-threaded. The laptop delivers only about 7.9 single-core equivalents under full load.

**OP1 (calibration) as of 2026-12-28 (`handoffs/HANDOFF_calibration_method_D.md`, Status).** The method D driver is written and tested (laptop and ORCA). Gate G0 is half done: washout, WO1, seeds and Stage 1's settings decided; the rest is open. Stage 1 ran on ORCA (job 377347) and stopped at F1: the lowest validation error (0.092) sits at the top of the `input_strength` range in a high-rate regime (0.32 spikes per step). The user decides next what to do about the edge (RESULTS, top entry; DEBT TD21), and has asked how well the six-step horizon suits a long-memory study (DEBT TD5, "Literature check"). **Update 2026-12-29:** Mackey-Glass stays the first task (NARMA-n dropped; TD22), IPC is to be added as a measure (TD23), and F1 was widened once and then explored (best 0.0746, levelling off at very strong drive). Current state and open items: `handoffs/HANDOFF_main_session.md`.

**ORCA is ready for OP1 (2026-12-24; RESULTS "ORCA setup and H1 on ORCA"; `orca/README.md`).**
- **Code:** both repositories are cloned under `~/research/` on ORCA. They reach it by the user committing and pushing, then `git pull` there.
- **Environment:** `orca/env.sh` (gcc 13.4.0, OpenBLAS 0.3.30, Python `~/venv` with numpy, scipy and Optuna 4.9.0).
- **Build:** byte-reproducible; see `orca/build.sbatch`.
- **H1 passes** on both node types with identical hashes, which differ from the laptop's. One node gives 7.5–8.1 × 10⁴ steps/s, against plan §5.7's expected 10⁵.
- **Tests:** every verdict matches the laptop's, and every simulation result agrees to all printed digits.
- **Run times:** `mg_run` 25 s alone, 30.5 s with 60 at once; `mg_op2` 135 s and 149 s. Stage 1 is about 10 min of wall time and 7.1 CPU-hours.
- **Optuna:** the driver must create a fresh sampler per batch, seeded 20261222 + batch index, or a resumed search won't repeat.
- **Plan updated 2026-12-25** with the measured costs, the corrected ORCA facts and the per-batch reseeding (DEBT TD12).
- **Working on ORCA:** the user may give Claude a shell there (`ssh orca`). Every file transfer and job submission is shown to the user first.

## Next steps

Milestone: **2027-01-01**, calibration, fault-free gate and pre-registered ranking (plan §1.1).

1. **The OP1 loop for Mackey-Glass.** **Update 2026-12-22:** the calibration method is decided: method D, plan §5.2. It replaces the loop described below (the activity band and the 0.8 target). Work from `handoffs/HANDOFF_calibration_method_D.md`. The text below is kept for its history and its λ, ridge-numerics and TK1c steps, which still apply after calibration. Claude recommended the laptop (about 2–3 CPU-hours; the user has not decided). The input encoding (tanh(x − 1)) and horizon (6 steps) are decided and implemented as the task defaults (2026-12-17, DEBT TD5; RESULTS "Mackey-Glass input encoding and horizon changed"). Watch in OP1: the untuned config now fires in sparse bursts and most neurons get γ flags (TD9). The final configs still need D2 (L), D1a (the target) and TD9 (γ for flagged neurons; moved before OP1 on 2026-12-18 because it sets g₀): see DEBT's reading guide. **Blocker found 2026-12-18 (DEBT TD20; RESULTS "OP1 feasibility probe at α = 1"):** at α = 1 no setting met both the activity rule and g₀·G_DC = 0.8 (best with the activity rule met: 0.485), so D1a must be settled with TD20 first. `mg_op2` now also reports the TD9 variants, and irregularity and synchrony (`regime` block). The user wants the activity rule itself justified by the literature (2026-12-18); a dedicated session works on that from `handoffs/HANDOFF_regime_rule.md`. The loop:
   - Start from the DC-normalized α = 1 values and run `mg_op2`.
   - Adjust `bias`/`input_strength` for activity and `spectral_radius` for g₀·G_DC; do the 10-seed check.
   - `mg_op2` also reports OP3 (stationarity; provisional details in DEBT TD18).
   - Then fix λ per config: `lambda = auto` runs of the calibration seeds, then `tasks/mackey_glass/mg_pick_lambda.py` (DEBT TD6).
   - Run `tests/tasks/run_ridge_numerics.sh` on the calibrated configs.
   - Save the configs in `experiments/`, and recheck TK1c at α = 1 (DEBT TD3).
   This is the critical path to Jan 1.
2. **Then:** run `analysis/mean_shift.py` (done 2026-12-18; RESULTS "Mean-shift prediction tool") on the calibrated configs for M(α), once the user has decided TD19 (post-reset correction, direct-channel mean, f_ref); the PL1 pilot, GT1 and PR1.
3. **When the user wants it:** a Slurm script to run `run_h1.sh` on one full ORCA node, to settle D15. The user submits jobs. ORCA facts are in `orca/README.md` (checked on ORCA 2026-12-24; the site was wrong about partitions and gcc). **Update 2026-12-24:** this is now a prerequisite of OP1, which runs on ORCA. It is covered by `handoffs/HANDOFF_orca_setup.md`. **Done 2026-12-24:** H1 passes on ORCA (see "Where things stand"). D15 itself, the MS1 platform, is still open (DEBT TD12), but ORCA's measured throughput puts cart-pole at about 1.9 node-days at L = 1024.

Also outstanding:
- TK2 (N-MNIST) and TK3 (cart-pole) pipelines. FP1 is done.
- Once OP1 gives calibrated operating points, LF1 and LF6 could be rerun with measured (γ, r) in place of the synthetic stand-in. In each driver the operating point is generated in one place, at the top of `main`.

## Housekeeping

- `lib/libspires.a` shows as modified in `spires-rl-1.0` after every rebuild. Mention it in the changed-files list; the user decides whether to commit it.
- The user committed this folder in `ms_research` `96c0ef5`. Later changes are uncommitted until the user commits them. `git status` shows what changed.
- Run JSON reports `ms_research_dirty: "yes"` whenever this folder's code differs from the last commit. Expected during development; it should read "no" for the runs whose provenance matters (PL1 on).
