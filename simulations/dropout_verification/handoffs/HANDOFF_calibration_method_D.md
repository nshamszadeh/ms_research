# Handoff: implementing calibration method D (OP1, Mackey-Glass first)

**For:** an agent session that implements and runs the calibration across fractional orders α chosen by the user: **method D, matching every order to the α = 1 task optimum.** Mackey-Glass comes first. N-MNIST and cart-pole follow only once their pipelines pass (TK2, TK3).

**Written:** 2026-12-22 by Claude, at the end of the regime-rule session (`handoffs/HANDOFF_regime_rule.md`, now done). That session read the literature, scored candidate rules, and wrote method D into the plan with the user.

**Status (2026-12-28, end of the second calibration session; next session starts here):**
- **Done:** the driver and its tests (2026-12-27; RESULTS "OP1 driver"); all pass on ORCA (jobs 376164, 377346). ORCA rebuilt at ee79787 (job 377345; `libspires.a` 4009b75c, same as H1's).
- **G0, part 1 (2026-12-28), decided:** washout 5120, fixed in advance and checked by WO1 at the reference; test length moved to PR1; WO1 passes or fails on the one-sided reading (two-sided recorded; plan updated); WO1's 10% / 512 / 5 kept, and if WO1 fails "we will adjust the gaps" first; seeds kept; Stage 1 settings changed to 960 trials (48 × 20, 100 random first) in wider ranges (plan updated). Details in DEBT TD5 and TD21.
- **Stage 1 ran (job 377347, 39 min) and stopped at F1:** best pooled validation NRMSE 0.0923 at `input_strength` 19.83, the top of its range; the error falls steadily with `input_strength`; the best trials fire at 0.32–0.34 spikes per step. With a rate cap of 0.15 the best is 0.224, of 0.25 it is 0.125. At equal rates the error depends on `input_strength`, not on `bias`. RESULTS, top entry. Runs saved on ORCA in `results/op1/mackey_glass/stage1/`; the driver reuses them.
- **First thing tomorrow, for the user (F1):** widen `input_strength`, accept the edge, or restrict Stage 1 by activity (changes method D). The user also asked about the literature for six-step Mackey-Glass: the 6 comes from feedforward work with delayed inputs, reservoir computing uses an 84-step free run, and the task's useful memory is a few tens of steps (DEBT TD5, "Literature check"). That bears on whether the horizon suits a study of long memory; raised, not proposed.
- **Then:** correct the plan's "why not wider still" sentence in Stage 1's "Ranges" (wrong as written; DEBT TD21), the rest of G0 (bands and floors, tie-break, cap, which mean-level verdict counts, TD9, TD18, TD21's two "(ask)" items), the two plan drafts in DEBT TD12 still awaiting approval, Stage 5's cost now that it inherits 960 trials (about 25 CPU-hours per order), and before Stage 2: `run_wo1.sh`, the reruns of the tests that used the old 10 000-step default.
- **On hold (user, 2026-12-28), after this Status was written:** whether Mackey-Glass stays the first task is being decided by a viability study of NARMA-n as its replacement (`handoffs/HANDOFF_narma_viability.md`; candidate design in `ms_research/technical_documents/fault_theoretical_analysis/narma_proposal.md`). Don't resolve F1 or continue G0 for Mackey-Glass until it reports. The driver, tests and ORCA setup carry over to either task.
- **Update 2026-12-29:** the NARMA-n study was dropped by the user ("Let's drop NARMA entirely in fact."); Mackey-Glass stays the first task (DEBT TD22). F1 and G0 for Mackey-Glass now wait only on the user's calibration decisions, tracked in `handoffs/HANDOFF_first_task_decisions.md` and DEBT TD21.
- **Not yet on ORCA:** the "best in this batch" log label in `analysis/op1_calibrate.py`, and today's DEBT, RESULTS, handoff and log edits (the user commits and pushes).

**Paths:** relative to `ms_research/simulations/dropout_verification/` (the simulation folder) unless they start with `ms_research/`. The **plan** is `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`.

## Read first

1. **This file.**
2. **Plan §5.2, "Calibration across α (OP1)".** This is the specification. Read all of it: the "Terms used in this section" table, "Method D" and "Implementing method D" (Stages 0–5, fallbacks F1–F9, and the washout check WO1 in Stages 2 and 4). This handoff points into §5.2 and does not repeat it. Where the two disagree, §5.2 wins, and you report the disagreement to the user.
3. **`handoffs/HANDOFF_general_simulations.md`, "Rules that are not obvious from the code".** They all apply.
4. **`handoffs/HANDOFF_open_decisions.md`, "How the user wants to work".** It applies. In short:
   - ask plain questions, one at a time, with no abbreviation-heavy multiple choice;
   - point to what to read;
   - label recommendations as such and don't press;
   - judge per seed and list every miss;
   - check before you claim.
5. **`DEBT.md`:** TD20 (the decision and its evidence), TD9 (γ rule), TD5 and TD6 (task settings, λ), TD18 (OP3 details), TD21 (calibration details, now proposed inside D), TD12 (platform).
6. **`RESULTS.md`**, the entries since 2026-12-18:
   - "Candidate activity rules scored on the probe points";
   - "Firing-regime descriptors";
   - "OP1 feasibility probe at α = 1", with its mapping probe and the α = 0.3 follow-up.
7. **`GLOSSARY.md`** for any term.

## The job, in plain words

Calibration sets three knobs for each order: `bias`, `input_strength` and `spectral_radius`. Method D has three parts:
- **Reference.** At α = 1, find the knob values with the lowest fault-free *validation* error on Mackey-Glass.
- **Targets.** Measure three statistics of the reference on 10 calibration seeds: mean firing rate, silent fraction and loop gain g₀·G_DC.
- **Matching.** At each α from 0.9 down to 0.1, tune the knobs until every calibration seed's three statistics fall inside the reference's bands (mean ± 3 standard deviations, with floors), and the run is stationary (OP3).

The product is one calibrated config per α in `experiments/mackey_glass/`, plus a `RESULTS.md` entry. The user decided D on 2026-12-22 ("Let's settle with D"). **Its numeric parameters are only proposed** (plan §9, D1d).

## Rules for this task (in addition to the general ones)

- **Ask before every stage's runs,** quoting the cost in CPU-minutes and the wall time on one ORCA node (up to 60 runs at a time). Always run single-threaded (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`).
- **All of OP1 runs on ORCA** (user, 2026-12-22; plan §5.2, "Implementing method D"). You write the Slurm scripts (one node per job: `--nodes=1 --ntasks=1 --cpus-per-task=64`, starting from `orca/node_job.sbatch`). Either the user submits them, or, if the user gives you a shell, you submit them after showing the user the exact command. Partitions: `short` (4 h) fits Stage 1. Development and the known-answer tests can be done on the laptop (Optuna is not installed there; see "ORCA: what is ready"), but no laptop run counts as an OP1 result.
- **Gates that need the user:**
  - **G0**, before Stage 1: confirm the prerequisites below.
  - **G2**, after Stage 2: the user reviews the reference before any matching.
  - **G4**, after Stage 4: the user approves the configs before they are used anywhere.
- **Stop and ask, don't decide, when:**
  - **F1:** the reference is still at a grid edge after two extensions;
  - **F3b:** an order can't reach the target mean rate or gain;
  - **F6:** at G2, the reference is mostly mean-driven or fails OP2's acceptance target;
  - **F9:** WO1 fails, i.e. the washout is shorter than the measured convergence time on some seed;
  - anything else would change a target, tolerance, cap, grid rule or seed set.
- **The plan is not yours to edit.** Draft any change (a deviation, a correction, a new number) and edit only after the user approves. Record every deviation in the config header and in `RESULTS.md`.
- **Validation error only** for choosing the reference and the tie-break. Never select on the test NRMSE, which is P(0), used by H1 and H4.
- **Same procedure at every α.** No hand-tuning of one order. If an order fails, that is a result: use the fallbacks.
- **Report per seed:** every miss, with its numbers. No rescue by seed means.

## Stage 0: what to settle with the user (gate G0)

Ask about these one at a time, in plain words. Point to the DEBT entry for each. The plan's proposal stands unless the user changes it.

| Item | State | Where to read |
|---|---|---|
| Horizon 6, input tanh(x − 1) | decided 2026-12-17 | DEBT TD5 |
| Training window 20 000 steps | **decided (user, 2026-12-22: "double the training window to 20 000 steps")**. **Default changed to 20 000 on 2026-12-27; the reruns below are still to do (before Stage 2).** Was: the code default is still 10 000 (`train` in `tasks/mackey_glass/mg_task.h`/`mg_task.c`): change the default, check which tests and configs rely on it (TK1, FP1, OP2/OP3 tooling, ridge numerics; some `.cfg` files set `train` explicitly), rerun them, and record any changed numbers in `RESULTS.md`. Re-time `mg_run` and `mg_op2` before quoting costs (plan §5.2, note before Stage 1) | plan §5.3; DEBT TD5 |
| Washout 5120, test 5000 | **washout 5120 and WO1's settings decided 2026-12-28 (one-sided reading); test length moved to PR1.** Was: proposed. The washout is now checked by WO1 (plan §5.2, Stage 2 step 5 and Stage 4; added 2026-12-22 with the user's approval), whose 10% tolerance, 512-step windows and 5-window plateau are also proposed. F9 covers a failure | DEBT TD5; plan D4 |
| History length L = 1024 | **decided (user, 2026-12-22: "keep L = 1024")**, after checking it against the FPGA resource budget; plan §5.1 and §9 updated | plan §5.1; `ms_research/technical_documents/fpga_design_log/resource_budget.pdf`, §§5–6, 9 |
| Calibration seeds 10001–10010; search seed 10001 | **kept as proposed at G0 (2026-12-28)** | DEBT TD21(b) |
| γ rule for g₀: slope(h), the current default | open (TD9). Proceed with the default; F4 covers a later change | DEBT TD9 |
| Tolerance 3σ with floors 5% (G), 2% (mean rate), 0.005 (silent fraction); tie-break; cap of 8 rounds | proposed (plan D1d) | plan §5.2, "Method D", item 3 |
| Platform: ORCA for all of OP1 | **decided (user, 2026-12-22); ready (2026-12-24).** OpenBLAS and LAPACKE available, SPIRES and the harness built on a compute node, H1 passing on both node types with identical hashes, the test suite matching the laptop, Optuna 4.9.0 importing, versions recorded. See "ORCA: what is ready" below. The measured run times and the per-batch reseeding are in plan §5.2 (applied 2026-12-25, DEBT TD12). Nothing to settle at G0 | DEBT TD12; plan §5.7 "Platform rule"; RESULTS "ORCA setup and H1 on ORCA" |
| Stage 1 and 5 search: Optuna TPE, ranges, 240 trials in batches of 20, seed 20261222, 5% edge rule, local grid; the saved probe point enqueued | **method decided (user, 2026-12-22); Stage 1's numbers changed at G0 (2026-12-28): 960 trials, 100 random first, ranges [0.05, 8], [0.05, 20], [−0.30, 0.50]; Stage 1 ran and stopped at F1 (see Status)** (D1d) | plan §5.2, Stage 1 and Stage 5; DEBT TD20, "Draft: an Optuna search" |
| Mackey-Glass gate threshold | **decided how and when (user, 2026-12-24): "set the gate at G2 from α = 1 data".** Nothing to settle at G0. At G2 the user states the threshold, and whether it applies per seed or to the seed mean, after seeing α = 1 data only. See "Order of work", step 5. (Earlier candidates, now set aside: ½ of persistence's NRMSE, about 0.41; the best memoryless predictor, 0.732.) | plan §5.2, "Gate G2"; plan §9; DEBT TD3; RESULTS "Mackey-Glass baselines at horizon 6" |
| Whether an order's 10-seed mean must also land near μ | **build it as a switch (user, 2026-12-22: "Add the mean-level condition as a switch").** Which setting judges pass is still open (R2) | plan §5.2, "Method D", item 3; Stage 3, step 5 |

If L or a length changes later, Stages 1–4 have to be repeated. Say so when you ask.

### ORCA: what is ready (ORCA setup session, 2026-12-24)

Details and every number: RESULTS "ORCA setup and H1 on ORCA"; `orca/README.md`.

- **Paths on ORCA:**
  - `~/research/ms_research` and `~/research/spires-rl-1.0`, side by side;
  - the simulation folder `~/research/ms_research/simulations/dropout_verification`;
  - `~/research/orca_lib/liblapacke.so`, a link to the OpenBLAS module's `libopenblas.so`;
  - Python `~/venv/bin/python3`.
- **How you work there:** the user may give you a shell (`ssh orca`). Read-only commands are fine. **Show the user every file transfer (`git pull`, `rsync`, …) and every job submission before running it.** Code reaches ORCA by the user committing and pushing, then `git pull` there. Results files (`results/`) are not tracked.
- **Environment:** every job does `source orca/env.sh`. It runs `module purge; module load gcc/13.4.0 openblas/0.3.30-gcc-13.4.0 python/3.12.12-gcc-13.4.0`, sets `CPATH`, `LIBRARY_PATH` and `LD_LIBRARY_PATH`, sets `PY` and one thread per process, and defines `orca_provenance` for the log header. Don't change it during OP1: a change means rebuilding and rerunning H1.
- **Build:** `sbatch orca/build.sbatch`. It builds SPIRES with `ARFLAGS=rcsD RANLIB="ranlib -D"` so `libspires.a` is byte-identical on every rebuild. Current build: 87c1a96, `spires_lib_sha` 4009b75c0c180a91. Every job script should refuse to start if `make -q all` fails.
- **Job template:** `orca/node_job.sbatch`: one whole node (`--exclusive`, 64 cores), `short`, provenance header, stale-build check, and a WORK section to fill. `orca/timing.sbatch` is a worked example of 60 runs at once.
- **Measured run times,** 20 000-step training window, one node, single-threaded, the same at α = 1 and α = 0.3:
  - `mg_run`: 25 s alone, 30.5 s median with 60 at once (batch of 60 in 31–36 s);
  - `mg_op2`: 135 s alone, 149 s with 60 at once (batch in 150–156 s).

  Stage 1 is then about 10 min of wall time and about 7.1 CPU-hours. Up to 32 runs at once keep single-run speed; at 60 each run is 10–22% slower. α = 0.1 and 0.2 are untimed.
- **Optuna, a requirement for the driver:** create a fresh `TPESampler` before every batch, seeded `20261222 + batch index`. Keep the other settings as plan §5.2: multivariate, `constant_liar=True`, `n_startup_trials=40`. Use the storage `optuna.storages.JournalStorage(optuna.storages.journal.JournalFileBackend(path))`.
  - With one sampler per process, a search resumed from its journal does not repeat the uninterrupted one, because the sampler's random state is not in the journal (`orca/optuna_smoke.py`, job 361827).
  - Resume only at a batch boundary. A job killed mid-batch leaves unfinished trials: decide a rule for them, for example discard and re-ask, and test it.
- **Laptop:** Optuna is not installed in the laptop's venv (user, 2026-12-24: skip for now). Develop the driver's Optuna parts on ORCA, or ask the user before installing it on the laptop.

## Order of work

1. **Write `analysis/op1_calibrate.py` and its known-answer tests** before any run (plan §5.2, "Code" and "Known-answer tests").
   - Reuse `analysis/op1_probe.py`: `gdc`, the config writer, the resumable parallel runner.
   - Validation error comes from `mg_run` with `lambda = auto`: the minimum over the `readout.validation` list, which holds [λ, NRMSE] pairs on the 80/20 split of the training window.
   - Pool over seeds as `tasks/mackey_glass/mg_pick_lambda.py` does.
   - Activity comes from `activity_train.mean_rate` and `activity_train.frac_silent` in the `mg_run` JSON.
   - G, OP3 and the regime measures come from `mg_op2` (`op2.g0_GDC`, `op2.td9_variants`, `op3.pass`, `regime`).
   - B's and C's reported measures come from `analysis/score_activity_rules.py`. Its `measures()` reads `mg_op2` JSONs, and also the config named in each JSON's `config_file`, joined to the results directory; an absolute path is used as is. Make sure that file still exists where the JSON says.
   - Test on synthetic JSONs with known answers: objective extraction and pooling, tolerance with floors, the distance d, the mean-level switch (both verdicts, including a case that passes per seed but fails on the mean), and the edge, cap and stop logic. Record the tests in `RESULTS.md`.
   - **WO1 driver** (plan §5.2, Stage 2 step 5). `mg_run` has fixed segments, so WO1 needs a small driver of its own:
     - two fresh reservoirs from the same (config, seed);
     - copy B's 5120-step prefix, from a Mackey-Glass pre-history drawn from a stream separate from the task stream (state which in the code and the run JSON);
     - the three windowed measures over the common 25 120-step segment;
     - the seed's fixed-λ readout (Stage 2, step 2) applied to both copies.

     Known-answer tests: two identical copies give T_conv = 0 and plateau 0; a synthetic, exponentially decaying difference gives the known T_conv. The 10% tolerance, 512-step windows and 5-window plateau are proposed (D4): make them options and record them in the output.
2. **Check that the two activity sources agree:** `mg_run`'s `activity_train` and `mg_op2`'s per-neuron rates should be over the same training window. Compare them at one point and report the numbers. Don't assume it.
3. **Gate G0.** It includes R2 from "Review points" below. (R1, the gate threshold, is settled at G2 instead.)
4. **Stage 1, the reference search** with Optuna (`analysis/op1_search.py`; about 800 runs; measured on ORCA: about 7.1 CPU-hours and about 10 minutes of wall time on one node, see "ORCA: what is ready"). Ask first. Its known-answer tests (plan §5.2) include the same-seed replay test: two searches on a synthetic objective must ask for identical parameters. If they don't, report it before any real search.
5. **Stage 2, characterizing the reference** (on ORCA about 27 CPU-minutes and under 3 minutes of wall time, plus a few for WO1). Then **gate G2.** Show the user, in plain words first and numbers after (plan §1.2, rule 7):
   - the knobs;
   - validation and test NRMSE per seed;
   - the targets and their bands;
   - the regime measures, including how many neurons are mean-driven;
   - WO1: T_conv and the plateau per seed and measure. If it fails, F9: stop and ask.

   **Then ask the user to set the Mackey-Glass gate** (plan §5.2, "Gate G2"):
   - Show the spread of pooled validation NRMSE over Stage 1's trials (best, quartiles, worst, and how it falls off around the reference), the reference's validation and test NRMSE per seed, and the baselines from `RESULTS.md` ("Mackey-Glass baselines at horizon 6": persistence 0.819, best memoryless 0.732, linear on 4 past values 0.198).
   - Ask two plain questions, one at a time: the threshold, then whether it applies per seed or to the seed mean. α = 1 must pass.
   - Record the rule, the date and the list of what was shown in `RESULTS.md` and in every config header. Draft the metrics document's gate cell for the user's approval (it is the user's document).
   - **Show no fractional order's task error before this.** No α < 1 runs on the task before G2, except activity-only checks. The gate doesn't change once Stage 3 starts.
6. **Stage 3, matching α = 0.9 … 0.1** (about 80 CPU-minutes per order, about 12 CPU-hours in all: a laptop estimate at the old window, so requote it from the measured ORCA times once the driver's round structure is known, as plan §5.2 now says). Ask before starting. Reporting after each order is fine; ask the user how often they want updates.
7. **Stage 4, the report.** Then **gate G4.**
8. **Stage 5 (OP1c, should):** each order's own optimum by the same search, about 7 CPU-hours and about 10 minutes of wall time per order (about 60 CPU-hours for all nine; plan §5.2, Stage 5; corrected 2026-12-27, the earlier text said "about 60 CPU-hours … per order"), as a job array of one node per order. Only if the user wants it. Before it runs, ask about the sampler-seed overlap between neighbouring orders (DEBT TD12, "Open, found while applying the text").

## What to expect (from the saved probes, `results/op1_probe_2026-12-18/`)

- **The α = 1 optimum is outside the old grid.** The best saved test NRMSE (0.214, seed 1, horizon 6, λ = 0.01) is at `spectral_radius` 1.5 and `input_strength` 2.5, the largest values tried. The plan's Optuna ranges extend to 5 and 12 (the grid it replaced reached 2.5 and 6.0); the edge rule F1 may still trigger.
  - These are test numbers. Selection must use validation error, so don't treat them as the answer.
- **The reference may be mean-driven.** Points near that optimum fire at 0.11–0.16 spikes per step with 5–8% silent. In this range almost every active neuron has mean free potential at or above threshold (RESULTS, "Candidate activity rules scored"). G2 and F6 exist for this.
- **Low orders get sparse and silent.** At α = 0.3, points with comparable mean rates had 11–26% silent neurons, so the silent-fraction target is the one most likely to fail. F3a drops it, labels the config "D-partial" and reports it.
- **The starting point overshoots at low α.** DC normalization sets `spectral_radius` about three times too high at α = 0.3. Stage 3 starts each order from the previous order's match for this reason.
- **Many γ flags.** With the tanh input, sparse configs get many flagged γ estimates (TD9). OP2's ≥ 80% acceptance target may be missed. Report it and don't block (F8).
- **Run times on the laptop:** `mg_run` takes about 10–17 s and `mg_op2` about 72 s, at both α = 1 and α = 0.3, single-threaded, with the old 10 000-step window. α = 0.1 and 0.2 are unprobed. **ORCA times, measured 2026-12-24** at the 20 000-step window: `mg_run` 25 s alone, 30.5 s with 60 at once; `mg_op2` 135 s and 149 s (see "ORCA: what is ready"). Check the first runs at each new order before quoting a total.
- **Untested here:** seeds 10001–10010 have never been run (all probes used seeds 1–3); values of `spectral_radius` above 1.5 and `input_strength` above 2.5; any α below 0.3.

## Review points (2026-12-22)

From a review of this handoff and plan §5.2 by the decisions session (Claude), at the user's request. **These are recommendations, not decisions.** Raise R2 with the user at G0, in plain words (R1 was settled on 2026-12-24: the gate is set at G2). Don't adopt any of them, or change the plan, without the user's approval. R3–R5 need no decision before Stage 1, but act on them where noted.

**R1. The gate threshold would block the H1 verdict. Settled 2026-12-24: the user sets the gate at G2 from α = 1 data (plan §5.2, "Gate G2"). Nothing to raise at G0.** The original note follows, for the record.
- Plan §9 still proposes a Mackey-Glass gate of NRMSE ≤ 0.1. The metrics document ("Fault-free gate", and the H1 definition) requires α = 1 to pass the gate for any H1 verdict.
- At horizon 6, the best α = 1 test NRMSE in the probes is 0.214, the linear control reaches 0.29, and persistence 0.82 (DEBT TD3). So under the 0.1 threshold, **α = 1 fails and there is no H1 verdict.**
- Method D places the fractional orders at a point matched to α = 1, not their own optimum: the best α = 0.3 probe point was 0.41. So the gate decides which orders H1 compares at all.
- Setting the gate after calibration is allowed by the pre-registration rule (calibration produces no faulted data). But setting it after seeing each order's P(0) could look tailored.
- **Recommendation:** state the gate as a rule before Stage 3. For example, "fault-free NRMSE below the linear control's (0.29)", or "at most half of persistence's".
- If the user changes it, draft the plan §9 and metrics text for approval (TD3).

**R2. The bands constrain each seed but not the order's mean. Decided in part (user, 2026-12-22): "Add the mean-level condition as a switch".**
- **Build:** a driver option (e.g. `--mean-condition on|off`), with its known-answer tests. For every order, compute and report **both** verdicts: the per-seed check alone, and the per-seed check plus the mean-level condition below. Record the switch setting in every config header and in the summary JSON.
- **When the switch is on, Stage 3 also:** aims refinement and the retarget step (step 5) at bringing the 10-seed means within the floors, not only every seed within its band. So the switch can change the knobs found, not just the verdict. If both verdicts are wanted for one order, run matching under the stricter setting and report the looser verdict from the same runs.
- **Still open, ask before Stage 3 is judged:** which setting is the pass criterion. Until the user decides, the plan as written (per-seed only) stands, and the other verdict is reported alongside it.
- **Plan text:** applied to plan §5.2, "Method D", item 3, with the user's approval (2026-12-22); D1d in §9 lists the open choice.

The original review note:
- Seed-to-seed spread measured on the saved probes (3 seeds each; `results/op1_probe_2026-12-18/`):

  | Point (sr, input, bias) | Mean rate sd | Silent fraction sd | Loop gain sd |
  |---|---|---|---|
  | α = 1 (0.75, 0.3, 0.11) | 2.0% | 0.012 (about 5 neurons) | 2.5% |
  | α = 1 (1.0, 1.0, 0.08) | 2.5% | 0.006 | 3.7% |
  | α = 0.3 (0.3, 0.3, 0.11) | 1.1% | 0.004 | 0.6% |
  | α = 0.3 (0.3, 0.6, 0.11) | 1.2% | 0.006 | 1.9% |

- At 3σ, the α = 1 loop-gain band could be about ±11%, wider than D1's 5% matching tolerance. Every seed of an order could pass while the order's 10-seed mean sits 2σ off μ. The retarget step (Stage 3, step 5) recentres the mean only after a failed check.
- The silent-fraction band is set by a few neurons per seed, so it is loose in the same way.
- **Recommendation:** add a mean-level condition beside the per-seed one. The order's 10-seed mean should be within each statistic's floor of μ (5% for G, 2% for the mean rate, 0.005 for silent). Or always apply one recentring step. This is a change to the plan's proposed numbers (D1d), so it is the user's call.
- Mitigating evidence: seeds seem to keep their character across α. Seed 2 had the lowest rate and the fewest silent neurons at both α = 1 and α = 0.3, as expected because the same seed gives the same weights up to scale. So a matched order's spread will probably track the reference's, and the per-seed bands should be passable. That rests on 3 seeds only.

**R3. A mean-driven reference is mainly a framing question. Use this at G2 when presenting F6.**
- Mean-driven firing is already common at moderate rates: 42–64% of active neurons at mean rates of 0.06–0.09, at both α = 1 and α = 0.3. At the likely reference rate of about 0.157, nearly all of them will be.
- The theory's stated weak spot is neurons *near* threshold. Neurons well above threshold have a nearly linear rate response, and γ's three step sizes agree for ≥ 94% of neurons above 0.05 spikes per step (RESULTS, "Candidate activity rules scored").
- So what a mean-driven reference loses is the AI-state framing (Brunel, Roxin), more than the linear model itself. H2a measures the consequence either way. Present it this way at G2, as Claude's reading, not as a reason to abandon D.

**R4. RB3's gain variants may be infeasible with activity held. No action in OP1; note it in the Stage 4 report.**
- RB3 asks for loop gains of 0.75 μ_G and min(1.25 μ_G, 0.95) with activity still matched. Raising `spectral_radius` spreads the rates and adds silent neurons (probes, 2026-12-18), so 1.25 μ_G with *s* held may not be reachable, especially at low α.
- Raise with the user, when RB3 comes up, what happens then. For example, match mean rate and G only, as F3a does.

**R5. Smaller points.**
- **Check α = 0.1 and 0.2 early.** Before Stage 3 reaches them, and with the user's approval of the cost, run a few `mg_run` activity checks at those orders, so an unreachable mean rate is known early rather than found at the end. **If they run before G2, report activity only (mean rate, silent fraction), never NRMSE:** the gate is set from α = 1 data alone (plan §5.2, "Gate G2"). `mg_run` writes NRMSE into its JSON regardless, so don't print or summarize it, and say in the report that it was withheld. If an order can't be matched, F3b(i) (exclude it, §8 item 5) is the most defensible option to present.
- **OP3 has no fallback.** OP3's details are provisional (TD18), and every match must pass it. Ask the user whether a later TD18 change means rescoring the saved OP3 counts (as F4 does for γ) or rerunning Stage 3. Record the answer in the config headers.
- **λ differs from the probes.** The probe NRMSEs quoted in this file and the plan are at λ = 0.01. Stage 1 uses `lambda = auto`, so expect somewhat different values.
- **Stale plan text: corrected in the plan 2026-12-22, with the user's approval (DEBT TD14).** For the record, what was wrong:
  - §5.2's second paragraph says that with the operating point matched, "differences in M(α) come only from ε_L and the spread of γ". LF1 showed that ε_L cancels at matched gain (DEBT TD14).
  - §5.3 still gives the horizon as "h = 1 sample" and says the summer generator will be reused. Both are superseded (TD5; RESULTS, TK1).

## Where results go

- **Run JSONs:** `results/op1/mackey_glass/` (gitignored, like the probes; add a `README.md` there saying which subfolder holds what). They are produced on ORCA; they are small, so they can live under the user's ORCA home. Copy them back to the laptop's `results/op1/mackey_glass/` with their provenance, including the Optuna journal file.
- **Configs:** `experiments/mackey_glass/alpha_<α>.cfg`. This folder doesn't exist yet; plan §7 places it at the simulation folder's top level. Each header records:
  - method D and the reference file;
  - the targets and bands;
  - the achieved values per seed;
  - the rounds used;
  - any fallback;
  - λ.
- **`RESULTS.md`:** the driver's tests; then one entry "OP1, method D, Mackey-Glass" with the per-α table and every miss.

## At the end of the session

- **`DEBT.md`.**
  - TD20: implementation status.
  - TD21: mark it decided if the user confirmed the D1d values.
  - TD6: λ applied per config.
  - TD3: recheck TK1c at α = 1 on the calibrated config.
  - TD9: note what F4 would change.
- **Afterwards,** per `HANDOFF_general_simulations.md`, next steps:
  - run `tests/tasks/run_ridge_numerics.sh` on the calibrated configs;
  - then `analysis/mean_shift.py` (after TD19);
  - then the PL1 pilot.
  - The 50-seed OP2 runs for pre-registration belong to the main-sweep platform (TD12), which is a separate phase from OP1 even if it is also ORCA.
- **Handoffs.** Update `HANDOFF_general_simulations.md` ("Where things stand", "Next steps") and this file's status line, and mark it done when Mackey-Glass is calibrated and approved.
- **Log and files.** Log every task in `ms_research/ai_usage_logs/<date>.md`, and list the changed files at the end of each task. That includes `lib/libspires.a` if you rebuild SPIRES.
