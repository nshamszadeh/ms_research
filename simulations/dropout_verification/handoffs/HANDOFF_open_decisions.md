# Handoff: helping the user settle the open decisions

**For:** an agent session whose job is to help the user decide the open items in `DEBT.md` that are theirs to decide, and then carry out each decision.

**Written:** 2026-12-17 by Claude (session `badb33c4`); paths updated 2026-12-21, when this file moved from the simulation folder (`DECISIONS_HANDOFF.md`) to `handoffs/`. The general handoff for the simulations is `handoffs/HANDOFF_general_simulations.md`. This file covers the decisions only. TD20's activity rule has its own session and handoff, `handoffs/HANDOFF_regime_rule.md`.

**Paths:** relative to `ms_research/simulations/dropout_verification/` (the simulation folder) unless they start with `ms_research/` or `technical_documents/` (under `ms_research/`).

## Read first

1. **This file.**
2. **`handoffs/HANDOFF_general_simulations.md`, "Rules that are not obvious from the code".** These rules apply to you too.
3. **`DEBT.md`.** Read the summary table and the "Reading guide for the user's decisions". The guide gives each decision as a plain question and lists, in order, the document sections the user should read. Don't rewrite it; use it.
4. **`GLOSSARY.md`.** Every abbreviation and symbol, in plain words.

## How the user wants to work

- **No multiple-choice prompts full of abbreviations.** The user rejected exactly that on 2026-12-17, saying they "need to do some serious reading before being able to confidently make a decision."
  - Ask one plain-language question at a time.
  - Point to what to read, using the reading guide.
  - Define any abbreviation you use, or avoid it.
- **Don't press.** The user reads first and decides when ready.
  - Your job: answer questions about the material, check facts in the sources, and explain the trade-offs honestly.
  - You may say what you would recommend and why. Make clear it is a recommendation.
- **Report honestly and strictly.**
  - Judge pass criteria per case (per seed), never by seed means.
  - List every miss.
  - If you find an error in the notes, including Claude's own, say so and correct it in the file.
- **Check before you claim.** If you state what a document says, quote or cite the section. Several earlier claims in `DEBT.md` were wrong until checked against the sources: TD4, TD5, TD7 and TD15 each record a correction.

## Rules for this task

