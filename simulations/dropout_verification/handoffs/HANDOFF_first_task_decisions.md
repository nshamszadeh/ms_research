# Handoff: continuing the decisions session on Mackey-Glass and the first task

**Superseded 2026-12-29 by `handoffs/HANDOFF_main_session.md`, which a new session should start from.** Kept as a record: the D1–D7 texts and the account of the Mackey-Glass regime measurements below are referenced from DEBT TD21 and TD22.

**For:** an agent session that continues the decisions session of 2026-12-28 and 2026-12-29. That session helped the user decide whether Mackey-Glass can stay the first task, ran the Mackey-Glass side of the viability study's measurements, and drafted plan corrections. You pick up where it stopped: the open calibration decisions that keeping Mackey-Glass needs (the user kept it on 2026-12-29).

**Written:** 2026-12-29 by Claude (decisions session), at the user's request ("Write a handoff document for an agent to continue this session where we are leaving off").

**Status:** open. **D1–D7 were approved and applied to the plan on 2026-12-29** (user: "Yes, apply D1 through D7 to the plan"); the drafts section below is kept as the record. Still to do from D6: propose to the calibration session that `op1_calibrate.py`'s F6 flag match the new trigger.

**Update 2026-12-29: the first task is decided.** The user dropped NARMA-n entirely ("Yes, pause NARMA and draft the IPC note. Let's drop NARMA entirely in fact."), so Mackey-Glass stays the first task (DEBT TD22, decided). Information processing capacity (Dambre et al. 2012) is to be added as a measure, not a task: DEBT TD23, note `ms_research/technical_documents/fault_theoretical_analysis/ipc_note.md`, its decisions I1–I7 open, no IPC code yet. The viability session is closed, `first_task_decision.md` will not be written, and the calibration hold now rests only on the calibration decisions below (F1 first). This session's Mackey-Glass step 1 and step 8 results stand and feed those decisions.

**Paths:** relative to `ms_research/simulations/dropout_verification/` (the simulation folder) unless they start with `ms_research/`. The **plan** is `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`. The **theory** is `ms_research/technical_documents/fault_theoretical_analysis/neuron_dropout_FOR.tex` (read-only, always).

## Read first

1. **This file.**
2. **`handoffs/HANDOFF_open_decisions.md`,** "How the user wants to work" and "Rules for this task". They all apply. The points that came up most in this session:
   - one plain question at a time, no abbreviation-heavy multiple choice;
   - recommendations labelled as such, never pressed;
   - an approval question in its own final paragraph.
3. **`handoffs/HANDOFF_general_simulations.md`,** "Rules that are not obvious from the code".
4. **`RESULTS.md`, the two newest entries:**
   - "TD22, Mackey-Glass's side: the regime of Stage 1's trials and low-order activity matching (2026-12-29)";
   - "OP1 Stage 1 (α = 1 reference search): stopped at F1" (2026-12-28).
5. **`DEBT.md`:**
   - TD22 (which task comes first), especially "Regime the theory assumes" and "Mackey-Glass's steps 1 and 8, run by the decisions session";
   - TD21 (calibration details and the F1 stop);
   - TD9 (how uncertain γ estimates are handled).
6. **The plan, §5.2:** "What the literature gives", "Two measured facts behind the rate edges", the candidate comparison table, "Justification, with the risks it carries", Stage 1's "Ranges" bullet, and the fallback table (F1, F6). Also §8 item 3.
7. **The theory (read-only):** "Threshold crossings" (`\label{sec:threshold}`), the Linearization section and its f–I figure caption, and "Limitations".

## Rules (in addition to the ones above)

- **Git:** the user does all source control. Never commit, push, branch, stash, reset or checkout; read-only git is fine. List every changed file at the end of each task.
- **Never edit** `neuron_dropout_FOR.tex` or its supplement. `research/spires` is read-only. SPIRES core code is the user's.
- **Plan and metrics document:** draft, show the text, and edit only after approval.
- **Editing and logging:**
  - Edit with Edit and Write so the logging hook records changes; log any scripted replacement by hand.
  - After every task, append to `ms_research/ai_usage_logs/<date>.md`, with the prompts verbatim and an Item | Provenance | Files table. Other sessions append to the same file, so add your entries at the end under a heading of your own.
