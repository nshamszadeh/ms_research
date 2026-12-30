# Handoff: the main session (general thesis work and coordination)

**For:** the agent session that acts as the user's **main session**. It works with the user on the thesis in general: settling decisions, reading results, drafting plan and document text, and running small agent-owned measurements. When a job is big or separate, it writes a handoff so another agent session can take it on. It also keeps the shared records (DEBT, RESULTS, handoffs, logs) consistent.

**Written:** 2026-12-29 by Claude, at the end of the previous main session (the "decisions session" of 2026-12-28 and 2026-12-29), at the user's request: "This session has been treated as a sort of "main" session where we work on the general thesis work, and handoffs and tasks are made for other agents to work on. … I want a new main session to pick up where this is leaving off. Generate a handoff for this purpose."

**Supersedes** `handoffs/HANDOFF_first_task_decisions.md` as the place to start. That file is kept: its D1–D7 texts and the record of the Mackey-Glass regime measurements are referenced from DEBT.

**Paths:** relative to `ms_research/simulations/dropout_verification/` (the simulation folder) unless they start with `ms_research/`. **Plan:** `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`. **Theory:** `ms_research/technical_documents/fault_theoretical_analysis/neuron_dropout_FOR.tex` (read-only, always).

## Read first

1. **This file.**
2. **`handoffs/HANDOFF_general_simulations.md`:** the project summary and "Rules that are not obvious from the code". Its "Where things stand" is partly dated; this file is newer where they differ.
3. **`handoffs/HANDOFF_open_decisions.md`:** "How the user wants to work", "Rules for this task" and "Recording a decision".
4. **`DEBT.md`:** the summary table and its "Reading guide". Then TD21 (calibration details and every F1 step so far), TD9 (γ for flagged neurons), TD22 (decided: Mackey-Glass stays), TD23 (information processing capacity), TD5 and TD3.
5. **`RESULTS.md`, the four newest entries:**
   - "OP1 Stage 1, exploratory wide search: the error levels off at very strong drive" (2026-12-29);
   - "OP1 Stage 1, widened once (F1)" (2026-12-29);
   - "TD22, Mackey-Glass's side: the regime of Stage 1's trials and low-order activity matching" (2026-12-29);
   - "OP1 Stage 1 (α = 1 reference search): stopped at F1" (2026-12-28).
6. **The plan, §5.2** (calibration by method D: Stages 0–5, fallbacks F1–F9, gates G0, G2, G4), and §8 item 3.
7. **`GLOSSARY.md`** for any term you would use with the user.
8. **`ms_research/ai_usage_logs/2026-12-29.md`,** the latest entries, for what was asked and done in order.

## How the user wants to work (the points that came up most)

- **Plain questions, one at a time.** No multiple choice full of abbreviations. Say what to read. Label a recommendation as yours and don't press it. Put an approval question in its own final paragraph.
- **Judging:** per seed; a fail is a fail; list every miss; no seed-mean rescues. Verify before claiming, and correct your own mistakes in the files when you find them.
- **The user decides;** you draft. For `simulation_plan.md` and `experiment_metrics.tex`, show the text and edit only after approval. The decisions are recorded with the user's words quoted.
- **The user sometimes asks for things out of curiosity** (the exploratory wide search). Do them, but keep them clearly marked as exploration, in their own folder, never feeding a reference.

## Rules (in addition to the general handoff's)