- **Git:** the user does all source control. Never commit, push, branch, stash, reset or checkout. Read-only git commands are fine.
- **Documents you may not edit:** `neuron_dropout_FOR.tex` and its supplement, ever.
- **Documents you may only propose changes to:** the plan (`technical_documents/fault_theoretical_analysis/simulation_plan.md`) and the metrics document (`technical_documents/metrics/experiment_metrics.tex`). Draft the text, show it to the user, and edit only after they approve it.
- **Code:**
  - The harness, task and test code in this folder is the agent's to change.
  - SPIRES core code is the user's to write. `research/spires` is read-only.
  - Build SPIRES with `make CC=gcc`, then run `make` here. Python is `/home/spacebar/venv/bin/python3`.
  - Run everything single-threaded (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`). The test scripts set this themselves; set it yourself when running a binary directly (see `README.md`).
- **Editing:** edit files with the Edit and Write tools, not shell redirection or `sed`, so the logging hook records them.
- **Logging:** after every task, update `ms_research/ai_usage_logs/<date>.md`, with the key prompts verbatim and a table of what was done (provenance, files).
- **Changed files:** at the end of each task, list every file you changed.

## Recording a decision

When the user decides something:
1. **`DEBT.md`:**
   - set the item's status to "decided (user, <date>): <the decision in their words>";
   - list the remaining work;
   - update the summary table;
   - when the work is done, mark the item "resolved", say how, and move it to the "Resolved" section.
2. **Plan and metrics document:** draft the matching text for approval. Plan §9 holds the decision table.
3. **Code and tests:** carry the decision out (see each item below), rerun the affected tests, and record the results in `RESULTS.md`. If a number changes, say what it was before.
4. **`handoffs/HANDOFF_general_simulations.md` and the usage log.**

## The decisions, in the order they are needed

The next milestone is **OP1**, calibration, which feeds the pre-registration targeted for **2027-01-01**. Calibration can't produce final configs until the first group is decided.

### 1. Needed before calibration

**Input encoding (TD5, first row). DECIDED AND IMPLEMENTED 2026-12-17: Jaeger's u = tanh(x − 1), and horizon 6 steps (was 1). Tests rerun (`RESULTS.md`, "Mackey-Glass input encoding and horizon changed"). Open: the user's approval of the drafted plan and metrics text in DEBT TD5, and verifying the 6-step citation.** The original question, for the record: feed the Mackey-Glass series raw, or shifted to zero mean (and scaled to unit spread) using fixed constants?
- **Now:** raw, u_n = x_n, with mean about 0.93 (`tasks/mackey_glass/mg_task.c`, `mg_task_series` and the segment pointers).
- **Why it matters:** a raw input with a large mean acts like an extra bias of random sign per neuron. That entangles the bias with the input strength in calibration.
- **If centred:**
  - Fix the constants once, for example from a long reference series. Don't compute them per seed from the test data.
  - Make the encoding a config key and record it in the run JSON.
  - Rerun TK1, FP1 and `run_op2.sh`; record the changed numbers.

**History length L (plan D2; proposed 1024) and the calibration target (plan D1a; proposed g·G_DC = 0.8).** **Both decided 2026-12-22:** L = 1024 ("keep L = 1024", after a check against the FPGA resource budget), and D1a by method D (plan §5.2).
- Both are config values for calibration. L also sets the default washout, max(5L, 5000).
- **Relevant finding:** at a matched operating point, the predicted mean shift doesn't depend on the truncation leak (`RESULTS.md`, LF1).
- D1b (calibrate per task) and D1c (the unmatched variant) are open in plan §9 too, with proposals. Mention them if relevant; they are not urgent for Mackey-Glass.

**Where calibration runs.** Claude recommended the laptop, at about 2–3 CPU-hours. The user hasn't confirmed this. Ask before starting calibration.

### 2. Needed before the pre-registration

**TD1: what "active" means.** Neurons that fire (r > 0), or all neurons with γ > 0? The second includes neurons that never fire but sit near threshold.
- **The code disagrees with itself:**
  - `harness/op2.c` uses r > 0 (`active[j] = cnt > 0`), and so does `harness/op3.c`;
  - `tests/linear_model/lf6_check.py` and `lf6_lf9_gain.c` use γ > 0.
- In the untuned network, the two definitions differ by 24 of 400 neurons.
- **After the decision:**
  - make all of these use it;
  - recompute OP2's "γ agrees for ≥ 80% of active" fraction and OP3's denominator;
  - draft the metrics document's wording.
- It also changes TD18's denominator.

**TD20 (with D1a): the two calibration targets conflict** (added 2026-12-18; needed before OP1). In a one-seed probe at α = 1, no setting gave both ≥ 70% of neurons in the 0.02–0.15 band and g₀·G_DC = 0.8; the best with the activity rule met was 0.485.
- **Options:** lower the target; loosen the activity rule; map the reachable range first (Claude's recommendation, about 30–60 CPU-minutes); change the fixed architecture (not recommended). Details: DEBT TD20; evidence: RESULTS "OP1 feasibility probe at α = 1".
- **Since then (2026-12-18):** the mapping probe ran. With the plan's activity rule met, g₀·G_DC reaches about 0.53–0.57 at α = 1 but only about 0.44 at α = 0.3 (α = 0.1 and 0.2 untested). The user then asked for an activity rule justified by the literature rather than the plan's band. OP2 now reports irregularity and synchrony. **Choosing that rule has its own session: `handoffs/HANDOFF_regime_rule.md`.** Once a rule is chosen, the target (D1a) follows from what is reachable under it.
- **Decided 2026-12-22: method D** (plan §5.2). The α = 1 Mackey-Glass optimum is the reference, and every order is matched to its mean rate, silent fraction and g₀·G_DC. This settles both TD20 and D1a. Its numeric parameters are proposed (plan §9, D1d) and are confirmed at the implementation session's gate G0 (`handoffs/HANDOFF_calibration_method_D.md`).
- **After the decision:** draft plan §5.2 and §9 (D1a, RB3) text for approval; set the calibration driver's targets. **Plan text done 2026-12-22**, at the user's request. The driver is the implementation session's job.

**TD21: calibration details plan §5.2 leaves open** (added 2026-12-18; needed before OP1). (a) In the 10-seed check, must every seed meet the activity rule or only the median? (b) Calibrate on seeds 1–10 or on seeds outside the sweep's range? (c) What happens to an order that doesn't converge in a fixed number of rounds?
- **Claude's recommendations:** every seed, misses listed; seeds outside the sweep (e.g. 10001–10010); at most 5 rounds, then reported as failing. Details: DEBT TD21.
- **Since 2026-12-22:** method D (plan §5.2) uses all three as proposals. Its cap is **8** rounds, where a round is one batch of up to 6 candidate runs, bracket shifts included. That is a different unit from the 5 rounds above, which were whole golden-run adjustments. The user confirms the cap at gate G0 of `handoffs/HANDOFF_calibration_method_D.md`.
- **After the decision:** draft the plan §5.2 text; build them into the calibration driver.

**TD9: γ for neurons whose step sizes disagree.** (Now needed before calibration: moved from PR1 by the user, 2026-12-18, because g₀, which calibration targets, is computed from γ.) When a neuron's three γ estimates differ by more than 10%, what value does it get? Since the input change, 283 of 300 active neurons are flagged in the untuned config (sparse, bursty firing), so this may matter more than it first seemed; judge again on calibrated configs.
- **Now:** slope(h)/G_DC for every neuron, flagged or not (`harness/op2.c`); `mg_op2` also reports g₀·G_DC under each option and agreement at 20/30/50% (`op2.td9_variants`, 2026-12-18).
- **Probe evidence (2026-12-18):** at denser operating points the options agree on g₀ within 4.1%, except zeroing flagged neurons (up to 15% lower); 65–87% of active neurons pass at 10%, against the ≥ 80% target. So the live questions are whether to zero flagged neurons and whether the 80%-at-10% acceptance target stands.
- **Options:** keep slope(h); use the median of the three; set it to 0; exclude the neuron.
- **After the decision:** implement it in `op2.c` and draft the text for plan §5.6.

**TD13: wording of TK1a.** "Matches a reference to 10⁻⁶" can't hold over a whole run, because the series is chaotic.
- The proposed wording is in `DEBT.md`: "to 10⁻⁶ over the first 1000 time units, plus a self-convergence order ≥ 2.5". This is what the test checks.
- This is the quickest decision; it only changes plan text.

**TD18: details of the stationarity check (OP3).** These are batch length, which neurons count toward the 90%, and how the two halves' errors combine.
- The provisional choices are in `harness/op3.h` and in `DEBT.md` TD18.
- **The real trade-off is batch length:**
  - 10 batches per half means 500-step batches, shorter than the neuron's memory (L = 1024), so the error estimate may be too small;
  - 5 batches per half means 1000-step batches, but a noisy estimate.
- `mg_op2` reports 5, 10 and 20 batches, so a change needs no rerun.
- **After the decision:** change the judged value in `tasks/mackey_glass/mg_op2.c` (`NB[0]`) and `op3.h`, and draft the plan's OP3 bullet.

**TD5, remaining rows:** series start, integration step, segment layout, λ selection. The table is in `DEBT.md`.
- λ is now chosen once per α by `tasks/mackey_glass/mg_pick_lambda.py`, by pooling the calibration seeds (TD6).
- On the linear control, the chosen λ sits at the grid's lower edge (1e-14). Whether to extend the grid belongs here.
- The confirmed values go into plan D4 and the calibrated configs.

**TD19: how M(α), the pre-registered prediction, is computed** (added 2026-12-18). Five details; the main ones are whether the survivors' shift gets the post-reset correction, and whether the direct channel uses the measured mean post-reset V (recommended; the metrics document's x̄_S is wrong for this readout).
- **Now:** `analysis/mean_shift.py` reports every variant, so no rerun is needed after the choice.
- **Evidence:** one untuned spiking seed favoured no correction; judge again on a calibrated config before deciding.
- **Deferred (user, 2026-12-18):** decide after a calibrated config has been run. Don't raise it again until then; when the calibrated runs exist, run `mean_shift.py` on them and give the user the variants per seed.
- **After the decision:** set the main variant in `mean_shift.py`, and draft the metrics text (a draft for the direct channel is in DEBT TD19).

**Two small ones:**
- **TD15:** approve, or edit, the drafted replacement for plan §7's layout and "Data" paragraph. The draft is in `DEBT.md` TD15.
- **TD16:** keep or delete the unused option that feeds the input directly to the readout (`readout_input` in `mg_task.c`). The user already decided not to use it in the experiments.

### 3. Needed before the 50-seed operating-point runs

**TD12: laptop or ORCA (PSU's Slurm cluster) for the main experiment.** Plan D15.
- Results reproduce bitwise only on one machine and build, so one experiment phase must stay on one platform. The operating-point runs behind the pre-registered ranking belong to the main-sweep phase.
- **If ORCA:**
  - write a Slurm script for `tests/spires/run_h1.sh` on one full node;
  - the user submits it;
  - H1 must pass there before any ORCA result is used.
- ORCA facts are in the memory note `orca-cluster`. SPIRES is not built there yet.

### 4. Only after calibration data exist (don't push these earlier)

- **TD4: early collapse.** Performance may collapse so fast under faults that most orders lose half their skill before 5% of neurons are gone (left-censored f₅₀). The only evidence so far is an untuned, one-seed preview. Decide with calibrated runs under faults.
- **TD2: the gain-shrinkage check failed.** LF6 missed by more than 5% on 2 of 120 cases.
  - **Options:** (a) leave it as a recorded fail; (b) add a γ²-weighted prediction as a new, pre-stated check, not a rescue; (c) test at larger N.
  - The spiking version of the check (MX3) may inform the choice.

## Not decisions, but the user should know

- **TD7 is marked resolved, with a watch-out the user asked for.** On nearly redundant features, nothing pass/fail verifies that the readout puts no weight on silent or redundant neurons. If calibrated configs are nearly redundant, the remedy is in `DEBT.md` TD7.
- **TD3 is decided:** recheck TK1c (the fault-free sanity run, which currently fails at NRMSE 0.54 against 0.1) on the calibrated α = 1 config.
- **TD8, TD6 and TD17 are the agent's work,** in progress; see `DEBT.md`.