- **Runs:**
  - Ask before any calibration or new simulation run, quoting CPU-hours and wall time.
  - On ORCA, show every file transfer and job submission before running it. Use one whole node and `orca/env.sh`, with the stale-build check (see `orca/node_job.sbatch`).
  - Run single-threaded everywhere (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`).
  - Python is `/home/spacebar/venv/bin/python3`, run with `-I`.
- **G2 rule:** no fractional order's task error is run, read or shown before gate G2. Activity-only runs at α < 1 are allowed with approval. `mg_run` writes NRMSE regardless, so never read it.
- **Judging:** per seed, no seed-mean rescues, list every miss. Verify before claiming, and correct your own errors in the files.
- **Scope:** FPGA work belongs to another session. Keep the user's personal details private.

## Where things stand (2026-12-29)

**Why this came up.** OP1's Stage 1 on Mackey-Glass (ORCA job 377347) stopped at F1:
- the best validation NRMSE, 0.0923, is at `input_strength` 19.83 of 20;
- the best trials fire at about 0.32 spikes per step.

That was read as "mean-driven", and on 2026-12-28 the user opened a viability study of NARMA-n as a replacement. Another session runs that study (`handoffs/HANDOFF_narma_viability.md`; DEBT TD22). On 2026-12-29 the user said: "I am still thinking about keeping mackey-glass", and "If the primary issue is a calibration mismatch then I don't want to discard the task just yet." Later that day the user dropped NARMA-n and kept Mackey-Glass (see Status).

**What changed on 2026-12-29:**
1. **The theory assumes mean-driven active neurons.**
   - "For an active neuron, the mean free potential $\bar V_i$ lies above $V_{\mathrm{th}}$" (Threshold crossings).
   - Its linearization is "nearly straight above the rheobase" and fails below it (f–I figure caption).
   - Fluctuation-driven neurons are the case it doesn't cover (plan §8 item 3).

   The plan's §5.2 sentence saying the theory "assumes the same regime" as the fluctuation-driven sources is therefore wrong. On this basis the user made the viability study's V4 (not mean-driven) and V5's activity follow-up reported only (TD22).
2. **Mackey-Glass's regime was measured** (ORCA job 379771; RESULTS "TD22, Mackey-Glass's side").
   - **About half mean-driven, not mostly:** the best trial 357 has a mean-driven share of 0.522, 0.490 and 0.512 on seeds 10001, 10002 and 10003.
   - **Bias sets the share at almost no cost in error:** at `input_strength` ≥ 16 the share rises from 0.43 to 0.59 as bias goes from −0.10 to +0.44, while NRMSE stays at 0.092–0.098 from bias −0.06 to +0.44.
   - **The rate is what distinguishes the optimum,** at 0.27–0.38 spikes per step.
   - **Irregular and asynchronous; G measurable:** CV about 2, pairwise correlation below 0.05, OP3 stationary, γ usable for 76–81% of neurons.
3. **Activity at low orders can be matched** (jobs 379771 and 379835; activity only, G not checked).
   - **Reference 357 (rate 0.32):** matched at α = 0.3 on V6's grid. At α = 0.1, V6's grid and a finer second pass missed; a third pass further out matched 18 of 27 points. DC normalization overshoots `spectral_radius` about 11× at α = 0.1.
   - **The best trial with rate ≤ 0.15 (trial 0):** missed on V6's grid at both orders, because the rate band (±0.014) is narrow for that grid; matched at both on the finer pass.
4. **The rate band.**
   - Method D, the chosen calibration method, has no rate band: it matches each order to the α = 1 optimum's rate.
   - The old band's upper edge (about 0.10–0.15) was justified only by the onset of mean-driven firing, and that argument no longer holds.
   - The user asked whether to adjust the band. The answer given: retire it rather than move it, and correct the plan text that still leans on it. That is the drafts below.
5. **What a high rate does cost:**
   - **G is less certain at the best trial.** Its spread across the five γ-handling choices is 4.3%, 7.4% and 7.4%, against the 5% matching tolerance; the rate-0.15 point gives 2.2–3.9%. This bears on TD9.
   - **The theory's zero-frequency gain understates fast responses,** which strong, fast input stresses. H2a (the check on how accurately the theory predicts the mean shift) measures this.

**The decisions session's reading (a recommendation, not a decision):**
- Mackey-Glass's remaining problems are calibration decisions, not reasons to drop the task:
  - F1, the `input_strength` edge;
  - whether G can be matched within 5% given TD9's spread;
  - F6's wording.
- The short-memory issue (P3: the task needs only the last 17–34 values) remains a scope limit for the thesis. It does not block calibration.
- With the mean-driven argument gone, restricting Stage 1 by rate (cap 0.15, a 2.4× error cost) has no stated basis, so the unrestricted reference looks stronger.

## Coordination with the viability session (closed 2026-12-29)

- The viability session (`handoffs/HANDOFF_narma_viability.md`) is closed: NARMA-n was dropped before any NARMA code or run, and its handoff is kept as a record. Its decision document `first_task_decision.md` will not be written.
- What this session did for it stands: Mackey-Glass's step 1 and step 8 measurements, and the plan §5.2 correction about the theory's regime (D1–D7, applied).
- **IPC (TD23)** came out of that study. Its note and decisions I1–I7 are not this session's job unless the user asks.

## Plan corrections D1–D7 (plan, §5.2 and the fallback table): applied 2026-12-29, kept as the record

Shown to the user on 2026-12-29, approved and applied word for word the same day, and recorded in DEBT TD22 and TD21. The "currently" quotes below are the text they replaced.

**D1. "What the literature gives": the sentence after the table** (currently: "The theory document assumes the same regime: its closed forms "assume small perturbations around a stationary asynchronous state" and "fail for neurons near threshold" (`neuron_dropout_FOR.tex`, Limitations).")

> The theory document shares the network-level part of this regime but not the neuron-level part. Its closed forms "assume small perturbations around a stationary asynchronous state" (`neuron_dropout_FOR.tex`, Limitations): a condition on the network, which the AI-state sources (Brunel 2000; Renart et al. 2010) also describe. For single neurons it assumes the opposite of the fluctuation-driven sources: "For an active neuron, the mean free potential $\bar V_i$ lies above $V_{\mathrm{th}}$" (Threshold crossings), and its linearization rests on the noise-averaged f–I curve, which is "nearly straight above the rheobase" while "below the rheobase the rate tails off toward zero and the tangent fails" (Linearization, figure caption). Read with Threshold crossings, which measures a near-silent neuron's distance "from $\bar I_i$ to the rheobase", its failure "for neurons near threshold" (Limitations) concerns neurons whose mean input lies near the rheobase. So the rate-distribution and subthreshold-drive sources (Roxin et al. 2011; Maass et al. 2002; Cramer et al. 2020) describe the regime the theory handles worst (§8 item 3), not the one it assumes. Corrected 2026-12-29; until then this sentence said the theory "assumes the same regime".

**D2. "Two measured facts": the upper-edge bullet** (currently starts "**Upper edge, about 0.10 spikes per step: above it neurons are mean-driven.**")

> - **Upper edge, about 0.10 spikes per step: above it neurons are mean-driven (measured; no longer a reason for an edge, 2026-12-29).** Pooled over neurons by their own rate, the share with $\bar V_j \ge V_{\mathrm{th}}$ is 3% at 0.02–0.05, 69% at 0.05–0.10 and 99% at 0.10–0.15. Mean-driven neurons are outside the fluctuation-driven regime that the rate-distribution and AI-state sources describe (Roxin et al. 2011, p. 16222: high-rate neurons "sample the f–I curve outside of the fluctuation-driven regimen"), which made about 0.10 the upper edge. But mean-driven firing is the regime the theory assumes (above), so it is not a reason to exclude high rates, and no other measured or cited upper edge is known. The share is per neuron: a configuration's mean-driven fraction depends on how its rates are spread. Mackey-Glass's Stage 1 best trial, at 0.30–0.33 spikes per step, has 0.49–0.52 of all neurons mean-driven (`RESULTS.md`, "TD22, Mackey-Glass's side").

**D3. Candidate A, "Basis" bullet** (currently: "Basis: the lower edge from γ measurability and the theory's near-threshold limit; the upper edge from the onset of mean-driven firing, which would argue for 0.10 rather than 0.15 (not scored at 0.10).")

> - Basis: the lower edge from γ measurability and the theory's near-threshold limit; the upper edge from the onset of mean-driven firing, which would argue for 0.10 rather than 0.15 (not scored at 0.10). Since 2026-12-29 the upper edge has no basis: mean-driven firing is the regime the theory assumes (see "What the literature gives").

**D4. Comparison table, row "Ties to the theory's regime"** (currently: "| Ties to the theory's regime | Lower edge (γ measurability) | Fluctuation-driven regime | Gain measurability | None: the reference may be mean-driven |")

> | Ties to the theory's regime | Lower edge (γ measurability); the upper edge excludes the mean-driven neurons the theory assumes | The fluctuation-driven regime, which the theory handles worst (§8 item 3) | Gain measurability | None set in advance; at Mackey-Glass's Stage 1 best, about half the neurons are mean-driven |

**D5. "Justification, with the risks it carries": the last bullet** (currently starts "**Risk: the reference may be mostly mean-driven.**")

> - **Risk: the reference may be strongly driven, at a high rate.** Mackey-Glass's Stage 1 best trial (not yet the reference; Stage 1 stopped at F1) fires at 0.30–0.33 spikes per step, with 0.49–0.52 of all neurons mean-driven (`RESULTS.md`, "TD22, Mackey-Glass's side"). Mean-driven firing is the regime the theory's linearization assumes (`neuron_dropout_FOR.tex`, Threshold crossings), so it is not in itself a conflict. The risks are these:
>   - (i) γ is a zero-frequency gain and understates the response to fast fluctuations (Linearization), which strong, fast input stresses; H2a measures the consequence.
>   - (ii) G is harder to pin down: at that trial its spread across the γ-handling choices is 4.3–7.4%, against the 5% matching tolerance (DEBT TD9).
>   - (iii) Neurons near the rheobase, where the theory fails, are shown by the reported mean-driven and silent fractions.
>
>   Gate G2 lets the user decide (F6).

**D6. Fallback table, row F6** (currently: "| F6 | At G2 the reference is mostly mean-driven, or fails OP2's acceptance target | The user decides: proceed with D, with H2a measuring the consequence, or F3b(ii) |")

> | F6 | At G2 the reference fails OP2's acceptance target; or more than half of its active neurons are fluctuation-driven ($\bar V_j < V_{\mathrm{th}}$, the case the theory does not cover, §8 item 3); or its G spread across the γ choices (candidate C's measure) exceeds the 5% matching tolerance on any seed | The user decides: proceed with D, with H2a measuring the consequence, or F3b(ii) |

- **Consequences to tell the user with D6:**
  - At Stage 1's best trial, the third clause would trigger: 7.4% on seeds 10002 and 10003.
  - The second clause would not: 0.46 of active neurons are fluctuation-driven, from 1 − 0.54.
  - `analysis/op1_calibrate.py`'s F6 flag currently tests the mean-driven share of active neurons > 0.5, so the code would change to match. That is the calibration session's code, with known-answer tests; propose it rather than doing it unasked.

**D7. Stage 1, "Ranges" bullet: from "Why not wider still:" up to "trials spent there are wasted."** (TD21 said this correction would wait for the F1 decision. The user asked for it now, so it is written not to depend on F1.)

> Why not wider still: before Stage 1, points far beyond these ends were expected to fail the activity targets (saved probes, RESULTS, "OP1 feasibility probe at α = 1", seed 1: the fraction of neurons at 0.02–0.15 spikes per step falls from 0.63–0.93 at `spectral_radius` 0.5–1.0 to 0.24–0.27 at 2.0). Stage 1 showed instead that the lowest validation error lies at the `input_strength` end, at about 0.32 spikes per step (RESULTS, "OP1 Stage 1", 2026-12-28). Under method D, activity is matched to the reference rather than bounded by a band, and the mean-driven argument for an upper edge no longer applies ("Two measured facts", above). The ranges are therefore a budget limit, not an activity limit; a best trial at an end is handled by fallback F1 (decision open, DEBT TD21).

The rest of the bullet stays ("the edge rule (step 2) catches a best trial that lands near an end. These contain …"), but the sentence "That is a trend measured up to … extrapolated beyond;" goes, since the expectation it qualifies is now stated as superseded. Check the joined sentence reads correctly.

**Not changed:** §8 item 3 and the glossary's "Mean-driven / fluctuation-driven" entry are already consistent. The plan's §5.2 item 5 (reported measures) already lists the mean-driven fraction.

## Open items, in the order they are likely needed

1. **~~The drafts above~~: applied 2026-12-29,** with TD22 and TD21 updated. What's left from them:
   - the F6 code change in `op1_calibrate.py`, to propose to the calibration session;
   - revisiting D7's wording once F1 is decided.
2. **~~The user's choice of first task~~: decided 2026-12-29,** Mackey-Glass (see Status). The decisions below now all apply.
3. **F1 for Mackey-Glass's Stage 1** (TD21). **Decided 2026-12-29: widen `input_strength` once, to [0.05, 40]** (user: "Widen input_strength once, draft the ORCA job."). Code, test and job drafted the same day (TD21's F1 bullet); ran the same day (jobs 380844 and 380845, in `results/op1/mackey_glass_w1/`): stopped at F1 again, best 0.0819 at `input_strength` 38.93 of 40 (RESULTS "OP1 Stage 1, widened once"). The next F1 decision (accept the edge at 40, or a second widening) is open. An exploratory wide search followed at the user's request (job 380888, `results/op1/mackey_glass_explore/`; RESULTS "exploratory wide search"): the error levels off near 0.075 beyond `input_strength` about 80, at rates 0.35–0.40; it is not a reference. The walk-through's figure "about 4% at m = 0.5" below was the cost of keeping the reservoir *less* mean-driven, which no longer has a reason. What the user was shown before deciding:
   - **Options:**
     - accept the edge;
     - widen `input_strength` by V5's agreed rule (double the end, at most twice, about 6 CPU-hours per step);
     - restrict Stage 1 by activity, which changes method D.
   - **New evidence for the user:**
     - activity is matchable at both low orders;
     - restricting by rate has lost its stated basis;
     - restricting by the mean-driven share would cost about 4% at m = 0.5 (sample only; trial 842).
4. **TD9 and G at a high-rate reference.** G's spread across γ choices exceeds 5% on two seeds at the best trial. Whether method D's G match is meaningful there depends on TD9 (how flagged neurons' γ is handled). Bring this to the user with D6.
5. **Whether G can be matched at α = 0.3 and 0.1 for the high-rate reference.** This is untested, and testing it means running Stage 3 (calibration at α < 1). It belongs to the calibration session once it resumes (`handoffs/HANDOFF_calibration_method_D.md`, on hold), not here.
6. **The rest of gate G0, TD21's open parts (D1d), TD3 (the gate threshold) and TD5's open Mackey-Glass choices.** Each applies now that Mackey-Glass stays. See the DEBT reading guide.
7. **Offered earlier and never taken up** (don't run them without asking):
   - a read-only per-seed check of the Stage 1 trend on ORCA;
   - a fresh-seed and connectivity probe, about 60 runs.

   The user declined τ = 30 Mackey-Glass baselines.

## Files and runs from this session

- **Script:** `analysis/td22_mg_regime.py`.
  - `select` prints the sample;
  - `regime` runs `mg_op2` at α = 1 on the sample;
  - `match` runs activity-only V6 passes at α = 0.3 and 0.1;
  - `--centre` adds one extra 27-point pass.

  NRMSE is never read at α < 1.
- **ORCA, `~/research/td22/` (outside the repository clone, which stays clean):**
  - **The script:** sha1 2d4f7892. The first job's version is kept as `td22_mg_regime_f17f9139.py`.
  - **Job scripts:** `td22.sbatch` and `td22b.sbatch`.
  - **Outputs:**
    - `out_379771/` (`regime_summary.json`, `match_summary.json`);
    - `out_379835/` (`match_best_a0.1_pass3.json`);
    - logs `td22_mg_379771.out` and `td22_a01x_379835.out`.

  Not copied to the laptop.
- **Provenance of both jobs:** ms_research ee79787 clean, SPIRES fc80df2 clean, `libspires.a` 4009b75c.
- **Stage 1's own results**, `results/op1/mackey_glass/stage1/` on ORCA, were read and never modified. Keep it that way.
