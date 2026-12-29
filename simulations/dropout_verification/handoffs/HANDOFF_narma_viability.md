# Handoff: is NARMA-n a viable replacement for Mackey-Glass as the first task?

**For:** an agent session that decides, with evidence, whether NARMA-n can replace Mackey-Glass as the study's first task. If neither task is satisfactory, it documents which of the two to go forward with, and how.

**Written:** 2026-12-28 by Claude (decisions session), at the user's request.

**Status:** closed 2026-12-29, dropped by the user before any NARMA code or run: "Let's drop NARMA entirely in fact." Mackey-Glass stays the first task, and information processing capacity is to be added as a measure instead (DEBT TD22, TD23; `ms_research/technical_documents/fault_theoretical_analysis/ipc_note.md`). Step 0 had agreed V1–V7 and the proposal's decisions 2–4; Mackey-Glass's steps 1 and 8 were run by the decisions session and their results stand. Kept as a record.

**Note from the decisions session (2026-12-29): Mackey-Glass's steps 1 and 8 are being run there, not by you.** User: "Run the two measurements you mentioned at the end of your response. If the primary issue is a calibration mismatch then I don't want to discard the task just yet."
- **Step 1 (Mackey-Glass's regime):** `mg_op2` at α = 1, seeds 10001–10003, on 16 Stage 1 trials chosen by a rule fixed before the run:
  - (A) the rate-cap table's six bests;
  - (B) with `input_strength` ≥ 16, the best trial in each `bias` band of width 0.1 from −0.3 to 0.5, so near-best trials span the whole `bias` range. Bias barely changes the error there (0.092–0.095), so if bias drives the mean, the regime should vary at almost no cost in error;
  - (C) the best trial in each cell of mean rate [0.10, 0.15) and [0.30, 0.36) × `input_strength` < 2, 2–8, ≥ 8.
- **Step 8 (V6) for Mackey-Glass, whatever its V5 result:** activity only at α = 0.3 and 0.1, for two α = 1 references:
  - Stage 1's best trial (357);
  - the best trial with rate ≤ 0.15 (trial 0, the probe point), standing in for a regime-restricted Stage 1.

  Pass 1 is V6 as agreed: 27 points around the DC-normalized start, judged by V6's rule. Pass 2 is an extra, reported apart from V6, and runs only where pass 1 has no match: 27 finer points around the nearest pass-1 point.
- **Where:** script `analysis/td22_mg_regime.py`; on ORCA in `~/research/td22/` (outside the clone), outputs in `out_<job>/`. The decisions session records the results in RESULTS and TD22. Use them as Mackey-Glass's V4 and V6 rows, and don't rerun them. Your step 1 and step 8 for NARMA-n are unchanged.
- **Why:** the user is not yet ready to drop Mackey-Glass. If its problem is mainly a calibration mismatch (low orders can't match the reference, or the optimum's regime depends on a knob that barely costs error), the task may be kept with a method fix. The decision document should treat that case under "NARMA-n not viable, Mackey-Glass kept" and "neither satisfactory".

**Paths:** relative to `ms_research/simulations/dropout_verification/` (the simulation folder) unless they start with `ms_research/`. The **plan** is `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`. The **proposal** is `ms_research/technical_documents/fault_theoretical_analysis/narma_proposal.md`.

## The question, in the user's words

> "I want to explore the viability of replacing Mackey-Glass with NARMA as the first task because of the problems we encountered when calibrating the reservoir for Mackey-Glass (namely, best performance was in a regime where neurons fired above the mean free potential). I do not know if this is a viable replacement yet." (2026-12-28)

Also from the user, earlier the same day: NARMA-n "would replace Mackey-Glass, not be an additional task". There are only two outcomes, Mackey-Glass or NARMA-n as the first task. Never both.

**What you deliver:**
1. **A viability verdict for NARMA-n,** criterion by criterion and seed by seed, recorded in `RESULTS.md`.
2. **A decision document for the user,** comparing the two tasks on the same criteria with a labelled recommendation (step 10). It covers the case where NARMA-n is not viable either: which of the two is the better basis, and what would have to change to proceed with it.

**The user decides.** You recommend.

## Read first

1. **This file.**
2. **`handoffs/HANDOFF_general_simulations.md`,** "Rules that are not obvious from the code". They all apply.
3. **`handoffs/HANDOFF_open_decisions.md`,** "How the user wants to work":
   - plain questions, one at a time, with no abbreviation-heavy multiple choice;
   - point to what to read;
   - label recommendations as such, and don't press;
   - judge per seed and list every miss;
   - check before you claim.
4. **The plan, §5.2 (calibration by method D):**
   - "Method D";
   - "Risk: the reference may be mostly mean-driven", which anticipated this problem;
   - Stage 1 (the Optuna search and its "Ranges" bullet);
   - fallbacks F1 and F6;
   - "Gate G2", whose rule is that no fractional order's task error is shown before G2.

   Also §5.3 (Mackey-Glass) and §5.1 (the reservoir).
5. **The proposal** (`narma_proposal.md`): the literature on NARMA, the candidate generator, the n values, calibration options and eight open decisions. It is the design you test. It is a proposal, not a decision.
6. **`RESULTS.md`,** these entries:
   - "OP1 Stage 1 (α = 1 reference search): stopped at F1" (2026-12-28): the main evidence;
   - "Mackey-Glass baselines at horizons 6, 17, 50 and 84" (2026-12-28) and "… at horizon 6" (2026-12-24);
   - "Candidate activity rules scored on the probe points" (2026-12-21): the mean-driven table and how it was measured;
   - "Firing-regime descriptors" (2026-12-18);
   - "OP1 driver: known-answer tests" (2026-12-27).
7. **`DEBT.md`:**
   - TD5, "Literature check" under Horizon: what the 6-step task is and isn't;
   - TD20: why method D, and the earlier conflict between the activity rule and the gain target;
   - TD21: the plan's "Ranges" sentence that Stage 1 contradicted;
   - TD3: the gate.
8. **`handoffs/HANDOFF_calibration_method_D.md`:**
   - its Status block;
   - "ORCA: what is ready": paths, environment, job template, Optuna seeding rule, run times;
   - review point R3, Claude's earlier reading of a mean-driven reference.
9. **The theory, read-only:** `ms_research/technical_documents/fault_theoretical_analysis/neuron_dropout_FOR.tex`.
   - "Limitations", "Linearization": the closed forms "assume small perturbations around a stationary asynchronous state" and "fail for neurons near threshold".
   - The threshold-crossing section.
10. **Code you will reuse:**
    - `tasks/mackey_glass/` (`mg_run.c`, `mg_op2.c`, `mg_wo1.c`, `mg_task.c`, `mg_pick_lambda.py`);
    - `harness/`;
    - `analysis/op1_lib.py`, `op1_runner.py`, `op1_search.py`, `op1_calibrate.py`;
    - `analysis/score_activity_rules.py`: its `measures()` computes `mean_driven` from `mg_op2` output as the share of all neurons (silent ones included) that are active and have V̄ ≥ V_th, the definition V4 uses;
    - `analysis/mg_baselines/`;
    - `orca/README.md` and `orca/*.sbatch`.
11. **`GLOSSARY.md`** for any term.

## Rules for this task (in addition to the general ones)

- **This is not calibration.** No run here is an OP1 result, and no config from it becomes a reference. If NARMA-n is adopted, OP1 is run fresh by plan §5.2, after the plan is updated.
- **Ask before every run,** quoting CPU-hours and wall time. ORCA jobs follow the calibration handoff's rules: one whole node, `source orca/env.sh`, and the stale-build check. The user submits, or you submit after showing the user the exact command. Show every file transfer as well. No-reservoir checks run on the laptop, single-threaded (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`).
- **Use α = 1 only for anything that involves task error.**
  - Don't run, show or use any fractional order's task error, on either task. If the task were chosen by how the fractional orders do on it, H1 would be tailored. That is the same rule as plan §5.2's gate G2.
  - Activity-only checks at α < 1 (mean rate and silent fraction, never NRMSE) are allowed with the user's approval (step 8). `mg_run`-style programs write NRMSE into their JSON regardless, so don't print or summarize it, and say in the report that it was withheld.
- **Use validation error only.** Never select on or show test NRMSE. Stage 1's results were judged the same way.
- **Fix the criteria before the data.**
  - Agree the viability criteria and their thresholds with the user (step 0) before any NARMA reservoir run.
  - Measure Mackey-Glass's side (step 1) by the same definitions.
  - Don't change a threshold after seeing results. If one turns out to be unworkable, report that and ask.
- **Don't edit:**
  - the plan, the metrics document or the proposal: draft changes for the user's approval;
  - `neuron_dropout_FOR.tex`;
  - `research/spires`;
  - SPIRES itself: the user writes core SPIRES code. Task code and harness code in `ms_research` are yours.
- **Don't break Mackey-Glass.** It may still be the answer.
  - Any refactor of the task code must leave `mg_run`, `mg_op2` and `mg_wo1` output byte-identical on the existing test configs. Check that with a before-and-after comparison, and record it.
  - Results under `results/op1/mackey_glass/` on ORCA are kept as they are.

## The problems found with Mackey-Glass

The evidence for each problem is in the entries named.

**P1. The best error sits in a mean-driven regime.** This is the user's main reason for the study.
- **What Stage 1 found.** Stage 1 (ORCA job 377347, 960 trials, seeds 10001–10003, validation error only) found its best pooled validation NRMSE, 0.0923, at `spectral_radius` 3.74, `input_strength` 19.83 and `bias` 0.172.
  - The 15 best trials fire at 0.32–0.34 spikes per step, with 4–7% silent.
  - In the saved probes, almost every active neuron above 0.10 spikes per step has mean free potential V̄ = G_DC(Ī + b) at or above threshold: 99% at 0.10–0.15, and 100% above 0.20 (RESULTS, "Candidate activity rules").
- **Not yet measured directly.** Stage 1 ran `mg_run` only, which doesn't compute V̄. So "the best trials are mean-driven" is inferred from their rates, and step 1 measures it.
- **Superseded 2026-12-29 (DEBT TD22, "Regime the theory assumes"; plan §5.2 corrected by the decisions session with the user's approval):** the theory assumes active neurons with V̄ above threshold (`neuron_dropout_FOR.tex`, Threshold crossings), so a mean-driven reference is the theory's regime, not outside it. V4 is reported only. F6 now flags the opposite case: more than half of the active neurons fluctuation-driven, or OP2's acceptance failed, or the G spread across γ choices above 5% on any seed. Step 1's measurement put Mackey-Glass's best trial at about half mean-driven (0.49–0.52; RESULTS "TD22, Mackey-Glass's side"). The reasoning below is kept as written on 2026-12-28.
- **Why it matters (as written 2026-12-28):**
  - The theory's linearization assumes a stationary asynchronous state.
  - The activity literature behind the plan's regime arguments describes the fluctuation-driven regime, with mean input below threshold and spikes caused by fluctuations (Roxin et al. 2011; Brunel 2000; DEBT TD20).
  - A mean-driven reference is outside both. Plan §5.2 names this risk, and F6 hands it to the user at G2.
- **The opposite reading, for balance.** Review point R3 in the calibration handoff: neurons well above threshold have nearly linear rate responses, and their γ is well measured (≥ 94% agreement above 0.05 spikes per step). So what a mean-driven reference loses is mainly the asynchronous-irregular framing, and H2a measures the consequence. Present both readings. The user's concern is the starting point.

**P2. Performance rises steadily with input drive, up to the edge of the search range (F1).**
- **By band of `input_strength`,** the best error is 0.27 at 1–2, 0.19 at 2–4, 0.13 at 4–8, 0.11 at 8–12, 0.100 at 12–16 and 0.092 at 16–20.
- **At equal mean rate,** the error depends on `input_strength`, not on the rate. With `input_strength` ≥ 16, `bias` and `spectral_radius` barely matter.
- **Capping activity is costly.** The best error among trials whose mean rate stays at or below a cap on every search seed:

  | rate cap | 0.10 | 0.15 | 0.20 | 0.25 | 0.30 | none |
  |---|---|---|---|---|---|---|
  | best NRMSE | 0.256 | 0.224 | 0.167 | 0.125 | 0.098 | 0.092 |

  The table is from RESULTS, "OP1 Stage 1".
- **So the task rewards a reservoir that copies its input strongly.** The plan's "Ranges" sentence, which says points far beyond the old ends "are expected to fail the activity targets, and trials spent there are wasted", is wrong as written (DEBT TD21).

**P3. The task needs only short memory.**
- **No reservoir needed.** Without one, a nonlinear readout of the last 17–34 values predicts Mackey-Glass to below 0.0001 at horizon 6 and 17, to 0.0015 at 50 and to 0.0071 at 84. Older values never help (RESULTS, "Mackey-Glass baselines at horizons 6, 17, 50 and 84").
- **So L = 1024 of fractional memory has nothing to do on this task, at any horizon.** The reservoir's limit is extracting a nonlinear function of the recent past (0.092 against < 0.0001 for that window), not how much of the past it keeps.
- **Caution about the linear k-lag baselines:** they keep improving with k up to 272, because they mix memory and nonlinearity. Don't use them as a measure of memory.

**P4. The setup is a hybrid with a weak citation.** The 6-step horizon comes from feedforward work that is given the delays as inputs. The tanh(x − 1) encoding comes from reservoir computing, whose benchmark is an 84-step free run. No reservoir paper with our exact setup was found, and the 6-step citation is still unverified (DEBT TD5, "Literature check").

**Context, not a Mackey-Glass problem as such:** the earlier conflict between the activity rule and a common gain target of 0.8 (DEBT TD20) is why method D exists. Method D takes the α = 1 task optimum as the reference, so the reference's regime is whatever the task's optimum is. P1 is that consequence.

**A possibility to test, not assume:** P1 and P2 may come from the reservoir and readout rather than the task. The readout is linear on post-reset V, and with `t_ref` = 0 a strongly driven neuron's potential tracks its input. If NARMA's α = 1 optimum is also mean-driven, swapping tasks doesn't fix P1. The fix would then be at the method level, for example restricting Stage 1 by regime, which changes method D. The study must be able to tell these apart, which is why step 1 measures Mackey-Glass by the same definitions.

## What "viable" means: criteria to agree with the user first

These are proposed. In step 0, the user confirms or changes each one and sets the thresholds marked **(user)**. All of them are judged at α = 1 on the search seeds 10001–10003, per seed.

| ID | Criterion | How it's measured | Proposed pass rule |
|---|---|---|---|
| V1 | The generator is sound | `narma.c` against an independent numpy version; long runs at every candidate n | **Agreed 2026-12-28 (DEBT TD22):** equal to 1e-15; at n = 10 identical to standard NARMA-10, with persistence NRMSE 0.74–0.91 (Wringe's 0.826 ± 2 sd) over 100 windows of 1000 points; no divergence on any series the study will use (every seed, full generated length, every kept n). The 10⁶-step runs on 20 input seeds are reported, not pass/fail; any divergence there goes to the user |
| V2 | n controls memory demand | no-reservoir nonlinear readout of the last k inputs, as `analysis/mg_baselines/mg_baselines.py --nonlinear` does for Mackey-Glass | **Agreed 2026-12-28 (DEBT TD22):** the memory point k\* (smallest k within 10% of the best error over k = 2–512, each candidate n and 2n included) strictly increases with n, and for the largest kept n, k\* ≥ 136. Feature count grows with k; readout checked on n = 10 first |
| V3 | The reservoir can learn it | validation NRMSE of the α = 1 search's best trial, per n, against that n's shift-register baseline (best linear readout of the last k inputs) | **Agreed 2026-12-28 (DEBT TD22):** strictly below the baseline on every seed at n = 10, and at at least one kept n with V2 memory point k\* ≥ 136 (the same n on all seeds); other n reported |
| V4 | The best error's regime (reported only since 2026-12-29; was "the best error is not mean-driven, the main criterion") | at the best trial: the mean-driven fraction as `score_activity_rules.measures()` computes it: the share of *all* neurons, silent ones included, that are active and have V̄ ≥ V_th (kept as the definition, user 2026-12-28: "keep things as they are"; it is lower than the share of active neurons by the factor 1 − silent fraction, and `op1_calibrate.py`'s F6 check uses the share of active neurons instead, so don't mix the two), the mean rate and the silent fraction. Also the **regime penalty**: the best validation NRMSE among trials whose mean-driven fraction is at most m, divided by the unconstrained best | **Reported only, user 2026-12-29 (DEBT TD22):** "Yes, make V4 and the V5 follow-up reported only." The theory assumes active neurons with V̄ above threshold (`neuron_dropout_FOR.tex`, Threshold crossings), so mean-driven is not a fail. The earlier rule (below 0.5 on every seed, agreed 2026-12-28) no longer applies. The mean-driven fraction, the regime penalty at m = 0.3, 0.5 and 0.7, the mean rate and the silent fraction are reported for both tasks, not pass/fail. The same numbers are reported for Mackey-Glass from step 1 |
| V5 | The optimum is inside the search ranges | Stage 1's edge rule (5% of a range's end) | **Agreed 2026-12-28 (DEBT TD22):** at an edge, extend in that direction (double the end; `bias` ± 0.2), 240 new trials per step, each step approved first, for both tasks. Pass if the best leaves the edge or the error levels off (≤ 2% over the outermost tenth, every seed); fail if still at the edge and falling after two extensions. After that fail, the capped best trial's activity is reported only (user 2026-12-29); V5 stays a fail and the decision document weighs it |
| V6 | The reference's activity can be matched at low orders (optional) | activity-only `run` checks at α = 0.3 and 0.1 near the DC-normalized starting point, with no NRMSE | **Agreed 2026-12-28 (DEBT TD22), to be run:** some grid point reaches the reference's mean rate and silent fraction within Stage 3's bands on every seed; for each task passing V1–V3 and V5, or else for the task the decision document recommends |
| V7 | It's practical | the code changes, run costs and milestone effect | reported, not pass/fail |

**Verdict:** NARMA-n is viable if V1–V3, V5 and V6 pass (V6 is to be run, user 2026-12-28; V4 reported only, user 2026-12-29). Mackey-Glass's V5 is not settled yet: its Stage 1 is at the `input_strength` edge (F1), so it gets the same extensions as NARMA-n under V5's rule before V5 is judged. The decision document (step 10) compares the two on every row anyway.

## Order of work

**0. Settle with the user, one question at a time,** pointing to the proposal's Section 5 and this file's criteria:
- the viability criteria and thresholds (table above);
- the generator form (proposal decision 2: sum coefficient scaled 0.5/n);
- the input (decision 3);
- the candidate n values (decision 4; the final set is fixed after step 3);
- the α = 1 search objective (decision 5: NARMA-10, pooled over n, or the middle n). Whichever is chosen, record every n's validation NRMSE for every trial, so the other objectives can be scored afterwards without new runs;
- the lengths (decision 8).

Record the answers in DEBT TD22 (created 2026-12-28; it already holds the background, the proposed criteria and what the study holds up), with dates and the user's words.

**1. Measure Mackey-Glass's regime directly** (ORCA; ask first).
- Run `mg_op2` on the Stage 1 best trial and on a sample of trials spread over mean rate and `input_strength`: for example, the rate-cap table's six points plus about 14 more chosen by a rule fixed in advance, on seeds 10001–10003. That is 60 runs, one batch: about 2.5 minutes of wall time and 2.5 CPU-hours (149 s per run with 60 at once).
- Compute V4's numbers with `score_activity_rules.measures()`.
- The Stage 1 configs and JSONs are on ORCA in `results/op1/mackey_glass/stage1/`.
- This turns P1 from an inference into a measurement, and is Mackey-Glass's row for V4. Record it in RESULTS.

**2. Generator** (laptop; no reservoir).
- Write `tasks/narma/narma.{c,h}` per the proposal's Section 2.1, with divergence detection and the warm-up, plus an independent numpy implementation. Test V1.
- If the scaled form diverges at any candidate n, stop and ask. The proposal's fallback is a tanh wrapper at every n, but that's the user's call.

**3. Baselines** (laptop; no reservoir).
- For each candidate n: persistence, the mean, linear on the last k inputs, and nonlinear on the last k inputs, with k from 2 to 512. Reuse `analysis/mg_baselines/mg_baselines.py`'s random-feature method in a new `analysis/narma_baselines/`.
- This is V2. Propose the kept n set from it and get the user's approval, before any reservoir run.

**4. Task code and tests.**
- Make the task input pluggable, so one run program, one OP2 program and one WO1 program serve both tasks. That beats copying `mg_*`.
- Add NARMA targets for several n in one run (one SVD, several right-hand sides), and record per-n validation NRMSE in the JSON.
- Add V̄ to the run program's activity block if it is cheap. Otherwise use the OP2 program, and check that the two agree at one point.
- **Tests:**
  - the target-timing alignment (y(t+1) against the state after u(t)) on a synthetic case;
  - determinism;
  - λ selection per target;
  - the before-and-after byte-identity of the Mackey-Glass outputs.

  Run them on the laptop, then on ORCA after the user pushes and `git pull`s.
- Generalize `analysis/op1_*.py` to take the task's programs and objective, and rerun its known-answer tests (`tests/analysis/`).

**5. Re-time on ORCA** (ask first). Time the run and OP2 programs on NARMA input at α = 1, alone and 60 at once, as the ORCA setup did for Mackey-Glass. Quote step 6's cost from these numbers.

**6. α = 1 search on NARMA-n** (ORCA; ask first).
- Use Stage 1's settings as approved at G0 on 2026-12-28: 960 trials in 48 batches of 20, 100 random first, sampler seed 20261222 + batch index, ranges [0.05, 8] / [0.05, 20] / [−0.30, 0.50], seeds 10001–10003, washout 5120, train 20 000.
- Use the objective chosen in step 0.
- Write to a separate folder, such as `results/narma_viability/stage1/`, with its own Optuna journal.
- If F1 triggers, extend the range in that direction by V5's rule (DEBT TD22, user 2026-12-28), proposing each extension with its cost and running it only after the user approves. Mackey-Glass's side of V5 gets the same treatment.
- Mackey-Glass's Stage 1 took 39 minutes. Use step 5's times.

**7. Regime of NARMA's best error** (ORCA; ask first). Run the OP2 program on NARMA's best trial and on a sample chosen by the same rule as step 1. Compute V3 and V4 exactly as for Mackey-Glass.

**8. Optional: activity-only matchability (V6)** (ask first, and only if the user wants it). Run a few runs at α = 0.3 and 0.1 near the DC-normalized starting point, for each task that passes V1–V5. Report activity only.

**9. Report.**
- Add a `RESULTS.md` entry for each step that ran.
- Write the viability verdict as a table: criterion × seed × task, listing every miss with its numbers.
- Say plainly if NARMA's optimum is mean-driven too, and what that implies (see "A possibility to test" above).

**10. The decision document.**
- Write `ms_research/technical_documents/fault_theoretical_analysis/first_task_decision.md`, for the user.
- It must have, in plain words first:
  - **Evidence:** the comparison table (V1–V7, both tasks, per seed).
  - **Options:** what each option would mean for the thesis: H1–H4 per task, the metrics document, plan §5.2 and §5.3, the milestone. It covers four cases:
    - **NARMA-n viable:** the replacement, with a list of the plan, metrics, DEBT and handoff changes to draft. The proposal's Section 6 has a start.
    - **NARMA-n not viable, Mackey-Glass kept:** how its F1 stop is resolved: accept the edge, widen `input_strength`, or restrict Stage 1 by activity, which changes method D and costs accuracy per the rate-cap table. Also whether F6, as corrected 2026-12-29, triggers at G2, and if so its choice: proceed with H2a measuring the consequence, or F3b(ii).
    - **Neither satisfactory:** which of the two is the better basis on the evidence, and why, plus the least-bad change to method D, such as a regime-restricted Stage 1, applied the same way to whichever task is chosen.
    - **Both mean-driven:** say that the cause is probably the method, not the task, and what that means for the choice. Since 2026-12-29 (user, DEBT TD22) being mean-driven is not a fail: the theory assumes active neurons with V̄ above threshold. So this case is reported as a description, not as a strike against either task.
  - **Recommendation:** Claude's, labelled as such.
- Show it to the user. They decide.

**11. At the end of the session:**
- Update DEBT (TD22, and TD21 if F1's status changes).
- Update `handoffs/README.md`, this file's Status line, and the general handoff's "Where things stand".
- Add a line to the calibration handoff's Status if the outcome affects it.
- Log every task in `ms_research/ai_usage_logs/<date>.md`, and list the changed files, including `lib/libspires.a` if SPIRES was rebuilt.

## What not to do

- Don't calibrate α < 1, and don't run or show fractional task error on either task.
- Don't change method D, the plan or the gate rule. Draft changes instead.
- Don't run faults.
- Don't delete or overwrite the Mackey-Glass Stage 1 results on ORCA.
- Don't add NARMA alongside Mackey-Glass as an extra task.