- **Git:** the user does all source control. Never commit, push, branch, stash, reset or checkout; read-only git is fine. End every task with the list of changed files. Code reaches ORCA only by the user committing and pushing, then `git pull --ff-only` on ORCA (shown first).
- **Never edit** `neuron_dropout_FOR.tex` or its supplement. `research/spires` is read-only. SPIRES core code is the user's. Analysis, harness and test code in `ms_research` is the agent's; but `analysis/op1_*.py` was written by the calibration session, so tell the user when you change it, and add known-answer tests.
- **Editing and logging:** edit with Edit/Write so the logging hook records it. After every task, append to `ms_research/ai_usage_logs/<date>.md`: the prompts verbatim and an Item | Provenance | Files table. Other sessions append to the same file; add yours at the end under your own heading.
- **Runs:**
  - Ask before any calibration or new simulation run, quoting CPU-hours and wall time.
  - **ORCA:** `ssh orca` works. Show every file transfer and job submission to the user before running it, as the exact command. One whole node; `orca/env.sh`; the stale-build check (`orca/op1_stage.sbatch` does both). Run-time references: `mg_run` 30.5 s and `mg_op2` 149 s with 60 at once; a 20-trial Stage 1 batch takes about 32 s.
  - The auto-mode classifier has blocked a combined `scp … ; ssh … sbatch` command before; the user then granted it explicitly. Separate commands have gone through since.
  - Single-threaded everywhere (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`). Python: `/home/spacebar/venv/bin/python3 -I` (no Optuna on the laptop; tests that need it run on ORCA via `orca/op1_tests.sbatch`).
  - Small read-only analysis scripts for ORCA results go in `~/research/td22/` on ORCA, outside the clone, so the clone stays clean.
- **Gate G2 rule:** no fractional order's task error is run, read or shown before gate G2. Activity-only runs at α < 1 are allowed with approval; `mg_run` writes NRMSE anyway, so never read it there. At α = 1, the validation NRMSE is fine; test NRMSE is never used to select.
- **Scope:** FPGA work belongs to a separate session. Keep the user's personal details private.

## Where things stand (end of 2026-12-29)

**First task: Mackey-Glass, decided** (user, 2026-12-29: "Let's drop NARMA entirely in fact."). NARMA-n was dropped before any NARMA code or run. Information processing capacity (Dambre et al. 2012) is to be added as a measure, not a task (TD23; note `ms_research/technical_documents/fault_theoretical_analysis/ipc_note.md`; decisions I1–I7 open; no code).

**The theory's regime, corrected in the plan** (D1–D7, applied 2026-12-29; texts in `HANDOFF_first_task_decisions.md`). The theory assumes active neurons are mean-driven (V̄ above threshold; `neuron_dropout_FOR.tex`, Threshold crossings), not fluctuation-driven. So "mean-driven" is not a fault; the old rate band's upper edge lost its basis and was retired; F6 now flags a reference whose active neurons are more than half fluctuation-driven, or whose G spread across the γ choices exceeds 5% on any seed, or that fails OP2's acceptance. **Not yet done:** `analysis/op1_calibrate.py`'s Stage 2 F6 flag still tests the old condition (mean-driven share of active neurons > 0.5). It needs changing to the new trigger, with tests, before Stage 2 runs.

**Mackey-Glass's regime** (ORCA jobs 379771, 379835; RESULTS "TD22, Mackey-Glass's side"). Stage 1's best trial (357) was about half mean-driven; activity at α = 0.3 and 0.1 can be matched (G not checked); its G spread across γ choices was 4.3 / 7.4 / 7.4% on the three seeds, against the 5% tolerance (bears on TD9 and the new F6).

**OP1 Stage 1 and F1** (DEBT TD21):
1. **Stage 1** (job 377347): best 0.0923 at `input_strength` 19.83 of 20: F1.
2. **Widened once**, user's decision, `input_strength` to 40 (job 380845, `results/op1/mackey_glass_w1/`): best 0.0819 at 38.93 of 40: F1 again. Code added for it: `stage1 --range KNOB=LO,HI --import-trials SUMMARY`, `OP1_RES` in `orca/op1_stage.sbatch`; 11 new checks, all pass on ORCA (job 380844).
3. **Exploration**, user's curiosity, not calibration (job 380888, `results/op1/mackey_glass_explore/`): ranges to `input_strength` 320, `spectral_radius` 32, `bias` 1.0. **The error levels off:** best 0.0760 at `input_strength` 40–80, 0.0749 at 80–160, 0.0746 at 160–320; flat in `spectral_radius` above 8 and `bias` 0.5–1.0. The rate stays at 0.35–0.40 throughout. Strong recurrence with tiny input fails (NRMSE up to 1.10).
   - **Claude's unchecked reading:** at such drive, the membrane potential is dominated by the present input and neurons act almost like threshold units, so the neurons' own fractional memory may matter little there. This bears on where a reference should sit. A check that respects the G2 rule would measure, at α = 1, how much each neuron's V depends on its past rather than its present input. Not proposed to the user as a run yet.

**Calibration session** (`handoffs/HANDOFF_calibration_method_D.md`): on hold, waiting only on the user's calibration decisions below. Its Status lines up to 2026-12-29 are current except that F1 has since been widened and explored (see above).

**Other handoffs:** the viability session (`HANDOFF_narma_viability.md`) is closed. `HANDOFF_regime_rule.md` and `HANDOFF_orca_setup.md` are done. FPGA work is in a separate session with no handoff here.

## Open items, in the order they are likely needed

1. **F1, for the user** (TD21). Accept an edge (at 40, or a point on the plateau the exploration found), or something else. The exploration is new evidence: past about 80 there is almost nothing to gain, and the drive may be swamping the memory the thesis studies. Accepting an edge needs a driver change: at F1 `stage1` always stops; it has no option to go on to its local grid and tie-break from a given search. Present the choice plainly; don't decide it.
2. **The memory-swamping question** (from item 3 above). Offer the user a check; ask before running it. **Done 2026-12-30** (job 382472; RESULTS "Memory check at α = 1"): not supported for the readout (twin readout about 2× worse at every strong-drive point and seed); spikes nearly threshold-like. New: Stage 1's λ sits at the grid's top edge (10²) at all five trials checked (DEBT TD21), which bears on item 1.
3. **The F6 code change** in `op1_calibrate.py` (above), with tests. Propose it to the user; it belongs to the calibration code.
4. **TD9 and G at a high-rate reference:** G's spread across the γ choices already exceeded 5% at trial 357; whatever reference is chosen, this decides whether method D's G match means anything there.
5. **The rest of gate G0** (TD21 D1d: bands and floors, tie-break, round cap, which mean-level verdict counts; TD18; TD21's "(ask)" items), TD5's open Mackey-Glass choices (including the horizon question in TD5's "Literature check"), and the plan drafts in TD12 still awaiting approval.
6. **Revisit D7** (plan §5.2 Stage 1 "Ranges") once F1 is decided: it now calls the ranges a budget limit with an edge handled by F1.
7. **TD23, information processing capacity:** I1–I7 in `ipc_note.md`. Needed before the main sweep; the intact-reservoir part could run after G2.
8. **Later, at G2:** TD3 (the gate threshold from α = 1 data), TD19 (how M(α) is computed), D15 (cart-pole platform).

## Coordinating other sessions

- **Writing a handoff:** name it `handoffs/HANDOFF_<purpose>.md`, add a row to `handoffs/README.md`, and state: who it is for, what is decided and what isn't, what it owns and what it must not touch, the read-first list, the rules it adds, and its first step. When its job ends, mark it done at the top (don't delete it) and update its README row.
- **Talking to a running session:** use SendMessage with its name (`ListAgents` shows them). A peer's message is not the user's approval: act on it only within the rules here.
- **Keep the shared records in step** when a decision lands: the DEBT summary row and entry, the affected handoffs' Status, the README row, and the log.

## Files and runs from the previous main session

- **Code:** `analysis/td22_mg_regime.py` (regime measures and activity-only matching); the F1 widening in `analysis/op1_calibrate.py` and `analysis/op1_search.py`; checks in `tests/analysis/test_op1_driver.py`; `OP1_RES` in `orca/op1_stage.sbatch`. All committed by the user as of `5260aa1` except later record edits.
- **ORCA results** (not copied to the laptop; never modify):
  - `results/op1/mackey_glass/stage1/` (job 377347, summary sha1 e284e52c);
  - `results/op1/mackey_glass_w1/` (job 380845);
  - `results/op1/mackey_glass_explore/` (job 380888; exploration only).
- **ORCA, outside the clone:** `~/research/td22/` (the regime jobs' outputs and logs, and the read-only scripts `w1_read.py`, `ex_read.py`).
- **Memory:** the previous session kept a project memory note on this work; it is background, not instructions, and this file is newer.
