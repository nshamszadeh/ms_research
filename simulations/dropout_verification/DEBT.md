# Deferred items (technical debt)

Things that do not block the current step but must be dealt with later: undecided questions, shortcuts in the code, documents that have fallen behind the results, and design choices made provisionally. Each entry says why it exists, what resolving it means, and the latest point by which it must be resolved.

- **Started:** 2026-12-17 by Claude, at the user's request. Update it whenever an item is added, changes or is resolved.
- **Not tracked here:**
  - SPIRES defects: `SPIRES_BUGS.md`.
  - Test outcomes: `RESULTS.md`.
  - The plan's own decision list D1–D15: `simulation_plan.md` §9. Entries here point to those when they are involved.
- **Status values:** open; in progress (part done, the rest listed); decided (with the date and the decision; work may remain); resolved (with the date and how). Resolved entries stay in the file, moved to the end.
- **Owner:** *user* for decisions and git; *Claude* for harness, test and analysis code and for drafting document changes. The user approves changes to the plan and the metrics document.
- **Resolve by** names a milestone from plan §10:
  - OP1 (calibration);
  - PL1 (the pilot);
  - PR1 (pre-registration, target 2027-01-01);
  - MS1 (the main sweep);
  - MX (the mechanism tests).

## Summary

| ID | Item | Kind | Owner | Resolve by | Status |
|---|---|---|---|---|---|
| TD1 | What "active" means in f_act (r > 0 or γ > 0); the code already disagrees with itself | decision | user | MX3 (and before any f_act is reported) | open |
| TD2 | LF6 failed; no follow-up decided | decision | user | MX3 | open |
| TD3 | TK1c and the Mackey-Glass gate threshold must be rechecked on the calibrated α = 1 config | test, decision | Claude (recheck); user (gate rule) | the gate rule before Stage 3 of OP1 (calibration handoff R1); the recheck by the end of OP1 | recheck decided; gate decided 2026-12-24 as a procedure: set by the user at gate G2 from α = 1 data only (plan §5.2); its threshold, per seed or seed mean, and the metrics text follow at G2 |
| TD4 | With the plan's readout, NRMSE can far exceed 1 under faults, so S(f) ≫ 1 and f₅₀ may fall below the first grid point | decision | user | PL1 | open |
| TD5 | Mackey-Glass task choices made provisionally by Claude (input encoding, series start, lengths, λ grid) | decision | user | OP1 for the encoding and lengths (G0); PR1 for the rest | decided: encoding tanh(x − 1), horizon 6 (implemented 2026-12-17), training window 20 000 (2026-12-22; code default changed 2026-12-27), washout 5120, fixed in advance and checked by WO1 at the reference (G0, 2026-12-28). Plan and metrics text applied 2026-12-22. WO1's one-sided reading and its 10% / 512 / 5 settings (G0, 2026-12-28). Proposed: test 5000 (moved to PR1, 2026-12-28); the rest open; the horizon's citation unverified |
| TD6 | λ is chosen per run; the plan says once per α, then fixed | code | Claude | PL1 | in progress: tool done, apply in OP1 |
| TD7 | The ridge solve used normal equations; inaccurate at small λ | code | Claude | PL1 | resolved 2026-12-17; watch out: one part weakly verified on redundant features |
| TD8 | The pairing of α by W can no longer be checked by hash once `spectral_radius` differs per α | code | Claude | MS1 | in progress: recorded and tested; analysis check pending |
| TD9 | OP2 policy for flagged neurons, and γ > 0 for silent neurons | decision | user | OP1 (moved from PR1 by the user, 2026-12-18: the rule sets g₀, which calibration targets); method D can start with the default and fall back on F4, so best settled before gate G4 | open |
| TD10 | OP2 keeps whole-run logs in memory; too large for cart-pole | code | Claude | OP2 for cart-pole | open |
| TD11 | The "SPIRES dirty" flag in run JSON is always "yes", because of `lib/libspires.a` | code | Claude (user for git) | PL1 | resolved 2026-12-17 |
| TD12 | Platform for the main-sweep phase (D15) and the ORCA H1 rerun | decision | user | OP1 for the ORCA setup and H1 (now that OP1 runs there); the 50-seed OP2 runs for the MS1 platform | OP1 on ORCA decided 2026-12-22; ORCA setup, H1 there, tests and timing done 2026-12-24; measured costs and ORCA facts applied to the plan 2026-12-25; MS1 platform open |
| TD13 | TK1a's criterion needs a bounded horizon in the plan's wording | docs | user | PR1 | open |
| TD14 | The plan and the metrics document have fallen behind the findings | docs | Claude drafts, user approves | PR1 | in progress: plan §5.2 (ε_L) and §5.3, and the metrics NRMSE section and "Where α enters", applied 2026-12-22; the rest listed in the entry |
| TD15 | Folder housekeeping: README, plan §7 layout | docs, git | Claude drafts, user approves | PR1 | in progress: README done; §7 text drafted for approval |
| TD16 | Small code issues: the unused `readout_input` key, `hr_kv_num` exits, LF1/LF6 predate the harness | code | Claude; user for `readout_input` | any time | in progress |
| TD17 | Work deferred this session: H6 file, OP3, δ*_L(S) and M(α) | work | Claude | OP1 to PR1 | resolved 2026-12-18: all done; open choices moved to TD19 |
| TD18 | OP3's details the plan leaves open (batch length, which neurons count, how the halves' errors combine), chosen provisionally | decision | user | PR1; but method D requires every match to pass OP3, so before Stage 3 the user should say whether a later change means rescoring or rerunning (calibration handoff R5) | open |
| TD19 | How M(α) is computed: post-reset correction, the direct channel's mean (metrics doc wrong for a post-reset readout), f_ref, κ̄ for silent neurons, σ_y | decision | user | PR1 | open; deferred until a calibrated config has been run (user, 2026-12-18) |
| TD20 | The activity target (≥ 70% of neurons at 0.02–0.15) and g₀·G_DC = 0.8 (D1a) can't both be met at α = 1 in a one-seed probe | decision | user | OP1 | decided 2026-12-22: method D (plan §5.2); its parameters are proposed (plan D1d); implementation by another agent |
| TD21 | Calibration details plan §5.2 leaves open: how the 10-seed check judges activity, which seeds calibrate, what happens when an order doesn't converge; and the mean-level condition | decision | user | OP1 (gate G0; the mean-level verdict before Stage 3 is judged) | proposed inside method D (per-seed judging, seeds 10001–10010, cap of 8 rounds); mean-level condition built as a switch (decided 2026-12-22), which verdict counts still open; awaiting the user's confirmation (D1d); the F1 decision on Mackey-Glass's Stage 1 was on hold pending TD22 (2026-12-28) and is back with the user since TD22 was decided (2026-12-29: Mackey-Glass stays); F1 decided 2026-12-29: widen `input_strength` once, to 40; ran, and stopped at F1 again (best at 38.93 of 40): the next F1 decision is open |
| TD22 | Which task comes first: is NARMA-n a viable replacement for Mackey-Glass (never an extra task), after Mackey-Glass's best error came out mean-driven and at the `input_strength` edge? | decision, work | user (decision, criteria, thresholds); a separate agent (study) | before OP1 resumes: calibration of the first task waits on it | **decided 2026-12-29: Mackey-Glass stays the first task, NARMA-n dropped entirely (user); IPC to be added as a measure (TD23); OP1's F1 decision back with the user (TD21).** History: started 2026-12-28: handoff `handoffs/HANDOFF_narma_viability.md` written, candidate design `narma_proposal.md`; step 0 under way: criteria V1–V6 agreed 2026-12-28 (V5: extend at an edge, at most twice; V6 to be run), V7 reported only; V4 and V5's activity follow-up made reported only 2026-12-29 (the theory assumes V̄ above threshold); proposal decisions 2–4 agreed 2026-12-29 (scaled coefficient 0.5/n; reservoir input 1.5 (u − 0.25); candidates n = 10, 20, 40, 80, 160); the proposal's decisions 5 and 8 left open when the study was dropped; no NARMA code or runs |
| TD23 | Information processing capacity (IPC; Dambre et al. 2012) as an added measure on the Mackey-Glass-calibrated reservoir, in place of NARMA-n: what to measure, how it is estimated, how it enters H1–H4 and P5/P7, and its cost | decision, work | user (decisions); Claude (note, code spec) | before the main sweep; the intact-reservoir part could run after G2 | open, added 2026-12-29: note `ms_research/technical_documents/fault_theoretical_analysis/ipc_note.md` drafted; decisions I1–I7 in it open; no IPC code or runs |

---

## Reading guide for the user's decisions

For each decision: the question in plain words, then what to read, in order. Abbreviations and symbols are explained in `GLOSSARY.md`.

Paths are relative to `ms_research/`:
- **plan** = `technical_documents/fault_theoretical_analysis/simulation_plan.md`;
- **metrics** = `technical_documents/metrics/experiment_metrics.tex` (PDF next to it);
- **theory** = `technical_documents/fault_theoretical_analysis/neuron_dropout_FOR.tex` (PDF next to it);
- **supplement** = `technical_documents/fault_theoretical_analysis/linearization_supplement.tex` (PDF next to it);
- **RESULTS** and **DEBT** = files in this folder.

**When each decision is needed** (earliest first):

| Needed before | Decisions |
|---|---|
| OP1 (calibration), next | **Decided:** TD5's input encoding, horizon and training window; D2 (L = 1024); D1a and TD20 (method D); OP1 on ORCA with an Optuna search for Stages 1 and 5 (TD12, TD20). **Work before Stage 1:** none left on the platform: the ORCA setup and H1 there are done (TD12, 2026-12-24). The measured run times are in the plan (TD12, applied 2026-12-25). **At gate G2, from α = 1 data:** TD3's gate threshold, and per seed or seed mean. **Still to confirm or decide, at gate G0:** TD21 and the rest of D1d (seeds kept as proposed and Stage 1's search settings changed at G0, 2026-12-28; still: tolerances, cap, tie-break, which mean-level verdict counts); **Stage 1 stopped at F1 (2026-12-28): the edge decision (TD21) comes first**; (TD5 done at G0 on 2026-12-28: washout 5120, WO1's one-sided reading and its three settings; test length moved to PR1); TD9 (the default can stand, with F4 as the fallback); TD18's rescore-or-rerun question |
| PR1 (pre-registration, 2027-01-01) | TD1, TD13, TD18, TD19, the rest of TD5 (including the test length, moved from G0 on 2026-12-28); TD15's plan §7 text and TD16's `readout_input` (both small) |
| The 50-seed OP2 runs for PR1 | TD12 |
| After OP1 data exist | TD4, TD2 |

### Before OP1

**TD22: which task comes first, Mackey-Glass or NARMA-n?** (Open, 2026-12-28.) Mackey-Glass's best α = 1 error sits in a high-rate, input-driven regime that is probably mean-driven, at the edge of the search range, and on a task that needs only the last few tens of inputs. A separate agent tests whether NARMA-n avoids this. It first agrees the viability criteria with you, and you set their thresholds before any NARMA reservoir run. If neither task is satisfactory, it documents which to go forward with.
1. `handoffs/HANDOFF_narma_viability.md`: "The problems found with Mackey-Glass" (P1–P4) and "What 'viable' means" (criteria V1–V7, the thresholds you set).
2. RESULTS "OP1 Stage 1 (α = 1 reference search): stopped at F1": the error by `input_strength`, the activity at the best trials, the rate-cap table.
3. RESULTS "Candidate activity rules scored on the probe points": the table of the mean-driven share by rate, which is where "above 0.10 spikes per step almost every neuron is mean-driven" comes from.
4. RESULTS "Mackey-Glass baselines at horizons 6, 17, 50 and 84": why a longer horizon doesn't add memory demand.
5. `ms_research/technical_documents/fault_theoretical_analysis/narma_proposal.md`: the NARMA literature, the candidate design and its eight decisions.
6. plan §5.2, "Risk: the reference may be mostly mean-driven" and fallback F6; and `handoffs/HANDOFF_calibration_method_D.md`, review point R3, for the opposite reading.

**TD5, input encoding: how should the Mackey-Glass series be fed to the reservoir?** Raw (mean about 0.93), or shifted to zero mean (and scaled to unit spread) with fixed constants? **Decided 2026-12-17: Jaeger's tanh(x − 1).** Kept here for the record.
1. DEBT TD5: the table of all provisional choices and why the input encoding interacts with calibration.
2. plan §5.2 "Calibration across α": calibration sets bias and input strength for activity. A raw input with a large mean acts like an extra bias of random sign per neuron.
3. RESULTS "TK1", the part on TK1c and its diagnosis: 51% of neurons silent in the untuned configuration, about half from negative input weights.
4. plan §5.3 "Tasks", Mackey-Glass bullet, and metrics "Mackey-Glass prediction: NRMSE" (the open item on horizon and lengths).

**D2 and D1a (plan items, not in this tracker): history length L, and the g·G_DC target.** Both decided 2026-12-22: L = 1024, kept after a check against the FPGA resource budget; D1a by method D (TD20).
1. plan §5.1: the table of ε_L and G_DC against α at L = 256 and 1024, and why the truncation matters.
2. plan §5.2 "Calibration across α": the target, the procedure, and RB3, whose robustness variants are now 0.75 μ_G and min(1.25 μ_G, 0.95) (they were 0.6 and 0.95).
3. plan §5.7 "Runtime budget": cost grows with L (cart-pole at L = 1024 is the problem case).
4. plan §9: D2 (L = 1024, decided) and D1a (method D, which replaced the proposed target of 0.8).
5. RESULTS "LF1": at a matched g·G_DC, the predicted mean shift doesn't depend on ε_L at all.

**TD20 (with D1a): the plan's two calibration targets conflict. Lower the g·G_DC target, loosen the activity rule, or something else?** In a one-seed probe at α = 1, no setting of the three calibration knobs gave both ≥ 70% of neurons at 0.02–0.15 spikes per step and g₀·G_DC = 0.8. **Decided 2026-12-22: method D** (plan §5.2). Kept here for the record.
1. RESULTS "OP1 feasibility probe at α = 1": the two tables and "What it shows".
2. plan §5.2 "Calibration across α": the target, and why the regime is set by g·G_DC (option b, D1).
3. DEBT TD20: the options and what each costs. For the activity rule itself, the two literature bullets ("Literature search …" and "Second reading round", with quotes and pages), and the first look at the probe points' rate spread.
4. theory, "Where the reservoir settles": the last paragraph of subsection "Spectral effect of removing a neuron" (instability at gτ_m = 1, the edge of chaos, and why computation is thought best near it), and subsection "Stability". This is what distance to instability means, to judge how much a lower target changes the question.

**TD21: three details of the calibration procedure the plan leaves open.** (a) In the 10-seed check, must every seed have ≥ 70% of neurons in band, or only the median seed? (b) Which seeds calibrate: 1–10, which the main sweep also uses, or seeds outside the sweep's range? (c) What happens to an order that doesn't reach its targets within a fixed number of adjustment rounds? **Method D now proposes answers** (per seed; 10001–10010; a cap of 8 rounds, then fallbacks), and adds the mean-level switch, whose counting verdict is open. Confirm or change at G0.
1. plan §5.2, "Method D", item 3, and "Implementing method D", Stage 3 and "Fallbacks"; plan §9, D1d.
2. plan §5.5 "Seeds and random streams": what a seed fixes, for (b).
3. DEBT TD21: the options and Claude's recommendations.

**TD3, gate rule: what fault-free Mackey-Glass error must an order reach to be compared at all?** (Decided 2026-12-24: set at gate G2 from α = 1 data only; the threshold itself is chosen then. Add RESULTS "Mackey-Glass baselines at horizon 6" to the reading.) The proposed "NRMSE ≤ 0.1" assumed a 1-step horizon. At 6 steps, the best α = 1 probe reaches 0.214, so α = 1 would fail and H1 would have no verdict. It should be stated as a rule before calibration's Stage 3, so it isn't set after seeing each order's result.
1. DEBT TD3, "Gate rule, open".
2. `handoffs/HANDOFF_calibration_method_D.md`, review point R1: the reasoning and two example rules.
3. metrics, section "Fault-free gate" and the table of tasks (the Mackey-Glass gate cell); the H1 verdict's requirement that α = 1 passes.
4. DEBT TD5, the horizon table: linear control and persistence at each horizon, the yardsticks a rule could use.

**TD5, washout and test lengths, and WO1's settings: is 5120 steps of washout enough, and is the convergence test's 10% tolerance (with 512-step windows) right?** The training window (20 000) is decided. WO1 now measures the washout's adequacy at the reference and at two matched orders.
1. DEBT TD5, "Washout: what the literature says": Wringe and Cucchi, with quotes and pages.
2. plan §5.2, "Implementing method D", Stage 2 step 5 (WO1), Stage 4, and fallback F9.
3. plan §5.3, Mackey-Glass, second bullet: the lengths as stated.

**TD9: what γ should a neuron get when its three γ estimates (from shifts of h/2, h and 2h) disagree by more than 10%?** Calibration can start with the current default (slope(h)); F4 recomputes if it changes, so this is best decided before Stage 3 and must be by gate G4. (Moved here from "Before PR1" on 2026-12-18: calibration aims g₀·G_DC at the D1a target, and g₀ is computed from these γ.)
1. plan §5.6 "What the mechanism metrics need", first bullet list: the measurement and the "flag the neuron" rule.
2. supplement, section "Measuring r_j, γ_j and V̄_j": why several step sizes, and what disagreement means (curvature of the rate curve or counting noise).
3. theory, subsection "Linearization", the paragraph after Eq. `eq:fI`: the rate is piecewise constant in the shift, so the slope is a central difference.
4. RESULTS "H5": for a clean single neuron, the three estimates agree to 0.4% (0.1756, 0.1754, 0.1748).
5. RESULTS "OP2 tooling": in the untuned network configuration, 25 of 196 active neurons were flagged; RESULTS "Mackey-Glass input encoding and horizon changed": after the input change, 283 of 300.
6. metrics "Effective recurrent gain" and "Predicted mean shift (H2)": where γ enters g₀ and M(α), so what the choice affects.

### Before PR1

**TD1: which neurons count as "active" when we count removed neurons (f_act)?** Firing ones, or all with γ > 0, which includes neurons that never fire but sit close to threshold?
1. theory, section "Where the reservoir settles", subsection "Spectral effect of removing a neuron", Eq. `eq:geff` and the paragraph after it. It already says that N, k and p count active neurons only, and ties inactivity to γ = 0. It also gives the formula for unequal γ (g² = N_act σ_W² ⟨γ²⟩).
2. theory, section "Model and fault definitions", subsection "Linearization", Eqs. `eq:spikelin` and `eq:fI`: what γ is and how it is measured.
3. supplement, section "Step 3: a smooth spike response", subsection "Averaging turns a step into a smooth curve": why input noise gives a neuron below threshold a nonzero γ.
4. metrics, section "Mechanism metrics", subsection "Effective recurrent gain": the f_act wording to be fixed.
5. plan §8 "Known issues", item 3: neurons with mean potential below threshold that still fire.
6. RESULTS "OP2 tooling", paragraph "A definition to settle": the 24 neurons that never fire but have γ > 0.

**TD13: how should TK1a's requirement, "the Mackey-Glass series matches a reference to 10⁻⁶", be worded, given that the series is chaotic?**
1. RESULTS "TK1", part "TK1a, generator": agreement to 10⁻⁶ lasts until t ≈ 2700–2900, then chaos amplifies any difference, for any two correct integrators.
2. plan §6, Phase 0, TK1 bullet: the current wording.
This is the quickest decision; it only fixes the plan's text to match what can be tested.

**TD5, remaining choices** (series start, integration step, segment layout, λ selection): DEBT TD5's table; plan §5.3 and §5.5 "Seeds and random streams". Read TD6 alongside: λ is meant to be chosen once per α.

**TD18: how exactly is "the firing rates don't drift" (the stationarity check) measured?** The plan says each neuron's rate in the two halves of the window must agree "within 3 batch-means standard errors" for at least 90% of neurons. It doesn't say how long a batch is, whether never-firing neurons count toward the 90%, or how the two halves' errors combine.
1. plan §6, Phase 2, the stationarity bullet (OP3): the current wording.
2. DEBT TD18: the provisional choices and why.
3. `harness/op3.h`, the header comment: the same choices, as implemented.
4. RESULTS "OP3 tool": how the result moves with batch length, and the synthetic test.
Like TD1, the "which neurons count" part depends on what "active" means.

**TD19: how should the predicted shift M(α), the number behind H2's pre-registered ranking, be computed?** Mainly: should the survivors' predicted shift be corrected for the resets in the post-reset potential the readout reads, and which mean should the direct channel use?
1. metrics, "Predicted mean shift (H2)": the definition, including its two open decisions (f_ref, and the post-reset correction).
2. theory, section "Theory versus implementation (SPIRES)", item "Readout state is the post-reset V": the correction's formula.
3. theory, "Two channels and two components", Eq. `eq:error`: the direct and propagated channels.
4. RESULTS "Mean-shift prediction tool": the checks and the one-seed spiking preview, with both channels separated.
5. DEBT TD19: the table of five choices.

**TD15, plan §7 text, and TD16, `readout_input`** (both small): DEBT TD15 holds a drafted replacement for the plan's layout block; approve or edit it. DEBT TD16: keep the unused "input as readout feature" option for a possible robustness variant, or delete it.

### Before the 50-seed OP2 runs

**TD12: where does the main experiment run, the laptop or ORCA?** (OP1 itself runs on ORCA, decided 2026-12-22; item 4 below predates that.)
1. plan §5.7 "Runtime budget and the pilot": measured costs, the cart-pole problem (about 260 h at L = 1024 on the laptop), option (e) ORCA, and the platform rule (one machine per experiment phase).
2. RESULTS "H1: determinism and throughput": the measured speed and the laptop's limit (about 7.9 single-core equivalents).
3. plan §9, D15.
4. DEBT TD12: why OP1 can run locally but the OP2 runs behind the pre-registered ranking must run where the main sweep runs.

### After OP1 data exist

**TD4: what if, with the frozen readout, performance collapses so fast that most orders lose half their skill before 5% of neurons are gone?**
1. metrics, section "Fault-tolerance metrics": S(f) (not clipped, ratio of seed means) and f₅₀ (including left-censoring at f₅₀ < 0.05).
2. metrics, section "Fault-tolerance verdict (H1)": a win needs a difference of at least 0.05 with non-overlapping intervals, which censored values can't give.
3. RESULTS "TK1", part "Preview of the fault protocol": the one-seed, untuned preview where NRMSE went from 0.54 to 4.0 at f = 0.1.
4. metrics "Predicted mean shift (H2)", paragraph "Output-level shift": why a frozen readout turns the survivors' mean shift into an output bias. This is H2's own mechanism.
5. plan §9, D13: the grid extension rule for the opposite case.
Don't decide until OP1's calibrated configurations have been run under faults; the preview is untuned.

**TD2: what to do about LF6's failure** (the gain-shrinkage formula missed 5% on 2 of 120 cases)?
1. RESULTS "LF6 and LF9": all numbers, how cases were counted, and the diagnosis.
2. theory, subsection "Spectral effect of removing a neuron", Eq. `eq:geff` and the following paragraph: the formula and its version for unequal γ, which is the γ²-weighted prediction in TD2's option (b).
3. metrics "Effective recurrent gain" (5% linear, 10% spiking criteria) and "Gain-restoration recovery (H3)": H3 uses the measured spectrum, not the formula.
4. plan §6, Phase 5, MX3: the same check in the spiking reservoir, which may inform the choice.

---

## Decisions

### TD1. What "active" means in f_act

- **Status:** open. **Owner:** user. **Resolve by:** MX3, and before any f_act-based number is reported.
- **Context:**
  - The metrics document ("Effective recurrent gain") predicts g(S) ≈ g₀√(1 − f_act), with f_act "the fraction of *active* neurons removed", and says "neurons far below threshold have γ_j = 0 and do not contribute to g".
  - So it treats active, firing and γ > 0 as the same set.
- **What we found:**
  - In OP2 on the TK1c config (seed 1, untuned), 196 neurons fired in the golden window.
  - Another 24 never fired but got γ > 0, because they fire when their input is shifted up by h or 2h (`RESULTS.md`, OP2 tooling).
  - So the two definitions differ by 24 of 400 neurons, 6% of the reservoir.
- **The code already disagrees with itself:**
  - `tests/linear_model/lf6_check.py` and `lf6_lf9_gain.c` count active as γ > 0.
  - `harness/op2.c` counts active as r > 0 (`active[j] = cnt > 0`), and that is what its "fraction of active neurons with agreeing γ" uses.
- **Resolving it means:**
  - Choose a definition. The theory points to γ > 0, since f_act enters through the gain; the metrics text points to firing.
  - Write it into the metrics document.
  - Make `op2.c` and the LF6 scripts use it.
  - Recompute OP2's "γ ok for ≥ 80% of active" fraction under it.
- **Note:** the choice also affects the OP2 acceptance criterion, whose denominator is "active neurons".

### TD2. LF6 failed; no follow-up decided

- **Status:** open. **Owner:** user. **Resolve by:** MX3, which tests the same prediction on spiking reservoirs.
- **Context:** LF6 checks g(S) ≈ g₀√(1 − f_act) within 5% at N = 1000, judged per seed (user decision, 2026-12-17). It failed:
  - 2 of 120 cases missed: Gaussian matrices, heterogeneous γ, f = 0.4, seeds 6 and 10 (−5.0%, −5.8%).
  - Part of each miss is that the formula counts removed neurons and ignores γ heterogeneity: weighting by γ² gives −2.9% and −3.9%.
  - The rest is single-seed spectral fluctuation (`RESULTS.md`, LF6).
- **Why it does not block:** the formula is used only for the predicted rescaling factor. MX4 (H3) uses c computed from the measured spectrum, which LF9 validated to 3e-14.
- **Options:**
  - (a) Leave LF6 as a recorded fail, and say in the thesis that the count-based prediction is accurate to about 6% per reservoir at N = 1000.
  - (b) Add a γ²-weighted prediction, g₀√(Σ_U γ²/Σ γ²), as a separately reported variant. This is not a rescue of LF6: it would be a new, pre-stated check.
  - (c) Test at larger N to show the scatter shrinking.
- **Related:** TD1 (the definition of active changes f_act).

### TD3. Recheck TK1c and the Mackey-Glass gate after OP1

- **Status:** decided (user, 2026-12-17): keep the plan's readout (post-reset V and a bias, no input feature) and recheck after OP1. **Owner:** Claude. **Resolve by:** the end of OP1, before GT1.
- **Depends on TD22 (2026-12-28):** this entry applies only if Mackey-Glass stays the first task. If NARMA-n replaces it, the TK1c recheck lapses with Mackey-Glass. The gate procedure (set at G2 from α = 1 data) would carry over to NARMA-n, per n.
- **Context:**
  - TK1c ("a fault-free α = 1 reservoir beats NRMSE 0.1") failed: 24 untuned configurations reached 0.33–0.71, against 0.045 for a linear reservoir (0.060 before the readout solver change, TD7) and 0.146 for persistence.
  - None of them was near OP1's operating point: 23% of neurons were in the activity band against the 70% target, and g₀·G_DC was 0.31 against 0.8.
- **Work remaining:**
  - Replace `tests/tasks/tk1c_states.cfg`, which holds untuned values, with the calibrated α = 1 config, and rerun `run_tk1.sh`.
  - If it still fails, the gate threshold for Mackey-Glass (metrics document, proposed NRMSE ≤ 0.1, "check against TK1/TK2 sanity numbers first") needs a decision before GT1.
  - **Added 2026-12-17:** both thresholds (TK1c < 0.1 and the gate ≤ 0.1) were set for a 1-step horizon. With the horizon now 6 steps (TD5), the linear control reaches 0.29 and persistence 0.82, so 0.1 is likely out of reach and must be restated from the calibrated numbers, whatever TK1c gives.
- **Until then:** `run_tk1.sh` exits with a failure on every run; that is expected.
- **Gate rule, open (added 2026-12-22, calibration handoff review point R1).** The metrics document requires α = 1 to pass the fault-free gate for any H1 verdict. The best α = 1 test NRMSE in the probes is 0.214, so under "≤ 0.1" there would be no H1 verdict. The metrics document's gate cell now says the threshold must be restated before calibration (applied 2026-12-22). Plan §9 still lists "NRMSE ≤ 0.1" as the proposal. **What the user decides:** a gate stated as a rule before Stage 3 of OP1, so it is not set after seeing each order's P(0). Examples from the review: below the linear control's NRMSE (about 0.29), or at most half of persistence's (0.82). Claude then drafts plan §9 and the metrics text for approval.
  - **Reopened (user, 2026-12-24): "Honestly I'm not sure if the Mackey-Glass gate makes sense. Why half of persistence? Wouldn't that change depending on the Mackey-Glass parameters?"** The drafts below are on hold. Claude's answer:
    - Persistence's NRMSE is fixed by the series' autocorrelation ρ(h) at the horizon: √(2(1 − ρ(h))). That gives ρ(6) ≈ 0.664 from 0.820. So it changes with τ_MG, a, b, the exponent, the sampling step and h, all of which the plan fixes.
    - The "half" has no source.
    - Persistence is a weak baseline: the best *linear* predictor of x_{n+6} from x_n alone has NRMSE √(1 − ρ²) ≈ 0.748, already below 0.820.
    - Proposed alternative anchor: the best *memoryless* predictor, E[x_{n+h} | x_n], estimated on a long series. "The reservoir must beat it" then means "its memory helps", which needs no arbitrary factor.
    - **Computed (2026-12-24, user: "Yes, compute the memoryless predictor's error"; `analysis/mg_baselines/`, RESULTS "Mackey-Glass baselines at horizon 6").** Four series from `mg.c`, 200 000 samples each; fit on one, scored on the other three and on 117 windows of 5000 steps. Persistence is 0.819 (formula √(2(1 − ρ)) with ρ(6) = 0.6645 gives 0.8192). The linear fit on x_n is 0.747. **The best memoryless predictor is 0.732** (binned conditional mean, out of sample; windows 0.730–0.734). Polynomials converge to the same value from above. So knowing only x_n gains little over a straight line.
    - **Context, with memory:** a linear fit on the last k values of x gives 0.370 (k = 2), **0.198 (k = 4)**, 0.136 (k = 8), 0.117 (k = 17) and 0.110 (k = 34). The best α = 1 spiking probe so far (0.214, a test score) is worse than 4 past values with a linear readout. The linear-control reservoir (about 0.29) is worse than that too.
  - **User, 2026-12-24: "No, I feel like 0.732 is too high of a gate threshold. What if we run an initial gate-setting calibration to see a sample range of skill levels we can acheive?"** Claude's answer, as a proposal:
    - No separate run is needed. Stages 1–2 of calibration already give that range at α = 1: Stage 1's 240 Optuna trials × 3 seeds map the validation error over the knob space, and Stage 2 gives the reference's test NRMSE on 10 seeds.
    - Set the gate at gate G2, from α = 1 data only, before Stage 3 matches any fractional order. This keeps the rule ahead of every fractional P(0), the numbers that decide which orders H1 compares. Pre-registration allows setting it after fault-free data, but a gate chosen after seeing each order's P(0) could be tailored to include or exclude orders.
    - Write down now, with the date, that the threshold will be chosen at G2 from α = 1 data. Record at G2 exactly what the user saw. Stage 5 (each order's own optimum) and every Stage 3–4 P(0) stay unseen until the gate is fixed.
    - **Decided (user, 2026-12-24): "Yes, set the gate at G2 from α = 1 data. Note that in the simulation plan. Update the handoff."** Applied to plan §5.2 ("Gate G2": what is shown, α = 1 only, what the user states, what is recorded, no change after Stage 3 starts), plan §9's gate row, plan TK1 (the calibrated α = 1 reservoir passes the gate set at G2) and Stage 0's decided list. The calibration handoff is updated: the Stage 0 row, a G2 step in the order of work, R1 settled, and activity-only reporting for early checks at α < 1.
    - **Still open, decided at G2:** the threshold, and per seed or seed mean.
    - **Still to do:** the metrics document's gate cell. It still says the 0.1 threshold "must be restated before calibration". Claude drafts it at G2 with the actual rule.
  - **Earlier decision (user, 2026-12-24), superseded the same day by the G2 procedure above; its drafts are not to be applied: "Use half of persistence's error as the gate."** Mackey-Glass passes the gate when P̄(0) ≤ ½ × the NRMSE of persistence (predicting x_{n+h} = x_n) at the task's horizon: 0.41 at h = 6, where persistence gives 0.820 (50,000-time-unit series, 2026-12-17). It guarantees a usable skill 1 − P(0) of at least 0.59.
    - **Still open:** whether the gate applies to the seed mean P̄(0), as the metrics document defines it, or to every seed (the user's per-seed preference). Asked separately.
    - **Before calibration's Stage 3:** recompute persistence's NRMSE with `mg.c`, the task's sampling and h = 6, on a long series from a fixed seed, and state the threshold to 3 digits. 0.820 was a scratch computation, not a kept result.
    - **Draft text (Claude, 2026-12-24; for approval, neither document edited):**
      - *Metrics document, table of tasks, Mackey-Glass gate cell:* replace the current `\decide{threshold. The example $\le 0.1$ …}` with
        `$\le \tfrac12$ of persistence's NRMSE at the same horizon (predicting $x_{n+h} = x_n$): $\le 0.41$ at $h = 6$ \decide{gate on the seed mean $\bar P(0)$, or on every seed}`
      - *Metrics document, "Fault-free gate", after "They are never dropped silently.":* add "For Mackey-Glass the threshold is half of persistence's NRMSE at the task's horizon. Persistence has no parameters and is fixed before any reservoir is run, and the threshold leaves a usable skill $1 - \bar P(0)$ of at least 0.59, so $S(f)$ has a well-conditioned denominator."
      - *Plan §9, the gate row:* replace "Gate thresholds for Mackey-Glass and N-MNIST | NRMSE ≤ 0.1; accuracy ≥ 0.90 — check against TK1/TK2 sanity numbers first" with "Gate thresholds for Mackey-Glass and N-MNIST | Mackey-Glass: NRMSE ≤ ½ of persistence's at the same horizon, 0.41 at h = 6 (user, 2026-12-24; per seed or on the seed mean still open); N-MNIST: accuracy ≥ 0.90, check against TK2's sanity numbers first".
      - *Plan §6, Phase 0, TK1:* replace "ridge readout on a fault-free α = 1 reservoir beats NRMSE 0.1 (sanity, not the gate)" with "ridge readout on the calibrated fault-free α = 1 reservoir passes the Mackey-Glass gate (NRMSE ≤ 0.41 at h = 6; DEBT TD3)". The "to 10⁻⁶" wording in the same bullet is TD13's.

### TD4. Fault-metric behaviour with the plan's readout

- **Status:** open. **Owner:** user. **Resolve by:** the PL1 pilot, which is when the f grid and seed counts are set.
- **Context:** in a one-seed preview on the untuned TK1c config (`RESULTS.md`, TK1, "Preview of the fault protocol"):
  - NRMSE went from 0.54 (f = 0) to 0.80 (f = 0.05), 3.99 (f = 0.1) and 11.8 (f = 1).
  - The frozen readout turns the survivors' mean shift into a large output bias.
  - So S(f) reached about 24, and S = 0.5 was crossed just below f = 0.05, the first grid point.
- **What the metrics document already covers** (corrected 2026-12-17; the first version of this entry said it assumed S between 0 and 1, which was wrong):
  - S is explicitly not clipped; values above 1 are reported as measured.
  - S is computed from seed-averaged performance (a ratio of means), not as a mean of per-seed ratios.
  - f₅₀ below the first grid point is reported as left-censored, "f₅₀ < 0.05".
- **Why it still matters:**
  - If this persists at calibrated configurations, many orders could be left-censored at f₅₀ < 0.05. The H1 verdict needs differences of at least 0.05 with non-overlapping intervals, so orders censored at the same bound cannot be told apart, and the grid's first step (20 neurons) is too coarse.
  - With NRMSE values of 4–12 at some seeds, the seed-averaged P(f) is dominated by the worst seeds.
  - Plan D13 only covers the opposite case, S staying below 0.5 at f = 0.40.
- **Options, if needed after OP1:**
  - A finer grid at low f (for example 0.01 steps up to 0.1).
  - A robust summary (median over seeds, or f₅₀ with censoring).
  - Report S unclipped and note it.
- **Note:** this is also exactly the mean-shift mechanism H2 is about, so it is a finding as well as a measurement problem.

### TD5. Mackey-Glass task choices made provisionally

- **Depends on TD22 (2026-12-28):** the Mackey-Glass-specific choices below (encoding, horizon, series start, integration, the 6-step citation) matter only if Mackey-Glass stays the first task. The lengths, washout and WO1 settings are task-independent, and would carry over to NARMA-n.
- **Status:** open, except three rows: input encoding and horizon decided and implemented (2026-12-17), training window 20 000 decided (2026-12-22; the code default changed to 20 000 on 2026-12-27 by the calibration session; the tests and configs that relied on the old default are rerun after gate G0, and their changed numbers go in RESULTS). Their plan and metrics text was applied on 2026-12-22 (TD14), as was the washout check WO1 (below). Washout decided at gate G0 on 2026-12-28: keep 5120 and the plan's order (user: "Keep the plan's order"), so the washout is fixed before Stage 1 and WO1 checks it at the reference, with F9 if it fails. Claude had offered, as an alternative not in the plan, running WO1 at the Stage 1 probe point first and setting the washout from its result; not taken. Test length moved to PR1 at gate G0 on 2026-12-28 (user: "Leave it open until pre-registration"): the test segment comes after the training window in the series and is used only for test NRMSE, so it changes no calibration result (training states, validation on the last 20% of the training window, operating point); 5000 stays the default meanwhile. WO1's reading decided at gate G0 on 2026-12-28 (user: "Use the one-sided reading for pass/fail, but record the two-sided reading as well"); code changed the same day (TD21 item 9), plan text drafted below and APPLIED 2026-12-28 (user: "Approve the draft"). WO1's tolerance (10%), window (512 steps) and plateau (5 windows) kept as proposed at gate G0 on 2026-12-28 (user: "keep the three numbers as proposed. If WO1 fails we will adjust the gaps"), so on F9 the first thing to revisit is these settings, with the measured T_conv and plateaus in hand. The plan's sentence "The 10% tolerance, the 512-step windows and the 5-window plateau are proposed (D4)" still says proposed and is left as it is; recorded here instead (user, 2026-12-28): WO1's 10% tolerance, 512-step windows and 5-window plateau were kept as proposed at gate G0 (2026-12-28). TD5 has nothing left for G0. Still open before PR1: series start, integration step, sampling step, λ pooling rule, and the citation for the 6-step horizon. **Owner:** user. **Resolve by:** the input encoding before OP1, because the calibrated bias and input strength depend on how the input is fed in (corrected 2026-12-17; first written as PR1). The other choices by PR1, since they are part of what gets pre-registered.
  - **Draft for plan §5.2, Stage 2 step 5, the "Convergence time" bullet (Claude, 2026-12-28). APPLIED to the plan 2026-12-28 (user: "Approve the draft").** Replace its first sentence, "$T_{\mathrm{conv}}$ is the start of the first window after which each measure stays within 10% of its plateau.", with:
    > $T_{\mathrm{conv}}$ is the start of the first window after which each measure stays no more than 10% above its plateau; a window below the plateau counts as converged. The two-sided reading (within 10% either side) is recorded beside it but decides nothing (user, gate G0, 2026-12-28).
  - **Input encoding: decided (user, 2026-12-17): "Use Jaeger's tanh(x − 1) encoding".** The reservoir input is u_n = tanh(x_n − 1), with the fixed constant 1 taken from Jaeger (2001, GMD Report 148, §6.1), restated as the benchmark's standard step by Wringe, Trefzer & Stepney (2025, arXiv:2405.06561, §5.1, eq. 13). The target stays x_{n+horizon}, untransformed, so NRMSE keeps its meaning. On a 50,000-time-unit reference series the input's mean falls from 0.930 to −0.065 (std 0.226 → 0.216). Known cost, for the thesis text: Jaeger adds random-sign per-neuron offsets on purpose ("to increase the variability of the individual units' dynamics", §6.2); this encoding removes the ones the raw mean created.
  - **Horizon: decided (user, 2026-12-17): "Go with a 6-step horizon".** Target x_{n+6}. Reason: 6 steps ahead is the standard horizon for *direct* Mackey-Glass prediction, which is what our readout does; the reservoir-computing benchmark's 84 steps is a free run with output feedback, a different task. Citation for the 6-step convention still to be verified: Claude named Lapedes & Farmer (1987), Moody & Darken (1989) and Jang (1993, ANFIS) from memory; they are not yet in Zotero. Jaeger §6.3.2 confirms only that such models use points spaced "mostly k = 6" apart.
    - **Literature check (Claude, 2026-12-28, user: "What does the current literature say about six-step Mackey-Glass reservoir computing?"; Zotero full texts via `mutool`, plus web searches).**
      - **Origin of the 6:** Lapedes & Farber (1989, "How neural nets work", in Zotero 9DVFNEKM): feedforward nets with tapped-delay inputs predicting x(t + P) for P = 6 to 100 in steps of 6, τ = 17 and 30, error = RMS / std of the data (an NRMSE). The often-cited ANFIS setup (Jang 1993; MathWorks' `mgtsdemo`) predicts x(t + 6) from x(t − 18), x(t − 12), x(t − 6), x(t). Jaeger 2001 §6.3.2: such models use 4 points "mostly k = 6" apart (Takens embedding). In all of these **the delays are given as inputs**; the model itself needs no memory.
      - **Reservoir-computing convention:** Jaeger 2001 and later RC work use a free-running 84-step prediction with output feedback (NRMSE84, sometimes 120), the tanh(x − 1) encoding, washouts of 1000 (100 in Roeschies & Igel), sequences of 3000 or 21 000 (Wringe et al. 2025, §5.1 and Table 3). Wringe calls the benchmark well documented and "rather challenging" for τ ≥ 16.8, and flags the single-value NRMSE over runs as unusual. No source read uses direct 6-step prediction from a single input with a reservoir.
      - **Physical RC in Zotero:** Soriano 2015 uses one-step Santa Fe prediction, not Mackey-Glass; Zhang 2023 (HZO) reports Mackey-Glass NRMSE 0.13 without stating a horizon in the passages read.
      - **So our task is a hybrid:** the horizon of the feedforward/embedding literature, the encoding of the RC literature, and a single input, so the reservoir must supply the embedding delays (about 18 steps) itself. The 6-step citation still rests on Lapedes & Farber (now read) and on Jang and Moody & Darken (not read, not in Zotero). No RC paper with this exact setup was found; that is a search result, not proof that none exists.
      - **What the baselines say about memory (RESULTS "Mackey-Glass baselines at horizon 6"):** memoryless optimum 0.732; linear in the last k values 0.370 / 0.198 / 0.136 / 0.117 / 0.110 at k = 2 / 4 / 8 / 17 / 34. Stage 1's best (0.092) beats all of them, so the task does use memory, but its value is concentrated in the last few tens of steps, far short of L = 1024.
      - **Horizons 17, 50 and 84 (Claude, 2026-12-28, user: "Yes, run the baselines at horizons 17, 50 and 84"; RESULTS "Mackey-Glass baselines at horizons 6, 17, 50 and 84").** A nonlinear readout of the last 17–34 values reaches below 0.0001 at h = 6 and 17, 0.0015 at 50 and 0.0071 at 84; values older than 34 steps never help. So a longer horizon does not make the task need longer memory. Correction to the bullet above: the linear k-lag models keep improving up to k = 272 at every horizon, because they use extra lags to make up for being linear, so they don't show where the task's memory ends; the nonlinear result does. The conclusion (a few tens of steps) stands on that.
  - **Done (2026-12-17):** `input_encoding` key (`tanh_shift` default, `raw`), `horizon` default 6, both in the run JSON; old settings reproduce the old JSON exactly; TK1, FP1, the OP2 tooling and the ridge numerics check rerun. Numbers before and after: `RESULTS.md`, "Mackey-Glass input encoding and horizon changed". New finding there: the untuned config now fires in sparse bursts and 94% of active neurons get γ flags, a risk for OP2's ≥ 80% target and TD9 if calibrated configs are sparse too.
  - **Remaining:** the draft texts below were applied on 2026-12-22, and the two citations added to the metrics bibliography. Left: verify a citation for the 6-step horizon, and restate the thresholds that assumed horizon 1 (TD3; the gate rule before Stage 3).
  - **Draft for plan §5.3, Mackey-Glass, second bullet** (for approval; the plan is not edited). **Superseded 2026-12-22** by the full §5.3 draft in TD14, which includes this bullet; **applied to the plan 2026-12-22.** The metrics-document draft below was also superseded and applied (TD14):

    > - One input channel, u_n = tanh(x_n − 1) (Jaeger 2001, §6.1; the standard shift for this benchmark, Wringe et al. 2025, eq. 13), so the input carries no large DC component that would act as a per-neuron bias; target x_{n+6}, untransformed. The 6-step horizon is the usual one for direct prediction of this series [citation to verify]; the reservoir-computing benchmark's 84-step free run (Jaeger 2001, §6.3.1) needs output feedback and is not used. Sampling step 1; washout ≥ max(5L, 5000) steps (at least the reservoir's memory, Wringe et al. §9.2); 10 000 training and 5 000 test steps (**D4**; lengths still proposed).

  - **Draft for the metrics document, "Mackey-Glass prediction: NRMSE", Definition** (for approval). **Superseded 2026-12-22** by the fuller metrics draft in TD14: replace "The reservoir is driven by $x_n$ and the readout predicts $x_{n+h}$ for horizon $h$ \decide{prediction horizon $h$, sampling step, and train and test lengths}." with "The reservoir is driven by $u_n = \tanh(x_n - 1)$~\cite{jaeger2001} and the readout predicts $x_{n+h}$ with horizon $h = 6$ \decide{sampling step, and train and test lengths}." (citation key to match the user's bibliography).
  - **Earlier notes on the horizon choice** (kept for the record):
    - Literature: the reservoir-computing benchmark tests 84 steps ahead (sometimes 120), but with a network that runs freely on its own output after teacher forcing (Jaeger 2001 §6.3.1; Wringe et al. Table 3). Our readout predicts directly from the current state, with no output feedback.
    - Fault-free test NRMSE measured on 2026-12-17, raw input, seeds 1 and 2 (scratch runs of `mg_run` with `horizon` overridden; not kept as results). "Linear" is the TK1c linear control, not the best possible linear model; "spiking" is the untuned TK1c config, so its numbers are only indicative. Persistence is "predict x_{n+h} = x_n" on a 50,000-time-unit series.

      | Horizon | Linear control | Spiking, untuned | Persistence |
      |---|---|---|---|
      | 1 | 0.045, 0.044 | 0.536, 0.533 | 0.146 |
      | 6 | 0.299, 0.289 | 0.723, 0.724 | 0.820 |
      | 17 | 0.374, 0.366 | 0.507, 0.505 | 1.730 |
      | 50 | 0.517, 0.510 | 0.795, 0.791 | 0.771 |
      | 84 | 0.543, 0.534 | 0.789, 0.770 | 1.630 |

    - Consequence for any horizon above 1: the Mackey-Glass gate threshold (NRMSE ≤ 0.1, plan §9) and TK1c's sanity threshold were set with a 1-step horizon in mind. At 6 steps even the linear control is at 0.29, so both thresholds need restating (ties to TD3).
- **Context:**
  - D4 (metrics document; plan §5.3) leaves the horizon, sampling and lengths open, with proposals.
  - Writing `mg_task.c` required concrete values. Claude used the plan's proposals where they exist and chose the rest.
  - None was explicitly approved.
- **The choices** (all config keys, defaults in `tasks/mackey_glass/mg_task.h`):

| Choice | Value used | Source |
|---|---|---|
| Horizon, sampling step | **horizon decided and implemented: 6 steps** (was 1); one sample per time unit (still proposed) | user, 2026-12-17; plan proposal |
| Washout, train, test | max(5L, 5000) = 5120 at L = 1024, checked by WO1 (plan §5.2, applied 2026-12-22); **washout decided at G0, 2026-12-28: 5120**, fixed in advance, WO1 checks it (user: "Keep the plan's order"); **train decided 2026-12-22: 20,000** (user: "double the training window to 20 000 steps"; was 10,000; code default changed 2026-12-27); 5,000 | plan proposal (Claude, 2026-12-15 redraft, no written rationale); train by the user |
| Input encoding | **decided and implemented:** u_n = tanh(x_n − 1) (Jaeger 2001 §6.1); key `input_encoding` | user, 2026-12-17 |
| Series start per seed | constant pre-history x_hist ~ U[0.5, 1.3] from the task stream, first 1000 time units discarded | Claude; plan §5.5 says only that the task stream sets the "Mackey-Glass start" |
| Integration | RK4, h = 0.01, Hermite midpoint delay | Claude; plan says "RK4" |
| Evaluation segment | after each fault level: reset, washout on the segment before the test window, then test; P(0) is measured the same way | Claude, following plan §5.4 |
| λ selection | 80/20 split of the training window, grid 1e-14…1e2 in factors of 10; pooled over the calibration seeds by the mean squared validation NRMSE (`mg_pick_lambda.py`, 2026-12-17) | Claude; see TD6 |

- **Washout: what the literature says (read 2026-12-22, user's request; full text from Zotero, extracted with `mutool`).**
  - **Wringe, Trefzer & Stepney 2025** (arXiv:2405.06561v2):
    - §2.3.3 (PDF p. 7): a washout "puts the reservoir into a state so that results are independent of its earlier history … This forgetting is possible because of the reservoir's fading memory property."
    - §9.2 (PDF p. 36), best practice: "State which subsets of the data source are used for washout, training, and testing, and justify the values chosen." The washout "is usually at least the length of the reservoir's fading memory, and is used to ensure that the reservoir is driven solely by the inputs and not influenced by its initial state". Different washout lengths must be recorded, because they change which part of the data is trained and tested on.
    - Table 3 (PDF p. 19), Mackey-Glass practice: Jaeger used washouts of 1000 steps with 3000- or 21 000-step sequences. Roeschies & Igel used 100 ("whereas prior works have used washouts of 1,000", §5.1). No rule beyond "at least the fading memory".
  - **Cucchi et al. 2022:**
    - §3.5.3, "Washout period": initial conditions can affect "the initial time steps of the reservoir's response", so "one often discards initial time steps". "Whether or not this will be helpful can be tested by passing the same input time series at two different initial conditions of the reservoir and comparing their performance."
    - §3.6, step (c): "the length of the washout period can be assessed by feeding the same input signal into the reservoir with different initial conditions. The two trajectories of reservoir states over time should converge, and the time until convergence indicates a suitable duration of the washout period."
  - **What this gives us (Claude's reading):**
    - A citable criterion (at least the fading memory, Wringe §9.2) and a citable measurement (time to convergence from two initial conditions, Cucchi §3.6(c)). Neither paper gives a number for our reservoir.
    - Our 5120 steps is 5 × L. L is a hard limit on how far back the neuron's own memory reaches, so 5120 meets "at least the memory length" for the direct term. Through the recurrence, older inputs still reach the network indirectly, so 5 × L is a margin, not a measured value.
    - A spiking network may not converge exactly from two initial states (if it is chaotic, spike times never re-align). The usable form of Cucchi's test is then convergence of what we use: per-neuron rates, readout state means, or the readout output.
    - Supporting evidence already in hand: all 33 saved probe runs pass OP3 stationarity, with at least 97.7% of active neurons agreeing. With 500-step batches that check is, if anything, stricter than intended (TD18), so the pass is meaningful.
  - **Draft plan text: the washout convergence test WO1 (Claude, 2026-12-22, at the user's request). APPLIED to the plan 2026-12-22** (user: "Yes"), all three insertions plus the §6, §9 and reference-list lines, with two small additions: Stage 2's cost now says "plus a few for WO1", and §6's OP1 bullet says fallbacks F1–F9 and that WO1 must pass where it is run. The implementation notes are in the calibration handoff. Kept below as drafted.

    **(1) Plan §5.2, "Implementing method D", Stage 2: a new step 5, after "Report":**

    > 5. **Washout check (WO1).** The washout must be at least the reservoir's fading memory, so that "the reservoir is driven solely by the inputs and not influenced by its initial state" (Wringe et al. 2025, §9.2, PDF p. 36). Its length can be measured by "feeding the same input signal into the reservoir with different initial conditions … the time until convergence indicates a suitable duration of the washout period" (Cucchi et al. 2022, §3.6(c), PDF p. 24; also §3.5.3, PDF p. 22). WO1 does this at the reference, on seeds 10001–10003:
    >    - **Two initial conditions, without restoring state.** Both copies are fresh reservoirs built from the same (config, seed) (pitfall 11). Copy A starts at $V = 0$ on the common input, as every run does. Copy B is first driven for 5120 steps by a different Mackey-Glass segment, from a pre-history drawn from a separate stream, and then receives the same common input. So it enters the common segment from a different, input-driven state.
    >    - **What must converge.** A spiking reservoir need not converge exactly: unlike the echo-state networks of Cucchi et al. (§2.4.1, Fig. 4, PDF p. 10), spike times from two starts may never re-align. So WO1 compares the quantities the experiment uses. Over consecutive 512-step windows of the common segment (washout plus training window, 25 120 steps), it computes:
    >      - the mean over neurons of $|r_j^A - r_j^B|$, divided by the mean rate;
    >      - the same for the mean post-reset $V_j$ (the readout state);
    >      - the RMS difference of the two copies' readout outputs divided by $\sigma_y$, with that seed's fixed-λ readout from step 2.
    >    - **Convergence time.** $T_{\mathrm{conv}}$ is the start of the first window after which each measure stays within 10% of its plateau. The plateau is the median over the last 5 windows of the common segment. The plateau is reported too: a plateau well below the reference's test NRMSE means the two copies give practically the same predictions.
    >    - **Pass:** $T_{\mathrm{conv}} \le$ 5120 steps (the washout) on every seed tested, for all three measures. Cost: 6 runs of about 30 000 steps, a few CPU-minutes.

    **(2) Plan §5.2, Stage 4, "Report": a new bullet:**

    > - Repeat WO1 at the lowest order matched (α = 0.1 if it is calibrated, otherwise the lowest that is) and at α = 0.5, seeds 10001–10003. Low orders have the longest-lived power-law memory within the L-step history, and the most leak from truncation (§5.1), so they bracket the range.

    **(3) Plan §5.2, "Fallbacks": a new row:**

    > | F9 | WO1 fails: $T_{\mathrm{conv}}$ exceeds the washout on any seed tested | Stop and report every $T_{\mathrm{conv}}$. Options to present: lengthen the washout to the next multiple of L above the largest $T_{\mathrm{conv}}$, which means redoing Stages 1–4, because the training states change; or keep it and record the failure as a limitation. The user decides |

    **Also:** add WO1 to §6, Phase 2, with one line: "WO1 (must): washout convergence at the reference and at two matched orders; Section 5.2, Stage 2 step 5 and Stage 4." In §9, the washout row of D4 should then cite WO1. Add Wringe et al. 2025 to §5.2's reference list, which has Cucchi but not Wringe: "Wringe, C., Trefzer, M. & Stepney, S. (2025). Reservoir computing benchmarks: a tutorial review and critique. *Int. J. Parallel Emergent Distrib. Syst.* 40:313–351. Section numbers and PDF pages are those of arXiv:2405.06561v2."

    **Implementation notes, for the calibration handoff once approved:**
    - WO1 needs a small driver, since `mg_run` has fixed segments: two reservoirs, B's prefix, windowed measures and the readout applied to both. It needs known-answer tests:
      - two identical copies give $T_{\mathrm{conv}} = 0$ and plateau 0;
      - a synthetic exponentially decaying difference gives the known $T_{\mathrm{conv}}$.
    - The 10% and 512-step choices are Claude's proposals. They need the user's confirmation, like D1d.
- **Why the input encoding matters most:** a raw input with mean 0.93 is a DC drive of input_strength·W_in·0.93, so it interacts with the bias in calibration. Centring the input would separate the two (bias sets activity, input_strength sets fluctuation).
- **Resolving it means:** the user confirms or changes each row; the confirmed values go into the plan (D4) and into the calibrated config files.

### TD9. OP2 policy for flagged neurons and silent neurons with γ > 0

- **Status:** open. **Owner:** user. **Resolve by:** OP1 (moved from PR1 by the user, 2026-12-18). First filed as PR1 because M(α) uses γ, but calibration targets g₀·G_DC with g₀ = ρ(W diag(γ)), so the rule sets the calibrated `spectral_radius`; and OP2's acceptance target (≥ 80% of active neurons unflagged) is part of accepting an operating point.
- **Context:**
  - OP2 flags an active neuron when its γ estimates at h/2, h and 2h differ by more than 10% (flag 1), or when slope(h) = 0 (flag 2). In the TK1c config, 25 of 196 active neurons were flagged.
  - The plan says "otherwise flag the neuron" and sets an acceptance target (≥ 80% unflagged), but not what γ a flagged neuron gets in g₀ and M(α).
  - The code currently uses slope(h)/G_DC for every neuron, flagged or not, and includes silent neurons whose γ > 0 (TD1).
- **New evidence (2026-12-18, OP1 probe; RESULTS "OP1 feasibility probe at α = 1"):** `mg_op2` now reports g₀·G_DC under each option and the agreement fraction at 20%, 30% and 50% (`op2.td9_variants`). At 12 denser operating points (α = 1, seed 1), 65–87% of active neurons agree at 10% (target ≥ 80%), 85–97% at 20%. For g₀, the options barely differ: median and slope(2h) within 4.1% of slope(h), silent → 0 within 0.3%; only flagged → 0 moves it much (0.9–15% lower). So for calibration the real questions are (i) whether flagged neurons are zeroed, and (ii) whether the ≥ 80% at 10% acceptance target stands, since several plausible operating points miss it.
- **Evidence (2026-12-17):** with the new input encoding and horizon, the same untuned config fires in sparse bursts (70% of steps silent) and 283 of 300 active neurons are flagged (`RESULTS.md`, "Mackey-Glass input encoding and horizon changed"). If calibrated configs are also sparse, this rule decides γ for most neurons, not a few.
- **Options for flagged neurons:** keep slope(h) (current); use the median of the three; set to 0; or exclude the neuron from g₀ and M(α).
- **Resolving it means:** a rule for flagged neurons and a decision on the ≥ 80% acceptance target, stated in the plan before OP1, implemented in `op2.c` (the variants are already computed there, so switching is a one-line change).
- **How method D handles it (2026-12-22, plan §5.2):** calibration proceeds with the current default, slope(h), unless the user decides otherwise at gate G0. If TD9 is later settled differently, F4 recomputes G from the stored variants with no rerun, and redoes Stage 3 steps 3–4 only for orders where a seed leaves its band. A missed ≥ 80% target is reported, not blocking (F8). So TD9 no longer blocks the start of calibration. Deciding it before Stage 3 avoids F4's rework, and it must be decided before gate G4, since the approved configs depend on it. Zeroing flagged neurons is the only option that moves g₀ much (0.9–15% lower in the probe).

### TD18. OP3's details, chosen provisionally

- **Status:** open. **Owner:** user. **Resolve by:** PR1. OP3 can run in OP1 with the provisional choices, because every count is reported and can be recomputed under other choices without rerunning the simulation.
  - **Update 2026-12-22:** method D makes passing OP3 a requirement for every match (plan §5.2, Method D item 4; F7), and the plan has no fallback for a later change to these choices. A recount needs no rerun, but a match that then fails OP3 would mean redoing that order's Stage 3. The calibration handoff (R5) asks the user, before Stage 3, which of the two applies; record the answer here.
- **The plan's wording** (§6, Phase 2): "each neuron's rate in the two halves of the measurement window agree within 3 batch-means standard errors for ≥ 90% of neurons". It doesn't fix the details below.
- **Provisional choices** (Claude, 2026-12-17; in `harness/op3.h`):

| Detail | Choice | Why |
|---|---|---|
| Window | the OP2 golden window (the training window: 20 000 steps for Mackey-Glass since 2026-12-22, 10,000 before; the `harness/op3.h` header comment still says 10,000, to update when the default changes) | the rates OP2 measures should be stationary over the window they are measured on |
| Batches | 10 per half, i.e. 500 steps at the Mackey-Glass defaults; 5 and 20 also reported | a trade-off, not settled. A batch should be longer than the correlations in the rate, and the neuron's memory spans L = 1024 steps: 500-step batches may understate the error, making the check stricter than intended. 5 per half gives 1000-step batches (about L), but then each half's error is estimated from only 5 values, which is noisy. A longer window would allow both. **Update 2026-12-22:** the training window, which is OP3's window, is now 20 000 steps, so 10 batches per half are 1000 steps, about L |
| Combining the halves | agree if the difference is at most 3·√(se₁² + se₂²) | the standard error of a difference of two independent means |
| The 90% counts | neurons that fired at least once in the window (as OP2's "active"); the fraction over all N reported too | a silent neuron agrees trivially and would inflate the fraction |

- **What the numbers look like:** on the untuned TK1c config, 196 of 196 active neurons agree at 10 batches per half, 100% at 20 and 96.9% at 5. On synthetic stationary spike trains, 99.2% agree; neurons whose rate doubles halfway all disagree (`RESULTS.md`, OP3 tool).
- **Related:** TD1 decides "active", which is also this check's denominator.
- **Resolving it means:** the user confirms or changes each row; the plan's OP3 bullet states them.

### TD19. How the predicted shift M(α) is computed

- **Status:** open, deferred by the user (2026-12-18): decide after a calibrated config has been run. **Owner:** user (Claude drafts the metrics text). **Resolve by:** PR1, since M(α) is the pre-registered prediction. **Blocked on:** OP1 calibration (needs the user's go-ahead and where it runs), then `mean_shift.py` on the calibrated Mackey-Glass config with per-seed variant comparisons reported to the user.
- **Context:** the tool (`analysis/mean_shift.py`, TD17) computes M(α) as the metrics document defines it, but five details are open or wrong in the document. The tool reports every variant, so choosing needs no rerun.
- **The choices:**

| Detail | What the tool does now | Evidence and options |
|---|---|---|
| (a) Post-reset correction of the survivors' shift (theory Sec. 9) | "corrected" is the main value: dV = (1 − G_DC κ̄ γ) δ | Untuned seed: the uncorrected form tracked the measured propagated shift better (3.5–25% against 24–37%). Options: corrected, uncorrected, or decide on a calibrated config |
| (b) The direct channel's mean | the removed neurons' golden mean post-reset V (measured; exact, since they read 0) | The metrics document's x̄_S (free-potential mean) is wrong for a post-reset readout: off by 2–4× in the preview. Recommended: the measured mean V. Draft metrics text below |
| (c) f_ref | M reported at every f | Metrics document's open decision: one f_ref (e.g. 0.2), or an average over f |
| (d) κ̄ for a neuron that never fired | V_th − V_reset (the smallest reset) | Only matters with the correction on; affects few neurons |
| (e) σ_y | std of the test target (the NRMSE denominator) | Or the std of the fault-free prediction |

- **Draft for the metrics document, "Output-level shift"** (for approval; not edited): replace $\xb_{\mathcal{S}}$ in $\Delta\bar y(\mathcal{S})$ by "$\bar v_{\mathcal{S}}$, the dropped neurons' mean readout state in the golden run (the post-reset potential for Mackey-Glass and cart-pole, D11), which is what the frozen readout loses when they read 0", and state the choice made for (a).
- **Related:** TD1 and TD9 (which γ enters A).

### TD20. The two calibration targets conflict at α = 1

- **Decision (user, 2026-12-22): "Let's settle with D."** Method D: the α = 1 Mackey-Glass optimum by validation error is the reference, and every order is matched to its mean rate, silent fraction and g₀·G_DC within the reference's seed spread. This replaces both the 70% band and the 0.8 target.
  - Definition, citations, implementation Stages 0–5 and fallbacks F1–F8: plan §5.2. Proposed sub-parameters: plan §9, D1d.
  - Another agent implements it. The plan's gates G0, G2 and G4, and F1 and F3b, require the user.
  - TD21's three details are now set inside D, as proposals: per-seed judging; seeds 10001–10010; a cap of 8 rounds, then the fallbacks.
- **Status:** decided 2026-12-22 (was open). **Owner:** user (Claude drafts the plan text). **Resolve by:** OP1; it has to be settled with D1a, before any config is calibrated.
- **Context:**
  - Plan §5.2 asks, per (task, α), for ≥ 70% of neurons at 0.02–0.15 spikes per step (set by `bias` and `input_strength`) and g₀·G_DC within 5% of a common target, proposed 0.8 (set by `spectral_radius`).
  - The probe of 2026-12-18 (α = 1, seed 1, 90 activity points, 12 OP2 points; RESULTS "OP1 feasibility probe at α = 1") found no setting meeting both. Raising `spectral_radius` spreads the rates both ways; at g₀·G_DC 0.79 only 34.5% are in band (16% silent, 32% above 0.15). The best OP2 point with ≥ 70% in band has g₀·G_DC 0.485; a stronger input lowers γ and so the gain.
  - Limits of the evidence: one seed, one order, a coarse grid. Lower orders are DC-normalized from α = 1, so the conflict probably carries over, but that is untested.
  - **Mapping probe (2026-12-18; RESULTS, same entry, "Mapping probe"):** at α = 1 the highest g₀·G_DC found with the activity rule met is 0.530 on seed 1, and 0.550 and 0.571 on seeds 2 and 3 at the same point (`spectral_radius` 1.0, `input_strength` 1.0, `bias` 0.08; 70.5–74.5% in band, every seed meeting the rule, γ agreement 84–85%). At α = 0.3 no grid point met the activity rule (best 55.2%), and the best points sit at the grid's low edge in `spectral_radius` and `bias`: DC normalization overshoots there, and the reachable gain at α = 0.3 is still unknown.
  - Consequence: a common target would have to be about 0.5 or lower if the activity rule stays, and whether even that is reachable at low orders needs a probe below the DC-normalized grid at α = 0.3.
  - **α = 0.3 follow-up (2026-12-18):** the activity rule is met only at the lowest `spectral_radius` tried (0.3 in α = 1 units), with g₀·G_DC 0.442, 0.444, 0.447 on seeds 1–3 (77–81% in band, every seed met). So **a common target with the activity rule met must be at most about 0.44**, unless α = 0.1 or 0.2 sets it lower (untested). DC normalization overshoots `spectral_radius` about threefold at α = 0.3, so the calibration driver must start from a probe (affects plan §5.2 step 1).
- **User's direction (2026-12-18):** "I think a solid choice is to have an activity rule we can justify by previous work and literature, i.e. citation, rather than an arbitrary choice". So the activity rule itself is open, not only the target; a literature basis is wanted first. Also asked whether never-firing neurons should count, if they are "silent by default".
- **Silent neurons are mostly made by the recurrence, not silent by default** (seed 1, α = 1, `input_strength` 0.6, from the probe's OP2 files): 2 silent neurons at `spectral_radius` 0.5 (bias 0.12), 17 at 1.0 and 58 at 1.5 (bias 0.10). The sets are nested: all 2 stay silent at 1.0, and all 17 at 1.5. At α = 0.3 the silent fraction rises from 1.5% to 21% as `spectral_radius` goes from 0.3 to 1.0. So leaving silent neurons out of the rule's denominator would let a higher gain pass by silencing neurons. A defensible alternative is to define "silent by default" as silent with the recurrence switched off (`spectral_radius` 0), exclude only those, and count the rest. Ties to TD1 (what "active" means).
- **Literature search for an activity rule (2026-12-18, user: "Yes, search Zotero first, then the web").** Only what was read in full text is listed; rates are converted to spikes per membrane time constant (× τ_m) and to our units (spikes per step, τ_m = 10 steps).
  - **Zotero library (full-text search of every attachment's text cache):** no rate band or active-fraction criterion found. Two related precedents:
    - Maass, Natschläger & Markram (2002), *Neural Computation* (liquid state machine): when comparing circuits with dynamic and static synapses, the static weights were chosen to have "achieved about the same level of firing activity as the circuit with dynamic synapses" (main text, just before the discussion of Fig. 5C; quoted from the Zotero text cache). This is a precedent for matching activity across the conditions being compared, which is what option (b) does. It gives no band.
    - Vincent-Lamarre et al. (2020), *Frontiers in Computational Neuroscience* 14:78, "Learning Long Temporal Sequences in Spiking Networks by Multiplexing Neural Oscillations": describes its spiking reservoir's regime as "an asynchronous regular network" and its oscillator networks' switch "from an asynchronous to a periodic synchronous regime", citing Brunel (2000). It characterizes the state by regime, not by a rate band.
  - **Brunel (2000), *J. Comput. Neurosci.* 8:183–208** (text-layer copy found on the web, read locally): names four states. "Asynchronous irregular (AI) states, with stationary global activity but strongly irregular individual firing at low rates when inhibition dominates excitation in an intermediate range of external frequencies" (p. 184). Irregularity is measured by the coefficient of variation of the interspike intervals: "In the whole low-activity region, the CV is close to or higher than one, indicating highly irregular individual cell activity" (p. 188). The paper determines analytically "the characteristics (firing rates, coefficient of variation of the neuronal interspike intervals) and the region of stability of the asynchronous stationary states" (p. 184), so the AI state is where its stationary, linear-stability analysis applies. Its AI example fires at 37.7 Hz in simulation (Table 1, p. 196) with τ = 20 ms: 0.75 spikes per τ_m, i.e. 0.075 per step in our units. Its slow synchronous irregular example fires at 5.5 Hz: 0.011 per step.
  - **Kumar, Schrader, Aertsen & Rotter (2008), *Neural Computation* 20:1–43** (author's PDF, read locally): §2.6 defines the descriptors. Irregularity is CV² of the ISIs ("CV² ISI = 1 indicates Poisson-type behavior"), averaged across neurons. Synchrony is the average pairwise correlation coefficient of spike counts in 2 ms bins, over 250 disjoint pairs, with the caveat that correlations "may strongly depend on the bin size". It gives **no numeric cutoffs** for calling a state AI. Its network was tuned "close to an AI state with firing rates around 7 spikes per second" (p. 15) with τ_rest = 15 ms: 0.105 per τ_m, i.e. about 0.01 per step.
  - **Not usable:** Srinivasan, Plenz & Girvan (2025, arXiv:2504.12480) define silent as mean firing variable below 0.05 and saturated above 0.95 (p. 6), but in a sigmoid rate model with r ∈ [0, 1], not spiking neurons. Ostojic (2014, *Nat. Neurosci.*) was seen only as an abstract; its claim of a second, strongly heterogeneous asynchronous state at strong coupling was challenged by a 2016 reanalysis. Neither is read.
  - **What this supports (Claude's reading):** the literature describes the operating regime by *irregularity* (CV of ISIs near 1), *asynchrony* (low mean pairwise spike-count correlation) and *stationarity*, and the linear and mean-field theory applies in that AI state. That is a citable basis for a regime-based activity rule, which also matches the theory document's assumption of "a stationary asynchronous state". No source read gives a firing-rate band or a fraction of neurons that must be active, and none gives numeric cutoffs for CV or correlation, so any thresholds would still be our choice (they could be justified by what the measurements need, e.g. enough spikes for γ). For scale: the plan's band, 0.02–0.15 per step, is 0.2–1.5 spikes per τ_m. Kumar's AI network (0.105 per τ_m) would fall below its lower edge, and Brunel's AI example (0.75 per τ_m) inside it.
- **Regime descriptors added to OP2 and the probe points rescored (2026-12-18; RESULTS "Firing-regime descriptors").** Mean CV of ISIs and mean pairwise spike-count correlation (bins 1, 2, 5, 10 steps) are now in every `mg_op2` JSON (`regime`). On the probe points: CV follows `input_strength` (0.47–0.59 at 0.3 up to 0.99–1.24 at 1.5–2.5, α = 1; 0.97–1.18 at α = 0.3); correlation rises with `input_strength` and bin width, partly because every neuron gets the same input signal, so a synchrony cutoff must separate input-locked correlation from network synchrony (not done); and the high-gain points are asynchronous but have the wide rate spread (16% silent, 32% above 0.15). So a regime rule alone would not have excluded them; it would need a rate or silent-fraction part as well. Cutoffs are still to be chosen.
- **Second reading round (2026-12-21, regime-rule session; user saved the papers in Zotero "Reservoir Computing → Actvity Levels", and pointed to the Maass papers in "RC Foundations").** All read in full from the Zotero PDFs (`mutool draw -F txt`). Page numbers are journal pages unless marked. No paper gives a firing-rate band, an active-neuron fraction, or a numeric CV or correlation cutoff for calling a state asynchronous irregular. What each adds:
  - **Renart et al. (2010), *Science* 327:587–590** (PMC author manuscript; "ms p." = its page numbers; the supplement is not in Zotero, so Figs. S5–S9 and the methods are unread).
    - Defines asynchrony by scaling, not by a cutoff: "r‾ decreases inversely proportional to N …, a signature of asynchronous networks (18). In an asynchronous state, the variance of the population-averaged instantaneous activity scales in the same way as if the neurons were completely independent – as 1/N" (ms p. 2).
    - **For time-varying input (our case: every neuron gets the same Mackey-Glass signal):** "Asynchronous activity is also possible under non-stationary conditions: numerical simulations with time-varying inputs display a similar correlation structure if r is computed with respect to the time-varying instantaneous average activity of each cell (Fig. S5)" (ms p. 3). This is a cited basis for open question 1 of the handoff: measure correlation in the residuals about each neuron's input-driven response. It needs that response estimated, e.g. over repeated presentations of the same input from different initial states.
    - Scale: spiking simulation, "in EE pairs r‾ < 0.001 for all count window sizes" (ms p. 3). In vivo, activated state: "r‾ median was 0.0053, [0.0024:0.0094] interquartile range"; synchronized state (Up–Down): 0.0953; Up states only: 0.0163 (ms p. 4). It "did not depend strongly on the time-scale at which correlations were measured" (ms p. 4). The null used is jittered spike trains (±500 ms in the simulation, ±200 ms in vivo; Figs. 3B, 4B captions, ms pp. 8–9).
    - Limits: large dense networks (binary N up to 8192) with strong coupling and fast inhibition, at 1 and 3.6 spikes/s (Fig. 3A caption, ms p. 8). The 1/N test can't be run at our fixed N = 400 without changing N.
  - **Rajan, Abbott & Sompolinsky (2010), *Phys. Rev. E* 82:011903.** A rate model (tanh-like, not spiking: "we have focused on firing-rate fluctuations using smooth rate-based dynamics, not spiking dynamics", p. 011903-4).
    - It avoids shared-input correlation by design: each neuron's input phase is random, so "the oscillatory input does not introduce global temporal phase coherence" (p. 011903-1). Our input is shared, so this design can't be borrowed.
    - Usable method: "we divide network responses into signal and noise components by separating the full response variance into two terms: σ²_osc and σ²_chaos" (p. 011903-3), i.e. the input-locked part and the internally generated part.
    - Finding: input suppresses internal fluctuations, and "Near the onset of chaos, complete noise suppression can be achieved with relatively low amplitude inputs" (p. 011903-4). This bears on why CV and correlation follow `input_strength`, but it gives no activity rule.
  - **Roxin, Brunel, Hansel, Mongillo & van Vreeswijk (2011), *J. Neurosci.* 31:16217–16226.** The best citable basis so far for the rate part of a rule.
    - "a broad, skewed distribution of firing rates is a generic, and robust, feature of spiking networks operating in the fluctuation-driven regimen" (p. 16217). The skew comes from the expansive f–I curve under noise; "only a linear f–I curve yields a Gaussian firing rate distribution" (p. 16218).
    - Reference values, from cortex: "the mean firing rate is 5 Hz, and the variance of the log of the firing rate is 1.04. These values are chosen because they correspond approximately to the experimental data of Hromádka et al. (2008)" (p. 16221).
    - Systematic deviations from lognormal: "fewer high-rate neurons and more low-rate neurons than predicted by a lognormal fit" (p. 16222). At higher mean rates the distribution "deviates more strongly from lognormal …, neurons firing at higher rates sample the f–I curve outside of the fluctuation-driven regimen" (p. 16222).
    - Irregularity in their conductance-based network: CV histograms "sharply peaked at approximately CV ≈ 1.1" (p. 16223).
    - **Silent neurons are treated separately:** in O'Connor et al. (2010), about 10% of the sample are "silent neurons," i.e., with an upper bound firing rate ≈0.0083 Hz. "Indeed, in our fit to the data from the study by O'Connor et al. (2010), we do not include the silent cells, which would here add a delta function component at zero rate" (p. 16224). This is a precedent for excluding silent cells from the rate-distribution part and counting them separately. It is not a precedent for ignoring them.
  - **Teka, Marinov & Santamaria (2014), *PLoS Comput. Biol.* 10:e1003526** (PDF page numbers). This is a single fractional LIF neuron with the L1 Caputo scheme, full memory and dt = 0.1 ms. The sweeps use the GL-discretized neuron, so it transfers qualitatively only.
    - Under constant input, for α < 0.2 the ISI histogram follows a power law, and "this variability arises from the intrinsic properties of the model since the input is constant" (p. 3). Fig. 1G shows the ISIs shrinking over time, so part of this variability is slow adaptation, i.e. a drifting rate. A local measure such as Shinomoto's LV discounts that; the CV does not (handoff, open question 2).
    - "as α decreases the threshold to generate spiking activity increases" (p. 3), and "if α is much closer to 0, the system takes a longer time to generate spikes or never fires spikes at all, depending on the magnitude of the stimulus" (p. 10). So expect more silent neurons at low α for the same drive. This is relevant to α = 0.1.
    - "the spike reliability increases as the fractional exponent α decreases (Fig. 6B)" (p. 7). Neurons sharing one input should then lock to it more at low α. A raw correlation cutoff would therefore penalize low orders for input-locking, not for network synchrony.
  - **Maass papers (RC Foundations).**
    - Maass, Natschläger & Markram (2002), *Neural Comput.* 14:2531–2560, Fig. 5C caption: static weights "uniformly rescaled so that the average liquid activity is approximately the same as for dynamic synapses" (p. 2545). This is the same matching precedent as above, now with its page. Fig. 6 caption: "Values of λ that are too large also decrease the performance because they support a chaotic response" (p. 2546). Appendix B: "threshold 15 mV …, constant nonspecific background current Ib = 13.5 nA, and input resistance 1 MΩ" (p. 2557). That is a steady state of 13.5 mV, below threshold, so these neurons do not fire without input or recurrent drive.
    - Maass & Markram (2004), *J. Comput. Syst. Sci.* 69:593–616: proposes keeping a circuit at the "edge of chaos", "where the circuit is sufficiently sensitive to reflect recent salient input differences in its current state, but is not yet chaotic" (p. 612). This is offered as a possible goal for plasticity; the paper gives no criterion.
    - Maass, Joshi & Sontag (2007), *PLoS Comput. Biol.* 3:e165, Methods (PDF p. 16): I&F background current "uniformly drawn from the interval [13.5 nA, 14.5 nA]" (13.5–14.5 mV against a 15 mV threshold), plus a noise current "drawn every 5 ms from a Gaussian distribution with mean 0" with an SD of 4–5 nA. So the mean drive is subthreshold and spiking is fluctuation-driven by design. No rate criterion is stated.
    - Legenstein & Maass (2007): no full copy (user, 2026-12-21). Maass 2007 cites it as ref. 62.
  - **First look at the saved probe points under Roxin's description (2026-12-21; 33 `*_op2r.json`, active neurons only; window 10,000 steps, so the lowest nonzero rate is 0.0001 = 1 spike).** Claude's check, not a rule.
    - The log rates are *left*-skewed (skewness −1.5 to −4.1), i.e. a long tail of near-silent neurons. That is a much stronger low-rate excess than Roxin's (p. 16222).
    - Variance of ln(rate): 0.65–1.5 at the points meeting the plan's rule; 3.3 and 4.2 at the two high-gain points (g₀·G_DC 0.75, 0.79); 1.8–2.8 at the other spread points.
    - Interquartile range of ln(rate), less sensitive to 1-spike neurons: 0.69–1.18 at the points meeting the plan's rule, 1.94–2.01 at the high-gain points. For comparison, a lognormal with Roxin's variance of 1.04 has an interquartile range of 1.38.
    - So a spread criterion anchored on Roxin's cortical reference would separate these points much as the band does. Whether a reservoir should be held to a cortical reference is a judgment for the user.
- **Third reading round (2026-12-21, same session; the user renamed the subcollection "Actvity Levels and Criticality" and added three papers).** All read in full from the Zotero PDFs; page numbers are PDF pages. None gives an activity band, an active fraction or a regime cutoff usable for a spiking reservoir. What each adds:
  - **Freddi, Cicala, Marzetti & Basti (2025), *Sci. Rep.* 15:34709.** A mean-field estimate of the critical mean synaptic weight for a LIF reservoir.
    - Their critical point separates "sparse activity" (80% of the critical weight) from "highly deterministic oscillatory behavior" (110%) (Fig. 1 caption, p. 3). They locate it by a jump in spike count and a peak in Lempel–Ziv–Welch complexity, not by a rate band.
    - Their self-organizing example targets "a heuristic state in which half of the neurons are firing" within each refractory period (p. 7). They call it heuristic, and it describes a near-saturated, oscillation-prone network, unlike our fluctuation-driven one.
    - Limits: there is no E/I split (Gaussian weights with positive mean, SD = mean/10; p. 7), the external input arrives as random kicks to one neuron at a time rather than as a shared signal, and their "leak" is tiny (10⁻⁴). So their mean-field critical weight doesn't map onto our `spectral_radius`. They note "a debate over the universal optimality of this regime" (p. 2) and say the results hold "in networks with as few as 100 neurons" (p. 5).
  - **Wang & Wang (2026), *Commun. Theor. Phys.* 78:085602.** A tanh echo state network, not a spiking one, run closed-loop on Rössler and Lorenz.
    - After successful training, clusters of nodes with pairwise correlation above 0.95 (or 0.98) have power-law size distributions; a poorly trained network does not (PDF pp. 4–5, 9).
    - They call this "critical-like" because "other criticality signatures remain unconfirmed". On whether it "maps onto a specific region within the hyperparameter space" they say it "remains inconclusive" (PDF p. 10).
    - It is a diagnostic after training that needs ensembles of 500 reservoirs. It is not a setting to calibrate to.
  - **Cucchi et al. (2022), *Neuromorph. Comput. Eng.* 2:032002** (tutorial; read §§1–5, focused on §§2.4 and 3.5).
    - On the edge of chaos: "It is often claimed that a reservoir generally performs best at this 'edge of chaos'. This is not generally correct—it depends on the task. For some tasks, a reservoir far on the stable side performs better than one close to this edge [80]" (PDF p. 22). Ref. [80] is Cramer et al. 2020, *Nat. Commun.*, on criticality in spiking neuromorphic networks: not in Zotero, and a candidate to read.
    - On driven reservoirs: "A reservoir that is chaotic in the absence of a driving input signal may perform better than a non-chaotic reservoir when driven by a sufficiently strong input signal … These signals then suppress the chaoticity" (PDF p. 22). This is the same point as Rajan 2010.
    - For saturation, it advises looking at the elements' responses to differently scaled inputs (PDF p. 21). The spectral-radius starting range "between 1.2 and 1.5" (PDF p. 23) is for tanh echo state networks.
    - No rate band or activity rule for spiking reservoirs.
  - **Cramer, Stöckel, Kreft, Wibral, Schemmel, Meier & Priesemann (2020), *Nat. Commun.* 11:2853** (added by the user after this round; read in full; PDF pages; the supplement is not in Zotero, so Supplementary Figs. 1–6 are unread).
    - **Setup:** a spiking LIF reservoir on the BrainScaleS 2 neuromorphic prototype, N = 32 neurons, 20% inhibitory synapses. Homeostatic plasticity holds "stable network activity of about 20 Hz per neuron" (p. 2). The control knob is the input strength K_ext (the number of each neuron's synapses given to the input); the weights then self-organize, and are frozen for testing.
    - **Input strength sets the regime:** K_ext "shapes the collective dynamics of the network from synchronized for low K_ext to more asynchronous irregular for high K_ext" (p. 3). Low input gives "irregular bursts, resembling a critical state"; high input makes firing "more irregular and asynchronous" (Fig. 1 caption, p. 3). The estimated branching ratio m "is always in the subcritical regime, but tends toward unity for low K_ext" (p. 4). So their asynchronous irregular state is the subcritical side. The same picture appears in our probes: CV rises with `input_strength`, and the gain cap appears under the activity rule.
    - **Task results:** "For every single task complexity, a different distance to criticality is optimal" (p. 4). "simple sum tasks (n = 5) are optimally solved away from criticality, whereas complex sum tasks (n = 25) profit from the long timescales arising at criticality" (p. 4). NARMA's peak "moves toward criticality with higher task complexity" (Fig. 5 caption, p. 5). Their conclusion: "biological neural networks operate not necessarily at criticality, but in the dynamically rich vicinity of a critical point" (p. 8).
    - **Silent by default, by design:** common parameters were set so that "all parts are sensible to input but silent in the absence of input" (Methods, p. 8). This is the third precedent, after Maass 2002 and 2007, for reservoir neurons that don't fire without drive.
    - **A distance-to-criticality measure for spiking networks:** branching ratio m from an AR(1) fit of population activity, ⟨a(t+1)|a(t)⟩ = m·a(t) + h, where "m is equal to the linear regression between a(t) and a(t + 1)" (bin = refractory period; Eq. 17, p. 9), checked against the autocorrelation time τ = −δt/ln m (p. 4, Fig. 4c). Claude's reading: this is a population-level counterpart of our linearized loop gain g₀·G_DC, and could cross-check it on the saved runs. That is not yet done, and our shared time-varying input would enter h and need care.
    - **Limits:** N = 32 with plasticity-shaped weights; τ_mem ≈ 1.6 ms against τ_ref ≈ 4.9 ms (Table 1, p. 7); tasks on binary Poisson input. Their rates don't convert meaningfully into ours. It gives no activity band.
  - **What this round changes (Claude's reading):** nothing in the conclusion above. The "criticality" literature here does not supply an activity rule, and Cucchi (citing Cramer 2020) cautions against assuming the edge of chaos is best. That is relevant to D1a: it argues against picking a gain target on the grounds that closer to instability is better, without task evidence. Cramer 2020 is that evidence for a spiking reservoir: the best distance to criticality depends on the task (memory length, nonlinearity), so a common target must be chosen for the thesis's tasks, not from a general principle. It also suggests the asynchronous irregular regime and near-critical operation pull in opposite directions, which would explain why the activity rule caps the reachable gain.
- **Fourth reading round (2026-12-22; two fractional-order papers with α sweeps, Zotero storage `7RPR4EJF` and `ZERE7MFZ`, read in full; journal page numbers).** Neither gives a calibration procedure or a regime rule.
  - **Olivares & Santamaria (2026), *Neurocomputing* 704:134878.** A feedforward (non-recurrent) fLIF network for the cart-pole problem with position and angle only. It uses GL with the memory truncated at n = 120 steps of 1 ms. It is trained by an evolutionary algorithm.
    - **The operating point is set by training, per α:** the weights and the single bias are evolved, and "Differences between ranges for fractional and non-fractional networks were chosen to improve EA success" (p. 3; Table 1: bias seeds [9, 16] vs [10, 12], allowed [0, 35] vs [8, 22]). τ is 3.5 ms for α < 1 and 10 ms for α = 1 (p. 2). The α = 1 network needs 12 hidden neurons against 6 (p. 3). So each order is compared at its own best-trained configuration, close to this plan's option (c). There is no recurrence, so there is no distance to instability to match.
    - Claude's arithmetic from their Eq. (5): the DC gain per unit input is 1/(1 + τ ε_L). With L = 120 that is 1.00 at α = 1, 0.85 at α = 0.5 and 0.46 at α = 0.2. The trained bias and weights absorb that difference.
    - **Regime is described after training, not imposed:** hidden-layer rates of 0.2–1.14 spikes per cart-pole step at α = 1, with a wider spread at α < 1 (Fig. 7C, p. 7). The criticality claim rests on per-neuron avalanches, defined as one cell's activity bounded by silent periods longer than its mean (p. 6), with power-law fits judged by R² (Fig. 7B).
    - Useful in its own right: Caputo-based truncated LIF models "can produce non-realistic spontaneous spiking due to truncation errors", so they use GL for truncated memory (p. 2, citing AbdelAty et al. 2022). This supports the plan's GL choice.
  - **Mastin, Anderson, McNeal, Tubbin & Teuscher (2026), *npj Unconv. Comput.* 3:24** (PSU ECE). GL-FLIF reservoirs (N = 400 for FSDD and 350 for the diabetes data), α = 0.1–1.0. MC, AIS and information transfer are reported against α.
    - **Names the confound D1 addresses:** "lower values of α require stronger input to elicit a spike, effectively raising the rheobase. Accordingly, to compare across different α values, one must account for this difference in excitability, either by adjusting bias currents or scaling input gain. Without such normalization, reservoirs at lower α may appear artificially quiescent as they are under-driven relative to higher-α systems" (pp. 2–3). Again for analog hardware: "bias and gain normalization across α values are often required to maintain consistent firing thresholds" (p. 8).
    - **Does not report what normalization the sweeps used.** The Methods (pp. 11–12) give N, the readout, the α grid and the trials, but not τ_m, V_th, the bias, the input scaling, the spectral radius or connectivity. The diabetes ESN baseline has "identical size and spectral parameters" (p. 12). Code is "available from the corresponding author upon reasonable request" (p. 12).
    - Claude's arithmetic: with their FSDD Δt = 0.1 and L ≈ 100 (p. 5), their Eq. (15) gives a DC gain of (1/τ_m + ε_L/Δt^α)⁻¹. The ratio ε_L/Δt^α is 0.385 at α = 0.3 and 0.18 at α = 0.5, against 0 at α = 1. So unless it was normalized away, the drive and loop gain fall several-fold toward low α at any τ_m above a few steps. Their reading that at high α "the dynamics become dominated by the recurrent structure" (p. 4) fits that operating-point effect as well as a kernel effect. The paper doesn't give enough to tell them apart.
    - **Closest published precedent for H1:** progressive random node removal on the cart-pole task, in 10% steps, 25 agents (p. 12). "most FOSNN models were less robust than the MLP"; α = 0.8 had the smallest initial loss (p. 10). The Fig. 17 caption says the FOSNN's "reliance on temporal correlations makes it more susceptible to network damage". The comparison is with an MLP, not with the α = 1 SNN, and no fault-tolerance-against-α curve is shown.
    - Also relevant: FSDD accuracy against L at α = 0.5 saturates near L ≈ 150 (p. 5; D2). α drift of ±10% costs < 2 points (p. 5).
  - **What this round changes (Claude's reading):** it confirms that the field's α sweeps don't control the operating point, or don't report how. So D1 and a stated activity rule go beyond the published practice rather than against it, and Mastin et al. pp. 2–3 is a citable statement, from fractional-reservoir work itself, that normalization is necessary. No published rule exists to copy, so the rule must rest on the plan's own needs: the linearization behind H2 and H3, and matched g₀·G_DC behind H1.
- **Candidate rules drafted and scored (2026-12-21; RESULTS "Candidate activity rules scored on the probe points"; `analysis/score_activity_rules.py`).** Draft only; none chosen.
  - **The rules:**
    - A: the plan's band with re-justified edges. The 70% has no basis.
    - B: Roxin's rate distribution. Silent ≤ 10%, interquartile range of ln(rate) ≤ 1.376, and stationarity.
    - C: measurement. g₀·G_DC moves ≤ 5% across γ estimation choices, plus silent ≤ 10% and stationarity.
  - **Highest g₀·G_DC per seed:**
    - At α = 1: A and B give 0.530, 0.554 and 0.571; C gives 0.588, 0.550 and 0.571.
    - At α = 0.3: 0.442, 0.444 and 0.447 under all three. That is only because α = 0.3 has OP2 data just at the six points that already met the plan's rule.
  - **Parts not yet measurable:** irregularity (LV, per-neuron) and asynchrony (Renart's residual correlation) need code changes and reruns, and the silent-by-default test needs `spectral_radius` = 0 runs.
  - **Two new measured facts that support the plan's band edges:**
    - Below 0.02 spikes per step, γ agreement drops to 55% or less.
    - Above about 0.10, almost every neuron is mean-driven (V̄ ≥ V_th), which is outside the fluctuation-driven regime.
- **Candidate D added (2026-12-22, user's suggestion; plan §5.2).** Find the α = 1 Mackey-Glass optimum by fault-free validation error, then match every α to its activity statistics and its g₀·G_DC, within the reference's own seed-to-seed spread. This also settles D1a.
  - The saved probes' best α = 1 NRMSE is 0.214, at the grid's edge (`spectral_radius` 1.5, `input_strength` 2.5, `bias` 0.11; horizon 6, λ = 0.01), so the optimum has not been found yet.
  - Prerequisites: D4, TD5, TD6, a wider search, and a feasibility check at low α.
  - Claude's ranking in the plan, as a proposal: D, then B, then C, then A, with B as the fallback and B's and C's measures reported for every calibrated point.
- **Options** (Claude's reading; none chosen):
  - **Lower the common target** to one reachable with the activity rule at every α, e.g. 0.5. Keeps the plan's structure. RB3's 0.6 and 0.95 would need restating (0.95 is far out of reach under the activity rule). The thesis would then test fault tolerance further from instability.
  - **Keep 0.8 and loosen the activity rule** (a lower fraction, a wider band, or "active" in place of "in band"). At 0.8 even a 0.01–0.3 band holds only 58%, so this would mean dropping the band and accepting a reservoir with many silent and saturated neurons, which also weakens the linearization behind H2.
  - **Map the reachable range first:** a finer probe at α = 1 and at one low order (e.g. 0.3) to find the highest g₀·G_DC that meets the activity rule, then set the target from it. About 30–60 CPU-minutes. Claude's recommendation, since it settles the target with evidence and costs little.
  - **Change something the plan fixes** (connectivity, E/I split, N). Not recommended: it changes the architecture shared with the hardware track.
- **Resolving it means:** a target and an activity rule stated in plan §5.2 (and §9, D1a), and RB3's variants restated. **Done 2026-12-22** by method D: plan §5.2 and §9 (D1a, D1d) and RB3 were rewritten. What remains is D1d's proposed values (TD21) and the implementation (calibration handoff).
- **Related:** TD9 (the γ rule changes g₀ by up to 15% if flagged neurons are zeroed); D1a.
- **Draft: an Optuna search for Stage 1 and Stage 5, run on ORCA (Claude, 2026-12-22, at the user's request: "draft the Optuna change for Stage 1 and Stage 5 … under the assumption we will run it on Orca"). APPLIED to the plan 2026-12-22 (user: "Apply the Optuna draft to the plan with the laptop probe's starting point"), items (1)–(8). The enqueued probe point is kept, and the plan records that it was chosen by test error. Two small additions: the code table says `op1_calibrate.py` runs Stage 1 through `op1_search.py`, and Stage 0 lists Stage 1's search seeds (10001–10003) apart from Stage 3's (10001). Item (9) is in the calibration handoff. Kept below as drafted.** Stage 3's matching by local linear model is unchanged.
  - **What it does to the platform (read first).** Plan §5.7's platform rule puts every run of one phase on one platform and build. Stage 1 fixes the reference, Stage 2 measures the targets on it, and Stage 3 matches to them, so OP1 is one phase. If Stage 1 runs on ORCA, Stages 2–5 must too. This reverses Claude's earlier recommendation of the laptop for OP1 (TD12), and it makes the ORCA prerequisites part of gate G0: OpenBLAS/LAPACKE available, SPIRES and the harness built there, and H1 passing there. The saved laptop probes remain guidance only; they are not mixed into OP1's results.
  - **Why synchronous batches.** Optuna's samplers take a seed. If the driver asks for a whole batch of trials, waits for all of them, and reports the results back in trial order before asking for the next batch, the sequence of trials depends only on the seed and on the objective values. Those are bitwise reproducible on one machine and build (H1). So the search itself replays exactly, which answers the reproducibility concern raised earlier, provided the known-answer test below confirms it.

  **(1) Plan §5.2, "Implementing method D", first rule:** replace "about 6 jobs in parallel. OP1 runs on the laptop: its product is parameter values (TD12). The 50-seed OP2 runs for PR1 run on the MS1 platform." with:

  > Each job uses one full ORCA node (64 cores) and runs up to 60 single-threaded runs at a time. **All of OP1, Stages 1–5, runs on ORCA** with one SPIRES build (platform rule, §5.7): Stage 1 fixes the reference that Stages 2–4 measure and match. Before Stage 1: OpenBLAS and LAPACKE available, SPIRES and the harness built there, and H1 passing there (`run_h1.sh` on one full node). The 50-seed OP2 runs for PR1 run on the MS1 platform. The user submits every Slurm job.

  **(2) "Code" table, a new row:**

  > | `analysis/op1_search.py` (new) | Stages 1 and 5: the Optuna search (below). Optuna and its version are checked on ORCA and recorded in every output |

  **(3) "Known-answer tests", new bullets:**

  > - the search on a synthetic objective with a known minimum (a quadratic in the log-scaled knobs, inside the ranges): it finds it within a stated tolerance;
  > - two searches with the same sampler seed on the synthetic objective ask for identical parameters, trial for trial (the synchronous-batch replay);
  > - the pooled objective equals `mg_pick_lambda.py`'s pooling on synthetic JSONs;
  > - a run that crashes or returns a non-finite NRMSE is retried once and then recorded as a failed trial, not as a value.

  **(4) Stage 1, replacing steps 1–3** (steps 4–5 become the new steps 3–4, rewritten below):

  > **Stage 1. Find the α = 1 reference** (Mackey-Glass, ORCA, one node).
  > 1. **Search (Optuna).** Each trial is one knob setting, run with `mg_run`, `lambda = auto` and `fault_fracs = 0` on seeds 10001–10003. Objective: the pooled validation error, i.e. the square root of the mean over the three seeds of the squared validation NRMSE, at the λ that minimizes that mean (as `mg_pick_lambda.py` pools).
  >    - **Ranges**, in α = 1 units (the units of `analysis/op1_probe.py`; at α = 1 they are the config values): `spectral_radius` log-uniform on [0.1, 5]; `input_strength` log-uniform on [0.1, 12]; `bias` uniform on [−0.15, 0.30]. These contain the whole coarse grid this step replaces and the saved probes' best point.
  >    - **Sampler:** TPE (tree-structured Parzen estimator), multivariate, with the "constant liar" setting for parallel batches, the first 40 trials random, and sampler seed 20261222 (proposed).
  >    - **Budget:** 240 trials in 12 synchronous batches of 20, i.e. 60 runs per batch. The first batch also evaluates the saved probes' best point (`spectral_radius` 1.5, `input_strength` 2.5, `bias` 0.11) as an enqueued trial. Its laptop value is not used. (That point was found by *test* NRMSE on seed 1, a sweep seed. It is scored here only on validation error over the calibration seeds, as one of 240 trials, but dropping it is the cleaner choice; the user decides.)
  >    - **Storage:** Optuna's journal file, so an interrupted job resumes. Every trial's parameters, per-seed validation NRMSE and run JSONs are kept.
  >    - **Cost:** 720 `mg_run` runs, about 4 CPU-hours at the laptop's speed (about 20 s per run with the 20 000-step training window). Wall time is about 12 batch durations, well within the `short` partition (4 h); quote the measured ORCA times before submitting.
  > 2. **Edges (F1).** If the best trial lies within 5% of a range's width of either end (in log terms for log-scaled knobs), stop and report (F1).
  > 3. **Map the minimum.** Run a 3 × 3 × 3 grid centred on the best trial, on seeds 10001–10003: `spectral_radius` and `input_strength` × {1/1.2, 1, 1.2}, `bias` ± 0.02. That is 81 runs, one batch. Report how flat the objective is there (F2).
  > 4. **Tie-break (F2).** Candidates: every evaluated point, search trials and grid together, within 5% of the best pooled objective, the 10 best at most.
  >    - Run `mg_op2` on seed 10001 for each, in one batch.
  >    - Drop any point that fails OP3, then choose the lowest G (reasons as before: Cucchi et al. 2022, PDF p. 22; Cramer et al. 2020, p. 4).
  >    - If every candidate fails OP3, stop and report. If the candidates lie in separate regions of the knob space, say so in the report.

  **(5) Stage 5, replacing its text:**

  > **Stage 5 (should). OP1c, each order's own optimum, reported only.** At each α < 1, run Stage 1's steps 1–3 with the same ranges in α = 1 units: each knob is multiplied by $G_{\mathrm{DC}}(1)/G_{\mathrm{DC}}(\alpha)$, as in `analysis/op1_probe.py`. Use sampler seed 20261222 + 10k for α = k/10 (so α = 0.3 uses 20261252), and do not enqueue a starting point. An order whose best trial is at a range edge is reported as such, without extension, unless the user asks. Report each order's own best validation NRMSE next to its matched one. This shows how much the matched point costs the fractional orders (the first risk above). The configurations found here are never used in the sweeps. Cost: about 4 CPU-hours per order, about 36 in all. Run it as a Slurm job array, one node per order, within the user's per-user limits.

  **(6) Fallbacks, rows F1 and F2, replacing them:**

  > | F1 | The best Stage 1 trial is within 5% of a range's end | Stop and report the trend toward that end. Widen that range only with the user's approval: a new search whose ranges are widened, with the earlier trials added to it, and the same budget for the new region |
  > | F2 | The objective is flat near its minimum | Stage 1, steps 3–4 |

  **(7) Stage 0, "Proposed", a new item; and the run-time note before Stage 1:**
  - Stage 0 adds: "the Stage 1 search settings: ranges, sampler and seed, budget of 240 trials in batches of 20, the 5% edge rule, and the local grid (D1d)", and moves "OP1 on ORCA, with H1 passing there" into the prerequisites.
  - The note "Run times quoted in Stages 1–5 were measured …" gains: "ORCA times are unmeasured. H1 on ORCA gives the per-run time at full load; quote stage costs from it."

  **(8) §9, D1d row:** add "Stage 1 and 5 search: Optuna TPE, ranges as in Section 5.2, 240 trials in batches of 20, sampler seed 20261222, edge rule 5%".

  **(9) For the calibration handoff, once approved:**
  - Check on ORCA that Optuna and numpy import in the Python that the driver will use, and record both versions. The user believes Optuna is installed there; this has not been verified.
  - Claude or the calibration agent writes the Slurm scripts: one node per job (`--nodes=1 --ntasks=1 --cpus-per-task=64`), `OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`. The user submits them.
  - Results are small (JSONs), so they can live under the user's ORCA home. Copy them back to `results/op1/mackey_glass/` with their provenance.
  - Every number in this draft (ranges, 40 random trials, 240 trials, batches of 20, the seed, ×1.2 and ± 0.02, 5%) is Claude's proposal.

### TD21. Calibration details the plan leaves open

- **Status:** proposed, awaiting the user's confirmation (added 2026-12-18 at the user's request; updated 2026-12-22). **Owner:** user. **Resolve by:** OP1, at gate G0; the calibration driver needs all three.
- **Stage 1 search settings (G0, 2026-12-28).** The user: "It is late, I can run the job over night on orca, so extending the search space is open", then "Let's continue with stage 1 and get that running tonight. We will revisit the remaining G0 items tomorrow." So G0 is split: Stage 1's settings tonight, the rest on 2026-12-29. Stage 1 depends only on its own settings, the seeds and the lengths (all settled); its tie-break (step 4) is a cheap last step that the driver redoes from saved runs if it changes.
  - **APPLIED to the plan 2026-12-28** (user: "Approve the draft; apply it and run the laptop tests. Include in documentation the justification for not widening the search space due to activity levels saturating"). Also applied: the "why not wider still" justification, added to the plan's "Ranges" bullet (the probes' in-band fraction falling to 0.24–0.27 at `spectral_radius` 2.0, and the mean-driven regime above threshold; measured only up to `spectral_radius` 2.0, `input_strength` 2.5, `bias` 0.20, extrapolated beyond, as the plan says), and the G0 list's budget line made consistent. Code: `op1_lib.RANGES`, `N_BATCHES` 48, `N_STARTUP` 100, which the driver now takes as its defaults. Laptop: `test_op1.py` 56 of 56, `test_op1_driver.py` 12 of 12. **Not changed, for the user:** Stage 5 runs "Stage 1's steps 1–3", so it inherits the 960 trials; its quoted cost (about 7 CPU-hours per order, about 60 in all) becomes about 25 per order, about 225 in all, if Stage 5 keeps the same budget.
  - **Stage 1 ran 2026-12-28 and stopped at F1 (RESULTS, "OP1 Stage 1 ... stopped at F1").** Best trial at `input_strength` 19.83 of 20 (position 0.999), pooled validation NRMSE 0.0923; the error falls steadily with `input_strength` to the range end; the best trials fire at 0.32–0.34 spikes per step. **On hold since later on 2026-12-28, pending TD22** (which task comes first): if NARMA-n replaces Mackey-Glass, this F1 needs no decision. **Hold lifted 2026-12-29:** NARMA-n was dropped and Mackey-Glass stays (TD22), so this F1 needs a decision. **Open, for the user (F1):** what to do with an error optimum on the edge in a high-rate, input-driven regime; for example, widen `input_strength` again, or keep the range and accept the edge, or constrain Stage 1 by activity (a change to method D). **Also to correct:** the plan's "why not wider still" sentence says trials beyond the old ends are wasted; the run shows they hold the lowest error (high rates, as predicted, but Stage 1 doesn't judge activity). Claude to draft the correction once the F1 decision is made, since that decision changes what the sentence should say. **Corrected 2026-12-29 (D7, user-approved), worded not to depend on F1:** the ranges are now described as a budget limit, with an edge handled by F1. Revisit it once F1 is decided. **F1 decided 2026-12-29 (user: "Widen input_strength once, draft the ORCA job."):** one widening of `input_strength` from [0.05, 20] to [0.05, 40] (log), the plan's F1 procedure: a new search in its own folder (`results/op1/mackey_glass_w1/` on ORCA) started from all 960 earlier trials, 240 new trials (12 batches of 20, sampler seed 20261229 + batch, no enqueued point), same seeds and settings; then Stage 1's local grid and tie-break if the best trial is inside the new range. If it is at the new edge again, it stops at F1 and comes back to the user (agreed: once). Code added for it (Claude, 2026-12-29): `op1_calibrate.py stage1 --range KNOB=LO,HI --import-trials SUMMARY`, `op1_search.import_trials`, `OP1_RES` in `orca/op1_stage.sbatch`; checks added to `tests/analysis/test_op1_driver.py` (need Optuna: ORCA). **Ran 2026-12-29** (tests 380844 all pass; search 380845; RESULTS "OP1 Stage 1, widened once"): **stopped at F1 again**, best pooled validation NRMSE 0.0819 at `input_strength` 38.93 of 40 (was 0.0923 at 19.83), the error still falling 2–4% per band, `spectral_radius` and `bias` now at 0.92 and 0.91 of their ranges, rates 0.35–0.37. **Open, for the user (F1, second time):** accept the edge at 40, or widen a second time (the viability study's V5 rule allowed at most two; the user said "once"). **Exploration 2026-12-29 (job 380888, user's curiosity, not calibration; RESULTS "exploratory wide search"):** ranges up to `input_strength` 320, `spectral_radius` 32, `bias` 1.0; the error levels off (best per `input_strength` band 0.0760 at 40–80, 0.0749 at 80–160, 0.0746 at 160–320), the rate stays at 0.35–0.40, and the reading (unchecked) is that very strong drive may swamp the neurons' own memory. Bears on the F1 choice and on where a reference should sit. **Memory check 2026-12-30 (ORCA job 382472, exploration, α = 1, validation only; RESULTS "Memory check at α = 1"):** the reading is not supported for the readout. A readout on the memoryless twin is 1.85–2.19 times worse than on the real potential at `input_strength` 20, 40, 118 and 317, on every seed, with no trend toward 1; the carried share is 0.84–0.86 there. But spike times are almost all set by the present drive (the twin fires 97.5–100% of the real spikes). **New, for the user: Stage 1's objective takes λ at the top of its grid (10²) at all five trials checked.** A wider grid might lower the errors and could change the ranking of trials. Plan F5 covers a λ at the grid edge only from Stage 2 on. Bears on F1 as well; not decided. **Read-only count, 2026-12-30 (RESULTS "Stage 1's λ"):**
  - 2 857 of 3 000 trials (95.2%) and 14 of the best 15 pick λ = 10².
  - Their validation curves are flat over the whole grid (for example 0.0764 at every λ from 10⁻¹⁴ to 10² at P320), so λ ≤ 10² hardly regularizes these unnormalized features. Stage 1's objective is in effect the unregularized error.
  - Whether a λ large enough to act would lower the errors or reorder the trials is unknown. Settling it needs a grid that reaches higher, which is a small change to `mg_run`'s fixed grid plus new runs.
  - The user's reading (2026-12-30), "it could affect the stage 1 results, which in turn affect stage 2", stands: F5 at Stage 2 would fix λ only for the reference already chosen.
  - **Draft for plan §5.2, Stage 1 (Claude, 2026-12-28), as approved.** Claude's suggestion: four times the trials in modestly wider ranges. The new range ends are a judgment, not derived: each log range roughly ×0.5 below and ×1.6 above; `bias` (threshold units) from −0.30 to 0.50, half the threshold.
    - In "Ranges", replace "`spectral_radius` log-uniform on [0.1, 5]; `input_strength` log-uniform on [0.1, 12]; `bias` uniform on [−0.15, 0.30]." with:
      > `spectral_radius` log-uniform on [0.05, 8]; `input_strength` log-uniform on [0.05, 20]; `bias` uniform on [−0.30, 0.50] (widened at gate G0, 2026-12-28, from [0.1, 5], [0.1, 12] and [−0.15, 0.30], because an overnight job allows it).
    - In "Sampler", replace "the first 40 trials random" with "the first 100 trials random", and the batch index range "(0–11)" with "(0–47)".
    - In "Budget", replace "240 trials in 12 synchronous batches of 20, i.e. 60 runs per batch." with "960 trials in 48 synchronous batches of 20, i.e. 60 runs per batch (240 in 12 batches before gate G0, 2026-12-28)."
    - In "Cost", replace "720 `mg_run` runs, about 6 CPU-hours; with the local grid (81 runs) and the tie-break (at most 10 `mg_op2`), about 7 CPU-hours. Wall time is about 10 minutes on one node: 12 batches of 31–36 s" with "2 880 `mg_run` runs, about 24 CPU-hours; with the local grid (81 runs) and the tie-break (at most 10 `mg_op2`), about 25 CPU-hours. Wall time is about 30 minutes on one node: 48 batches of 31–36 s".
    - In §9, D1d: "240 trials in batches of 20" becomes "960 trials in batches of 20, 100 random first; ranges widened at G0".
- **Seeds, (b): kept as proposed at gate G0 (2026-12-28)** (user: "Keep the plan's seeds"): calibration seeds 10001–10010, Stage 1 search seeds 10001–10003, Stage 3 search seed 10001. The search seeds being a subset of the band seeds was raised and accepted.
- **Where it stands (2026-12-22):** method D (plan §5.2, D1d in §9) proposes (a) per-seed judging, with every miss listed; (b) seeds 10001–10010, search seed 10001; (c) a cap of 8 rounds, bracket shifts included, then fallbacks F3a/F3b. These follow Claude's recommendations below, except that the cap is 8, not 5. The plan's proposals stand unless the user changes them at G0. Also in D1d and still open: the 3σ tolerance and its floors (5% for G, 2% for the mean rate, 0.005 for the silent fraction), the tie-break (lowest G within 5% of the best validation error), and which verdict of the mean-level switch counts (below). The "Context" quote below is the plan's text before method D.
- **Context:** plan §5.2: "3. Adjust b and `input_strength` for activity, and `spectral_radius` for g G_DC. Repeat from step 2 until both are on target (expected 1–3 rounds). 4. Check on 10 seeds: the median g G_DC must be within 5% of target, and the activity in band." §5.5 does not say which seeds calibrate.
- **The choices:**

| Detail | Options | Claude's recommendation |
|---|---|---|
| (a) Activity in the 10-seed check | every seed ≥ 70% in band; or the median seed | every seed, with every miss listed (matches judging per seed). Cost: one unusual seed can fail an order's calibration |
| (b) Calibration seeds | 1–10 (also used by the main sweep); or seeds outside the sweep's range, e.g. 10001–10010 | outside the sweep's range: the operating point is then not chosen on data it is later judged on. Costs nothing. The same seeds would then also be the ones `mg_pick_lambda.py` pools for λ (TD6), so λ too is chosen off the sweep's seeds |
| (c) An order that doesn't converge | at most a fixed number of rounds (proposed 5), then reported as failing calibration and not tuned further by hand; or keep adjusting until it meets the targets | the fixed cap: an order that fails is a result, and hand-tuning one order would break "the same procedure for every α" |

- **Resolving it means:** the three choices written into plan §5.2 (Claude drafts, user approves) and implemented in the calibration driver.
- **Mean-level condition (added 2026-12-22, calibration handoff review point R2).** Method D's bands constrain each seed but not the order's 10-seed mean. **Decided (user, 2026-12-22): "Add the mean-level condition as a switch".** Still open: which setting is the pass criterion. Until then the plan as written (per-seed only) stands, and both verdicts are reported.
  - **Draft for plan §5.2, "Method D", item 3,** a new bullet after "Why 3σ". **Applied to the plan 2026-12-22** (user: "Yes, apply the mean-level draft"):

    > - **Mean-level condition (a switch).** The per-seed bands do not stop an order's 10-seed mean from sitting well off $\mu_k$: at α = 1 the loop-gain band may be about ±11% (saved probes, 3 seeds). With the switch on, an order must also have each statistic's 10-seed mean within that statistic's floor of $\mu_k$ (5% of $\mu_G$, 2% of $\mu_{\bar r}$, 0.005 for *s*), and Stage 3 aims at that too. Both verdicts, with and without the condition, are reported for every order, and the setting used is recorded in each configuration's header. Which verdict is the pass criterion: **open**, to be fixed before Stage 3 is judged (decision D1d).
- **Implementation choices the plan leaves open (calibration session, 2026-12-27; in `analysis/op1_lib.py`, `op1_calibrate.py`, `op1_search.py`, `tasks/mackey_glass/mg_wo1.c`).** Claude's choices, made to write the driver. Every one is an option or a documented constant, and none changes a plan number. For the user's review at G0; the ones marked **(ask)** change what the driver finds, not only how it reports.
  1. **(ask) Stage 3's start point.** "The previous order's matched knobs" is taken as the same config values, not rescaled by G_DC(previous α)/G_DC(α). Option `--start-scale dc` rescales. The rescale between neighbouring orders is 1.00 at α = 0.9 and 1.81 between 0.2 and 0.1 (§5.1 table), so the choice matters at low orders. The plan's warning is against DC normalization from α = 1 (threefold overshoot at α = 0.3); it says nothing about neighbours.
  2. **(ask) F3a's budget.** When an order fails, F3a (match the mean rate and G only) runs automatically, from the last point of the failed attempt, with its own 8-round cap and 2 retargets. The plan doesn't say whether F3a gets a fresh cap.
  3. **Rounds.** The first bracket is round 1; each bracket shift and each refinement batch is one more round. Retargets are counted separately (at most 2).
  4. **Refinement.** The local linear model is fitted on the 10 evaluated points nearest the best (distance in bracket steps). The 6 candidates lie at 1, 0.5, 1.5, 0.75, 1.25 and 0.25 times the model's step. The step is clipped to 2 bracket steps per knob, as a safeguard against an ill-conditioned fit (the silent fraction moves in steps of 1/400).
  5. **Which runs give which statistic.** Targets: mean rate and silent fraction from `mg_run` and G from `mg_op2`, as the plan says (Stage 2). Matching in Stage 3 uses `mg_op2` alone (bracket and 10-seed check, as the plan says), with the rate and silent fraction taken from its per-neuron rates. The agreement check (handoff, order of work step 2) tests that the two give the same numbers. The 10-seed check reuses seed 10001's run from the matching.
  6. **σ** is the sample standard deviation (n − 1).
  7. **Stage 1.** A trial fails if any of its three seeds fails twice. Its runs are named by a hash of the knob values, not by trial number, so the driver can resume from them.
  8. **Resume mid-batch** (op1_search.py header). Trials asked but not told are evaluated and told on restart. A batch only partly asked is discarded (FAIL, `discarded`) and asked again. Tested on a synthetic objective (`test_op1_search.py`, to run on ORCA).
  9. **WO1 details.** The V measure is divided by the mean over neurons of |V̄| (V̄ can be negative). σ_y is the std of the target over the training window. The common segment of 25 120 steps gives 49 full windows of 512; the last 32 steps are dropped. T_conv follows the plan's wording ("stays within 10% of its plateau", both sides). The one-sided reading (at most 10% above the plateau) is reported too, because spiking noise of more than ±10% between windows would fail the two-sided reading at any washout. **Decided at G0, 2026-12-28 (user: "Use the one-sided reading for pass/fail, but record the two-sided reading as well"):** the verdict now follows the one-sided reading and the two-sided T_conv is recorded beside it (`op1_lib.wo1_verdict`, keys `T_conv` and `T_conv_two_sided`). Correction (Claude, same day): the sentence before overstated what the one-sided reading fixes. It forgives only windows *below* the plateau. With noise symmetric about the plateau, windows more than 10% above the median of the last 5 still push T_conv to the end under either reading (`test_op1.py`, the ±30% case). So window-to-window noise above about ±10% fails both readings; that is a question for the tolerance and window settings, still open. Plan draft in TD5.
  10. **Tie-break regions** (Stage 1 step 4, "say so in the report"): candidates are grouped when they are within one local-grid step in every knob. Report only.

### TD22. Which task comes first: NARMA-n as a replacement for Mackey-Glass

- **Decided 2026-12-29: Mackey-Glass stays the first task; NARMA-n is dropped entirely.** User, after Claude's opinion on Mackey-Glass plus information processing capacity (IPC): "Yes, pause NARMA and draft the IPC note. Let's drop NARMA entirely in fact." The user's reasoning, in their words: "The reason we started considering NARMA-n was because Mackey-Glass was posing calibration problems. The calibration problems have been mostly resolved, but the task itself (MG) does not seem to require a lot of memory, which is another argument for NARMA-n, however in reading Wringe et al. I am wondering if we should just go with mackey-glass and additionally calculate the reservoir's information processing capacity in place of running NARMA."
  - **What lapses:** the viability study (no NARMA code or runs were made), its criteria V1–V7 and the proposal's decisions 2–4, the decision document `first_task_decision.md` (not written; the user decided without it), and the drafted proposal edits. `narma_proposal.md` is kept as a record, not applied. They are kept below for the record.
  - **What stays:** Mackey-Glass's step 1 and step 8 results (RESULTS "TD22, Mackey-Glass's side"), which now feed the calibration decisions (TD21, TD9; `handoffs/HANDOFF_first_task_decisions.md`). OP1's F1 decision on Mackey-Glass, on hold pending TD22, is back with the user (TD21). Points from Wringe that bear on Mackey-Glass (its 84-step convention, the unverified 6-step citation) stay with TD5.
  - **What follows:** IPC as an added measure, not a task (TD23).
- **Status (until 2026-12-29):** open (added 2026-12-28 by Claude, at the user's request). **Owner:** the user decides the criteria, their thresholds and the outcome; a separate agent does the study from `handoffs/HANDOFF_narma_viability.md`. **Resolve by:** before OP1 resumes. Calibration of the first task waits on it, so the 2027-01-01 milestone is affected either way.
- **The user's words (2026-12-28):**
  - "The idea with NARMA-n is that it would replace Mackey-Glass, not be an additional task."
  - "I want to explore the viability of replacing Mackey-Glass with NARMA as the first task because of the problems we encountered when calibrating the reservoir for Mackey-Glass (namely, best performance was in a regime where neurons fired above the mean free potential). I do not know if this is a viable replacement yet. The determination of viability will be done by another agent. … in the event that NARMA-n is also not viable, we should determine the best choice of the two tasks to move forward with documentation."
- **How it came up, all on 2026-12-28:**
  1. Stage 1 of OP1 on Mackey-Glass (ORCA job 377347) stopped at F1. The best pooled validation NRMSE, 0.0923, was at `input_strength` 19.83 of 20, with the best trials firing at 0.32–0.34 spikes per step (RESULTS "OP1 Stage 1"; TD21).
  2. A literature check found the 6-step direct task is a hybrid of feedforward and RC conventions (TD5, "Literature check").
  3. The user weighed changing Mackey-Glass's horizon against using a task where memory is controlled. Baselines at horizons 6, 17, 50 and 84 showed that a nonlinear readout of the last 17–34 values predicts the series almost exactly at every horizon, so a longer horizon adds no memory demand (RESULTS "Mackey-Glass baselines at horizons 6, 17, 50 and 84"; TD5).
  4. The user chose to look at NARMA. Claude reviewed the NARMA literature and wrote a candidate design (`ms_research/technical_documents/fault_theoretical_analysis/narma_proposal.md`).
  5. The user then made viability the open question and asked for the handoff.
- **What is being tested (handoff, "The problems found with Mackey-Glass"):**
  - **P1, the main one:** the best error sits in a mean-driven regime. **Not yet measured directly:** Stage 1 ran `mg_run` only, so "mean-driven" is inferred from the rates through the probe table in RESULTS "Candidate activity rules". The study's first step measures V̄ on Stage 1's trials with `mg_op2`.
  - **P2:** the error falls steadily with input drive, up to the range edge.
  - **P3:** short memory.
  - **P4:** the hybrid setup and its unverified citation.
- **Also to be told apart:** if NARMA-n's best error is mean-driven too, the cause is probably the method, not the task: a linear readout on post-reset V with `t_ref` = 0. The remedy would then be a change to method D, such as restricting Stage 1 by regime, not a task swap.
- **Proposed viability criteria, to be agreed with the user before any NARMA reservoir run** (handoff, "What 'viable' means"). All judged at α = 1, per seed, on seeds 10001–10003.
  - V1: a sound generator.
  - V2: n controls the measured memory demand.
  - V3: the reservoir beats each n's shift-register baseline.
  - V4: the best error is not mean-driven, with the thresholds set by the user. Measured by the mean-driven fraction at the best trial (as `score_activity_rules.measures()` computes it: the share of all neurons, silent included, that are active with V̄ ≥ V_th; kept by the user on 2026-12-28, "keep things as they are", after Claude noted it differs from the share of active neurons by the factor 1 − silent fraction, +0.001 to +0.028 at the saved probes and up to +0.096 at 15% silent), and by a "regime penalty": the best error among trials with mean-driven fraction ≤ m, divided by the unconstrained best.
  - V5: the optimum is not at a range edge.
  - V6: activity matchability at low α (optional, activity only).
  - V7: practicality.

  Mackey-Glass is measured by the same definitions.
- **Step 0 answers (the criteria and thresholds, agreed one at a time before any NARMA run):**
  - **V1, the generator is sound: agreed 2026-12-28.** User: "Go with your recommendation for the divergence rule."
    - **Pass rule:** (a) `narma.c` matches the independent numpy version to within 1e-15 at every step, the numpy version summing in the same order; (b) at n = 10 the generator is the standard NARMA-10 equation, and persistence NRMSE, averaged over 100 windows of 1000 points, lies within two of Wringe's standard deviations of 0.826, i.e. 0.74–0.91; (c) **no series the study will use diverges** (|y| > 10): every input seed the study will draw, at its full generated length (warm-up + washout + train + test, about 33 000 steps), at every kept n. In the viability study that is seeds 10001–10003; if NARMA-n is adopted, the same check runs on every seed OP1 and the main sweep will use before they run (generator only, seconds).
    - **Long runs (10⁶ steps on 20 input seeds per candidate n): reported for information, not pass/fail.** Any divergence there goes to the user, who chooses between keeping the 0.5/n form and the tanh-wrapped form; it does not trigger the tanh fallback on its own.
    - **Why:** Kubota et al. (2019) found that standard NARMA-10 with U[0, 0.5] diverges on some input sequences over 6 × 10⁶ steps, so the drafted long-run rule could fail at n = 10, and the tanh fallback would cost the link to the literature's NARMA-10. The series the study uses are fixed by their seeds, so each can be checked directly.
    - **(a) and (b)'s numbers** were Claude's proposed values, stated with the question; the user did not change them. A miss in (b) is reported, not tuned away; the same for (a) if summation order alone breaks 1e-15. **Normalization checked (2026-12-28):** `hr_nrmse` (`harness/harness.c`) and `mg_baselines.py`'s `nrmse` are RMSE divided by the target's population standard deviation, which is Wringe's eqs. 25–26 (normalized by the target, NRMSE = 1 for the mean), so 0.826 is a like-for-like number.
  - **V2, n controls memory demand: agreed 2026-12-28.** User: "Go with your recommendation of at least 136 steps."
    - **Measure:** without a reservoir, a nonlinear readout of the last k inputs, with k from 2 to 512 including each candidate n and 2n. The **memory point** k\*(n) is the smallest k whose error is within 10% (relative) of the best error over all k tried.
    - **Pass rule:** k\* strictly increases with n over the kept n set, and for the largest kept n, **k\* ≥ 136** (4 × Mackey-Glass's 34). Mackey-Glass's k\* is recomputed by the same rule with `mg_baselines.py` for the comparison table.
    - **Measurement caveat (Claude's, stated with the question):** the random-feature readout used for Mackey-Glass got worse at k = 136 and 272 (1000 features spread over more inputs). For NARMA the feature count grows with k, and the readout is checked on n = 10 first. If it can't show the demand at large n, that is reported as a failure of the measurement, not of the task.
  - **V3, the reservoir can learn it: agreed 2026-12-28.** User: "Go with your recommendation for V3."
    - **Measure:** the validation NRMSE of the α = 1 search's best trial (under the objective chosen in step 0), per n and per seed, against that n's shift-register baseline: the best linear readout of the last k inputs over the V2 k grid, fit on the same fit window and scored on the same validation window of the same seed's input.
    - **Pass rule:** strictly below the baseline, no margin, on every seed 10001–10003, (a) at n = 10, and (b) at at least one kept n whose V2 memory point k\* ≥ 136, the same n on all three seeds. Other kept n are reported, not required.
    - **Why:** n = 10 is the literature anchor, so a miss there points to the pipeline; (b) guarantees a usable n with real memory demand, since the primary n would otherwise fall back to short memory (Mackey-Glass's P3). Requiring every kept n was the stricter alternative, likely to fail at n = 160 at α = 1.
    - **Cost context (answered before the decision, user: "How costly would it be to test multiple n values?"):** with one calibration for all n, extra n are nearly free (one reservoir run serves every target; `hr_ridge_path` takes K targets with one SVD; readout share of a 25 s run estimated, not measured, at 1–2 s, each extra target milliseconds). One calibration per n would be about 6× OP1's cost.
  - **V4, the best error is not mean-driven (the main criterion): agreed 2026-12-28; made reported only 2026-12-29.** User: "Go with your recommendation for V4."
    - **Changed 2026-12-29, before any regime numbers were seen here:** user: "Yes, make V4 and the V5 follow-up reported only." Reason: the theory assumes active neurons with V̄ above threshold (see "Regime the theory assumes" below), so a pass rule against mean-driven neurons would penalize the theory's own regime. V4 is no longer pass/fail and no longer the main criterion; its numbers (below) are reported for both tasks side by side. The pass rule below is kept for the record and no longer applies.
    - **Pass rule:** the mean-driven fraction at the best trial (share of all neurons, silent included, active with V̄ ≥ V_th, as `measures()` computes it) is **below 0.5 on every seed** 10001–10003. Measure 1 alone decides.
    - **Reported for both tasks, not pass/fail:** the regime penalty (best validation NRMSE among trials with mean-driven fraction ≤ m, divided by the unconstrained best) at m = 0.3, 0.5 and 0.7; the mean rate; the silent fraction. The penalty feeds the decision document's "neither satisfactory" case.
    - **Why measure 1 alone:** method D takes the task's best trial as the reference, so only the best trial's regime decides what reference the study gets. A small penalty helps only if Stage 1 is restricted by regime, a method change open to Mackey-Glass as much as to NARMA-n; letting it pass NARMA-n would mix "the task is better" with "the method was changed". The alternative offered was a penalty route at m = 0.5, at most 1.2.
    - **Not the same number as F6's.** `op1_calibrate.py`'s F6 flag counts seeds where the share of *active* neurons that are mean-driven exceeds 0.5. V4 uses the share of all neurons, lower by the factor 1 − silent fraction, so V4's 0.5 is slightly more lenient. They are not to be mixed; both can be reported.
    - **Consequence for runs (Claude's, stated with the question):** Mackey-Glass's Stage 1 JSONs have no V̄, so its regime penalty can't be computed exactly from them. With the penalty report-only, step 1's sample (about 20 points × 3 seeds) gives a first comparison; an exact penalty would need the 960 configurations rerun with V̄ recorded (about 24 CPU-hours, 40 minutes on one node). Either run is asked for first.
  - **V5, the optimum is inside the search ranges: agreed 2026-12-28 (in two answers).** User: "If the best trial sits at the edge of a search range, we tentatively increase the search range in that direction."
    - **Decided:** the edge test is Stage 1's (within 5% of a range's width of an end, log width for the log-scaled knobs). At an edge, the range is extended in that direction, not just reported. This replaces the handoff's "don't extend the ranges on your own"; each extension is still proposed with its cost and run only after the user approves it.
    - **Applies to both tasks (Claude's reading of "the same definitions"):** Mackey-Glass's Stage 1 is at the `input_strength` edge, so its side of V5 needs the same extension. That is a viability-study run, not OP1's F1 decision (TD21), which stays with the user.
    - **Stop rule: agreed 2026-12-28.** User: "Go with your recommendation for the stop rule."
      - **Step:** double the end that was hit for `spectral_radius` and `input_strength` (e.g. 20 → 40, or 0.05 → 0.025); move a `bias` end by 0.2 (a quarter of its width).
      - **Budget per step:** a new search over the widened range with every earlier trial added (as fallback F1 describes), and 240 new trials (12 batches of 20): about 6 CPU-hours and 10 minutes on one node at Mackey-Glass's run times; NARMA's quoted from step 5.
      - **Stop, the first that holds:** (a) the best trial is no longer at an edge: V5 passes; (b) it is at the edge but levelled off, the best error in the next tenth inward (log width for log knobs) no more than 2% worse than in the outermost tenth, on every seed: V5 passes; (c) two extensions done (four times the original end) and still at the edge with the error falling: V5 fails. Worst case about 12 CPU-hours per task.
    - **Changed 2026-12-29: the follow-up below is reported only** (user: "Yes, make V4 and the V5 follow-up reported only."). After a fail under (c), V5 stays a fail; the capped best trial's activity (V4's measures, mean rate, silent fraction) is reported, and the decision document weighs the fail. Being mostly mean-driven no longer counts as "the same problem as with Mackey-Glass", and no longer sends the study automatically to accepting the calibration as it stands. The follow-up is kept for the record.
    - **After a fail under (c), user (2026-12-28):** "Presumably if two extensions have been done and the best trial is still at the edge with the error still falling, we look at activity levels. If the output is mostly driven by saturated or mean-driven neurons, we have the same problem as with Mackey-Glass and we go back to deciding whether to continue with NARMA or Mackey-Glass as the first task and accept the calibration as it stands."
      - **How "mostly" is judged (Claude's default, stated with the next question):** V4's measure at the capped best trial, mean-driven fraction ≥ 0.5 on any seed. Saturated neurons are inside it: every probe neuron above 0.20 spikes per step had V̄ ≥ V_th (RESULTS "Candidate activity rules"). A readout-weighted share (how much of the output comes from mean-driven neurons) is the alternative; it would be a new measure.
      - **Then:** the study goes to the decision document's "both mean-driven" case, and the chosen task's calibration is accepted as it stands (its edge kept, no further widening). For Mackey-Glass this is conditional: it answers OP1's F1 (TD21) only if the user makes that choice in the decision document.
      - **If not mostly mean-driven (Claude's reading, not decided):** V5's miss is reported as a miss, and the decision document weighs it.
      - The user did not change the "mostly" default when answering the next question.
  - **V6, activity matchability at low orders: agreed 2026-12-28, to be run.** User: "Yes, V6 should be run since it is cheap to do so."
    - **Check:** at α = 0.3 and 0.1, activity only (mean rate and silent fraction; the NRMSE the run program writes is withheld, and the report says so), on a grid near the DC-normalized starting point, wide enough to cover its threefold `spectral_radius` overshoot at α = 0.3 (plan §5.2, option (d)).
    - **Pass rule:** some grid point is within Stage 3's bands (plan §5.2, Method D item 3: μ ± max(3σ, floor), floors 2% of μ for the rate and 0.005 for the silent fraction) of the reference's values on every seed 10001–10003; μ and σ from those three seeds, so the floors may bind.
    - **Which tasks:** each task that passes V1–V3 and V5 (V4 reported only since 2026-12-29); if neither does, the task the decision document recommends, before the user decides.
    - **Cost (Claude's estimate):** about 160 runs (27 points × 3 seeds × 2 orders), about 1.4 CPU-hours and a few minutes on one node; α = 0.1 untimed, so its first batch is timed before the total is quoted. Asked for before running (handoff step 8).
  - **V7, practicality:** reported, not pass/fail, as drafted (no threshold to set).
  - **Proposal decision 2, the generator form: agreed 2026-12-29, the scaled form.** User: "Let's go with the scaled form."
    - **Form:** y(t+1) = 0.3 y(t) + (0.5/n) y(t) Σ_{i=0}^{n−1} y(t−i) + 1.5 u(t−n+1) u(t) + 0.1, so n = 10 is exactly standard NARMA-10 (proposal §2.1).
    - **Why (Claude's mean-field approximation, ignoring fluctuations, not from the literature):** with 0.5/n the mean level is 0.380 at every n, the same as NARMA-10; with the fixed 0.05 there is no fixed point for n ≥ 13, so n = 20–160 can't be reached; a tanh wrapper loses the link to standard NARMA-10.
    - **Reporting:** the scaled family is ours (similar to Cramer et al.'s 1/n), so the thesis states the equation, parameters and starting values in full (Wringe §9.1.2).
    - **If divergence appears:** V1's rule applies; any divergence in the long runs goes to the user, who then chooses between this form and the tanh wrapper.
  - **Proposal decision 3, the input: agreed 2026-12-29, scaled by 1.5.** User: "Go with the 1.5 scaling."
    - **Reservoir input:** 1.5 × (u − 0.25), uniform on [−0.375, 0.375], mean 0, std 0.217; `input_strength` sets the scale as before. The target is computed from the raw u ~ U[0, 0.5], unchanged.
    - **Why:** Mackey-Glass's encoded input tanh(x − 1) has std 0.216 (TD5); u − 0.25 alone has 0.144. With the 1.5 factor the same `input_strength` means the same input spread in both tasks, so the two searches over [0.05, 20] are comparable and NARMA-n isn't pushed toward the upper edge by a weaker input (log10 1.5 is about 7% of the range's log width). The factor is a fixed constant chosen to match Mackey-Glass, not tuned.
    - **Proposal text (not edited; draft for the user's approval):** in `narma_proposal.md` §2.2, replace "**Feed u(t) − 0.25,** with `input_strength` setting the scale." with "**Feed 1.5 (u(t) − 0.25),** with `input_strength` setting the scale. The factor 1.5 gives the input the same standard deviation as Mackey-Glass's tanh(x − 1) (0.217 against 0.216), so `input_strength` means the same drive in both tasks (user, 2026-12-29)."; and in §5 decision 3, "with the reservoir fed u − 0.25" becomes "with the reservoir fed 1.5 (u − 0.25)".
  - **Proposal decision 4, which n: agreed 2026-12-29, with n = 5 dropped.** User: "Drop n = 5, keep the rest."
    - **Candidates:** n ∈ {10, 20, 40, 80, 160}. n = 10 (standard NARMA-10) is now the smallest, so it anchors the short-memory end.
    - **Kept set, chosen from step 3's no-reservoir checks only, before any reservoir run:** an n whose series diverges is dropped (V1); each kept n must have a memory point k\* strictly above the next smaller kept n's, and the largest kept n needs k\* ≥ 136 (V2). Claude proposes the kept set with its numbers, and the user approves it before any reservoir run.
    - **Nothing above 160:** V2's lag grid goes to 512 and must include 2n, which 320 would exceed.
    - **Proposal text (not edited; draft for the user's approval):** in `narma_proposal.md` §2.4 and §5 decision 4, "{5, 10, 20, 40, 80, 160}" becomes "{10, 20, 40, 80, 160} (n = 5 dropped, user 2026-12-29)"; in §4 step 3, the linear-control test "beating the shift-register baseline at n = 5" becomes "at n = 10".
  - **Regime the theory assumes: raised by the user 2026-12-29 (from the decisions session), bears on P1, V4 and V5's follow-up; nothing changed yet.** User: "the theoretical model has the mean free potential above the firing threshold for its analysis, and we were calibrating for the mean free potential to be below the threshold (a fluctuation driven regime) based on the work from Roxin et al."
    - **Claude checked `neuron_dropout_FOR.tex` (read only):** "For an active neuron, the mean free potential $\bar V_i$ lies above $V_{\mathrm{th}}$" (Threshold crossings); the noise-averaged f–I curve is "nearly straight above the rheobase", while "below the rheobase the rate tails off toward zero and the tangent fails" (Fig. caption, Linearization); the closed forms "fail for neurons near threshold" (Limitations). So the linear theory is built on supra-threshold (mean-driven) active neurons, and fluctuation-driven neurons just below threshold are where it is weakest.
    - **Consequence (Claude's reading, for the user):** the plan's sentence that the theory "assumes the same regime" as the fluctuation-driven activity sources (§5.2, "What the literature gives") misreads it; "stationary asynchronous state" is about the network, not about V̄ relative to threshold. P1, the study's main motivation, then isn't a conflict with the theory, and V4 as agreed (pass only below 0.5 mean-driven) would fail a task for being in the theory's regime. P2–P4 are unaffected. The plan is not edited here.
    - **Decided 2026-12-29:** V4 and V5's follow-up made reported only (user: "Yes, make V4 and the V5 follow-up reported only."); see those entries above. **Plan corrected 2026-12-29** (user: "Yes, apply D1 through D7 to the plan"; drafts in `handoffs/HANDOFF_first_task_decisions.md`):
      - D1, §5.2's sentence on the theory's regime;
      - D2, the upper-edge bullet (no longer a reason for an edge);
      - D3, candidate A's basis;
      - D4, the comparison-table row;
      - D5, the mean-driven risk bullet (now "strongly driven, at a high rate", with three risks);
      - D6, F6's trigger: OP2 acceptance, or more than half of active neurons fluctuation-driven, or G spread across γ choices > 5% on any seed. At Stage 1's best trial the G-spread clause would trigger (7.4% on two seeds). `op1_calibrate.py`'s F6 flag still tests the old condition (mean-driven share of active > 0.5) and needs changing, with tests; that is the calibration session's code, not yet proposed to it;
      - D7, Stage 1's "Ranges" sentence.
    - **Timing:** V4 can still be changed before data: no NARMA run exists, and Mackey-Glass's step 1 regime numbers (decisions session) were not yet reported here when this was raised.
- **Mackey-Glass's steps 1 and 8, run by the decisions session (2026-12-29, ORCA job 379771; RESULTS "TD22, Mackey-Glass's side").** User: "Run the two measurements you mentioned at the end of your response. If the primary issue is a calibration mismatch then I don't want to discard the task just yet."
  - **V4 row (reported only):**
    - Best trial 357: mean-driven share 0.522 / 0.490 / 0.512 (seeds 10001 / 10002 / 10003); rate 0.329 / 0.319 / 0.305; silent 0.030 / 0.085 / 0.048.
    - Regime penalty from the 16-trial sample (an upper bound): 2.77 at m = 0.3, 1.04 at m = 0.5 (trial 842, bias −0.058, NRMSE 0.0959), 1.00 at m = 0.7.
    - **P1 is weaker than recorded on 2026-12-28:** the optimum is about half mean-driven, not mostly. At `input_strength` ≥ 16 the share follows `bias` (0.43 to 0.59 from bias −0.10 to +0.44) while the error stays at 0.092–0.098 from bias −0.06 to +0.44.
    - What sets the best trials apart is the high rate (0.27–0.38 spikes per step), not the mean-driven share.
  - **V6 row (activity only; pass 1 decides):**
    - Reference 357, α = 0.3: met (8 of 27 points).
    - Reference 357, α = 0.1: **missed** on every seed. Every point fires too fast, and the extra finer pass 2 doesn't match either (nearest d 1.50, at the grid's low-`spectral_radius`, low-`bias` edge).
    - **Extra pass 3 at α = 0.1 (ORCA job 379835; user: "Yes, run the extended α = 0.1 batch."):** 18 of 27 points below pass 2's edge match on every seed (nearest d 0.23). The DC-normalized start overshoots `spectral_radius` about 11× at α = 0.1. So the high-rate reference's activity is reachable at both orders; V6's rule still records the α = 0.1 miss, because its grid was too narrow.
    - Rate ≤ 0.15 reference (trial 0): **missed at both orders** on pass 1 (nearest d 1.24, the rate band ±0.014 too narrow for the grid); matched at both on pass 2 (3 and 1 points).
    - G is not matched in either case.
  - **Open for the user and the decision document:**
    - ~~whether the 0.32 spikes-per-step reference can be reached at α = 0.1~~: its activity can (pass 3); whether G can be matched with it is untested;
    - whether to keep the unrestricted reference, or restrict Stage 1 by rate (cost per the rate-cap table) or by the mean-driven share (cost 1.04 at m = 0.5 in this sample).
- **Literature re-read for the study (2026-12-28; user pointed to Wringe et al. 2025, Zotero `RR85PG6D`, which the proposal already cites; read from Zotero's full-text cache).** Points that bear on TD22 beyond what the proposal records:
  - **Task class.** Wringe classes NARMA as an *imitation* task (the reservoir gets the system's input and reproduces its output, §3.1.1) and Mackey-Glass as a *prediction* task (§3.1.2). A switch changes the first task's class, which the plan and metrics text must say if NARMA-n is adopted.
  - **Mackey-Glass's standard RC setup** (§5.1, Table 3): all listed reservoir uses but two train on 3000 or 21 000 steps and score the 84th (or 120th) free-running step, as NRMSE₈₄ over many runs; [41] (Goudarzi et al. 2015) and [72] (Moon et al. 2019, test values 50–52) "depart from this traditional setup". No 6-step direct setup is listed. This supports P4 and TD5's "Literature check"; it doesn't verify the 6-step citation.
  - **NARMA-N across N** (§4.1): output ranges differ systematically with N even at fixed parameters, so "any performance comparison as a function of N [is] problematic", with "no clear trends as a function of N"; Wringe suggests IPC (Dambre et al. 2012, §8.1.2) as the cleaner measure, and NARMA used alongside other benchmarks. §8.1.3: learning NARMA-N is a proxy for memory capacity N. Bears on V2 and on the proposal's decision 7 (how n enters the hypotheses): NRMSE removes scale, but not differences in the shape of the target's distribution.
  - **Divergence:** "even the standard NARMA-10 setup does itself occasionally diverge", citing Kubota et al. 2021 (Phys. Rev. Research 3:043135), a later paper than the 2019 preprint the proposal read. Consistent with V1's rule.
  - **Training length** (§9.2): find the saturation length rather than assume one; bears on decision 8 (lengths).
  - **Timing:** footnote 1 and Stepney 2021 [21] on u(t+1) vs v(t) conventions; bears on step 4's target-timing test.
  - **Reporting a new generated dataset** (§9.1.2): state the algorithm, parameters and initial conditions, with metadata. Applies to the 0.5/n form, which is ours.
- **Rules that protect later results:**
  - No fractional order's task error is run or shown on either task, so the task isn't chosen by how the fractional orders do (the same rule as gate G2).
  - Selection uses validation error only.
  - Nothing from the study is an OP1 result.
  - Mackey-Glass's outputs must stay byte-identical through any refactor of the task code.
- **Open within it** (the proposal's Section 5): the generator form (sum coefficient scaled 0.5/n, proposed), the input (U[0, 0.5], with the reservoir fed u − 0.25), the candidate n values (5–160), the α = 1 search objective, and the lengths.
- **What it holds up:**
  - Mackey-Glass's F1 decision and the rest of gate G0 (TD21; calibration handoff, Status "On hold").
  - The gate threshold (TD3) and the open Mackey-Glass choices (TD5): they apply only if Mackey-Glass stays.
  - **What doesn't wait:** the driver, its tests, ORCA and method D carry over to either task.
- **Resolving it means:**
  - the study's verdict in RESULTS;
  - `ms_research/technical_documents/fault_theoretical_analysis/first_task_decision.md` written, and the user's decision recorded here with the date and their words;
  - then the plan (§5.2, §5.3, §6, §9, §10), the metrics document's task definition and gate cell, and the handoffs updated, with Claude drafting and the user approving.
  - If NARMA-n is adopted, TD3 and TD5 are closed as superseded, and a new entry tracks NARMA's provisional choices.

### TD12. Platform for the main-sweep phase, and the ORCA H1 rerun

- **Status:** open (plan D15). **Owner:** user. **Resolve by:** before the 50-seed OP2 runs that feed the pre-registered ranking.
- **Context:**
  - Results are bitwise reproducible per machine and build only, and plan §5.7 requires one platform per experiment phase, with "MS1 with its MX4 and OP2 runs" as one phase.
  - OP1 itself can run on the laptop (Claude's recommendation, 2026-12-17; not confirmed by the user), because its product is a config file of parameter values.
  - But the OP2 measurements used for H2's pre-registered ranking belong to the main-sweep phase, so they must run on whatever platform MS1 uses.
  - Cart-pole at L = 1024 is about 260 h on the laptop, so ORCA is the proposed main-sweep platform. It is untested: SPIRES is not built there, and H1 (determinism and throughput) has not been run there.
- **Resolving it means:** decide the MS1 platform. If it is ORCA, Claude writes the Slurm script for `run_h1.sh`, the user submits it, and H1 must pass there before any ORCA result is used.
- **OP1's platform: decided 2026-12-22, ORCA** (user: "Draft it under the assumption we will run it on Orca", then "Apply the Optuna draft to the plan"). All of OP1, Stages 1–5, runs there (plan §5.2, "Implementing method D"). This replaces Claude's earlier laptop recommendation. So the ORCA prerequisites now come before calibration, not before the 50-seed OP2 runs:
  1. OpenBLAS and LAPACKE available (module or Spack; the ORCA site doesn't list them);
  2. SPIRES (`make CC=gcc`) and the harness built there;
  3. `run_h1.sh` passing as a Slurm job on one full node, which also gives the per-run time at full load;
  4. Optuna and numpy importable in the driver's Python, versions recorded (the user believes Optuna is installed; not verified).
  - **Handoff for this work: `handoffs/HANDOFF_orca_setup.md`** (2026-12-24, user: "Let's get orca ready"). It adds a cross-node determinism check and an early Optuna replay and resume check.
  - The MS1 platform itself is still open, but ORCA is now the natural choice: OP1's configs are platform-independent numbers, while the 50-seed OP2 runs must match MS1's platform.
- **ORCA prerequisites: done 2026-12-24** (ORCA setup session; RESULTS "ORCA setup and H1 on ORCA"; scripts and layout in `orca/README.md`). All four above are met:
  1. OpenBLAS 0.3.30 module, with LAPACKE inside `libopenblas` and a `liblapacke.so` link in `~/research/orca_lib/`.
  2. SPIRES and the harness built on a compute node with the Makefile's flags; `libspires.a` builds byte-identically (`ARFLAGS=rcsD RANLIB="ranlib -D"`, which ORCA's binutils need).
  3. H1 passes, on both node types (`l40s` and `a30`), with identical hashes across nodes. They differ from the laptop's, as allowed.
  4. numpy 2.5.2, scipy 1.18.1, Optuna 4.9.0 in `~/venv`.

  Also done: the test suite on ORCA (every verdict as on the laptop, and every simulation result equal to all printed digits), and the Optuna replay and resume checks (the driver must use a fresh sampler per batch, seeded 20261222 + batch index).
- **Measured, one node, 20 000-step training window, single-threaded:**
  - `mg_run`: 25 s alone, 30.5 s median with 60 running at once;
  - `mg_op2`: 135 s alone, 149 s with 60 at once;
  - the same at α = 1 and α = 0.3;
  - throughput 7.5–8.1 × 10⁴ steps/s per node at 60–64 copies, against plan §5.7's "order 10⁵".
- **Stage 1 (Claude's arithmetic):** about 10 min of wall time on one node plus queueing, about 7.1 CPU-hours. The plan said about 4 CPU-hours, from 20 s per run at laptop speed.
- **Plan text: applied 2026-12-25** (user: "Update simulation_plan"). Items 1–5 below went in as drafted. Claude also made four edits that weren't in the draft, listed after item 5. The draft is kept for the record; its quoted "current text" is the plan as of 2026-12-24.
  1. **§5.2, the note "Run times quoted in Stages 1–5"**: replace from "were measured on the laptop" to the end of the paragraph with: "were measured on ORCA on 2026-12-24 (RESULTS "ORCA setup and H1 on ORCA"), single-threaded, with the 20 000-step training window, on one node: `mg_run` takes 25 s alone and 30.5 s (median) with 60 running at once; `mg_op2` takes 135 s alone and 149 s with 60 at once; the same at α = 1 and α = 0.3. α = 0.1 and 0.2 are untimed: check the first runs there before quoting a total."
  2. **§5.2, Stage 1, "Cost"**: replace "720 `mg_run` runs, about 4 CPU-hours at the laptop's speed (about 20 s per run with the 20 000-step training window). Wall time is about 12 batch durations, well within the `short` partition (4 h); quote the measured ORCA times before submitting." with "720 `mg_run` runs, about 6 CPU-hours; with the local grid (81 runs) and the tie-break (at most 10 `mg_op2`), about 7 CPU-hours. Wall time is about 10 minutes on one node: 12 batches of 31–36 s, the grid in two waves, and the `mg_op2` batch in about 2.5 minutes. That is well within the `short` partition (4 h)."
  3. **§5.2, Stage 2 heading**: replace "(about 17 CPU-minutes at the old window, plus a few for WO1)" with "(about 27 CPU-minutes and under 3 minutes of wall time on one node: 10 `mg_run` and 10 `mg_op2`, plus a few minutes for WO1)".
  4. **§5.2, Stage 3**: after "About 80 CPU-minutes and 15 minutes of wall time per order: about 12 CPU-hours for all nine." add "(laptop estimate at the old window; requote from the measured run times before Stage 3)". Claude can't requote it without the driver's round structure.
  5. **§5.7, option (e)**:
     - replace "Partitions: `short` 4 h, `normal` 7 days, `long` 20 days." with "Partitions: `short` 4 h, `normal` 1 day, `long` 7 days, `osg` 3 days (checked on ORCA, 2026-12-24; the site said 7 and 20 days).";
     - replace "Per-user limits are not published." with "No per-user limits are set on the account (2026-12-24).";
     - replace the "Rough expectation, to be measured" bullet with: "**Measured (2026-12-24, RESULTS "ORCA setup and H1 on ORCA").** One copy runs at 1 451 steps/s, about 16% slower than a laptop core. Throughput scales perfectly to 32 copies and reaches 7.5–8.1×10⁴ steps/s per node at 60–64 copies, against the expected order 10⁵ and 1.4×10⁴ on the laptop. On that basis cart-pole at L = 1024 is about 1.9 node-days and the Mackey-Glass sweep about 1.7–1.9 hours on one node." (The runtime table's 5×10⁸ and 1.3×10¹⁰ steps, divided by 7.8–8.1×10⁴ steps/s.);
     - replace the "Prerequisites" bullet with: "**Prerequisites: done (2026-12-24).** OpenBLAS 0.3.30 with LAPACKE (Spack module), SPIRES and the harness built on a compute node, and H1 passing on both node types with identical hashes (`orca/README.md`)." (Applied with the full path `simulations/dropout_verification/orca/README.md`, since the plan sits in another folder.)

  **Also applied 2026-12-25, not in the draft** (Claude's additions; the user can revert any of them):
  - **Stage 0, Prerequisites:** "**All done 2026-12-24**", with the numpy, scipy and Optuna versions.
  - **Stage 1, Sampler:** the per-batch reseeding requirement: a fresh sampler before each batch, seeded 20261222 + batch index (0–11). Without it, a resumed search doesn't replay (RESULTS, job 361827). This changes how the proposed seed is used, not its value.
  - **Stage 1, Storage:** an interrupted job "resumes from its last complete batch (resuming from a batch cut off partway is untested; the driver discards or reruns that batch)".
  - **Stage 5, Cost:** "about 4 CPU-hours per order, about 36 in all" became "about 7 CPU-hours per order (801 `mg_run` runs at the measured ORCA time), about 60 in all, and about 10 minutes of wall time per order on one node; α = 0.1 and 0.2 are untimed". "Within the user's per-user limits" was dropped, because the account has none.
- **Open, found while applying the text:** Stage 5 seeds order α = k/10 at 20261222 + 10k. With per-batch reseeding, that order's batches use 20261222 + 10k + b for b = 0–11, so neighbouring orders share two sampler seeds: α = 0.1's batches 10–11 use the same seeds as α = 0.2's batches 0–1. They are separate searches, so this doesn't break replay. A spacing of 100k would avoid the overlap. It's the user's choice; settle it before Stage 5.
- **Still open:** the MS1 platform (D15). The OP1 part of this item is done.
- **Two plan corrections drafted (calibration session, 2026-12-27; user: "Draft fixes for the plan's 'user submits every Slurm job' line and the Stage 3 bracket cost for my approval").** Neither is applied; the plan is not edited.
  1. **Who submits jobs.** Plan §5.2, "Implementing method D", first rule, ends "The user submits every Slurm job." The calibration handoff and the user's instruction (2026-12-24, and again 2026-12-27: "show me the exact command before any file transfer or job submission") allow the agent to submit. Replace that sentence with:

     > Every Slurm job is submitted either by the user or, when the user has given the agent a shell on ORCA, by the agent after showing the user the exact command and getting approval. The same holds for every file transfer to or from ORCA.

  2. **Stage 3 bracket cost.** Plan §5.2, Stage 3, step 2, says "That is 27 runs at about 72 s: about 32 CPU-minutes." 72 s is the laptop's `mg_op2` time at the old 10 000-step window. On ORCA at the 20 000-step window, `mg_op2` takes 135 s alone and keeps that speed with up to 32 runs at once (RESULTS "ORCA setup and H1 on ORCA"). Replace the sentence with:

     > That is 27 runs. On ORCA they run at once at single-run speed (`mg_op2` 135 s; RESULTS "ORCA setup and H1 on ORCA"): about 61 CPU-minutes and one wave of about 2.5 minutes of wall time.

  **Related, offered but not asked for (the user decides whether to draft it into the plan):** the Stage 3 heading still says "About 80 CPU-minutes and 15 minutes of wall time per order: about 12 CPU-hours for all nine (laptop estimate …; requote …)". With the driver's round structure now fixed (`analysis/op1_lib.py`, `match_order`), Claude's arithmetic at 135 s per `mg_op2` and 25 s per `mg_run`, one node, every round one wave of at most 27 runs:
  - fewest runs: the bracket, two refinement rounds of 6, the 10-seed check (9 new runs; seed 10001 is reused) and 10 λ runs: 48 `mg_op2` + 10 `mg_run`, about 1.9 CPU-hours and 10 minutes;
  - three refinement rounds and one retarget (10 more `mg_op2`): about 2.5 CPU-hours and 15 minutes;
  - the 8-round cap reached by bracket shifts alone, with two retargets: at most about 245 `mg_op2`, about 9 CPU-hours and 26 minutes; about twice that if F3a then runs its own rounds.
  - All nine orders: about 17–23 CPU-hours in the first two cases, up to about 84 at the cap without F3a. α = 0.1 and 0.2 are untimed. Most of the node is idle in Stage 3 (at most 27 of 64 cores), so wall time, not CPU time, sets the schedule: one order per job fits the `short` partition's 4 hours even at the cap.

---

## Code and tests

### TD6. λ chosen per run instead of once per α

- **Status:** in progress (2026-12-17): the tool is done; using it is part of OP1. **Owner:** Claude. **Resolve by:** PL1.
- **Context:**
  - Plan §5.3: "λ chosen once per α on the fault-free validation split, then fixed".
  - `mg_run` with `lambda = auto` chooses λ for every run, i.e. per (α, seed). In TK1 runs the choice ranged from 1e-14 to 100 across configs.
- **Why it matters:** λ per seed adds a per-seed tuning step that the plan excluded, and makes runs less comparable.
- **Done (2026-12-17):** `tasks/mackey_glass/mg_pick_lambda.py`.
  - It takes the `lambda = auto` runs of the calibration seeds of one config and pools them: for each λ, the mean over seeds of the squared validation NRMSE.
  - It prints the per-seed table and the line `lambda = <value>` for the config.
  - It refuses runs of different configs, fixed-λ runs and repeated seeds, and warns when the choice is at the grid edge.
  - Tested on TK1c seeds 1–4: it chose 1e-2, and two of the four seeds would have chosen that alone. A run with the printed value reports `"lambda_mode": "fixed"`.
- **Remaining:** in OP1, run it for each calibrated config and write the value in. PL1 and MS1 then use fixed λ. The pooling rule (mean squared NRMSE) is Claude's choice and is listed in TD5.

### TD8. Checking the α pairing after calibration

- **Status:** in progress (2026-12-17): the fingerprint is recorded and tested; the check in the analysis code is left. **Owner:** Claude. **Resolve by:** MS1.
- **Context:**
  - Comparisons between orders are paired: the same seed gives the same weights and fault order at every α (metrics document §1).
  - FP1 checked this by the W/W_in hash, and found W independent of α because `spectral_radius` was equal.
  - After OP1, each α has its own `spectral_radius`, so W differs across α by a scale factor and the hashes differ, even though the pairing is intact.
- **Done (2026-12-17):**
  - From SPIRES's source: it draws W₀ from the weight seed, stores W = (spectral_radius / ρ(W₀)) W₀, and keeps W_in raw, applying `input_strength` at each step.
  - `hr_build` now also computes `shape_hash`: a hash of the sign of every W entry, then of raw W_in. `mg_run` and `mg_op2` write it as `reservoir_shape_hash`.
  - New test FP1i, at harness level. Same seed at α = 1 with `spectral_radius` 0.9 and `input_strength` 0.7, against α = 0.5 with 0.5 and 0.3:
    - W equals (0.9/0.5)·W′ to 4.4e-16, with the same zeros;
    - raw W_in is bitwise equal;
    - the full hash differs and the shape hash is equal;
    - another seed's shape hash differs.
  - FP1i at run level, on `mg_run` JSON with `fp1_a10_cal.cfg`: same dropped order and shape hash, different full hash.
  - All FP1 checks pass.
- **Remaining:** when the analysis code exists, check that `reservoir_shape_hash` is equal across α for each seed before pairing runs.

### TD10. OP2 memory for long runs

- **Status:** open. **Owner:** Claude. **Resolve by:** before OP2 on cart-pole (and N-MNIST).
- **Context:**
  - `mg_op2` logs the input current and spikes of every neuron at every step of the golden run, two (washout + train) × N arrays.
  - That was about 100 MB at the old Mackey-Glass defaults (15,120 × 400 × 2 doubles). With the 20 000-step training window (2026-12-22) it is about 160 MB (25 120 × 400 × 2 × 8 bytes), about 1 GB for 6 parallel jobs: still fine for OP1 on the laptop.
  - Cart-pole golden runs are of order 10⁶ steps (plan §5.7): about 6 GB per process, which won't fit when running several in parallel.
- **Constraint:** the replay must see each neuron's exact double-precision input to reproduce its spikes bitwise (the H3 check), so storing the log at lower precision is not an option.
- **Options:**
  - (a) Run the golden reservoir several times, logging only one batch of neurons each time (the run is deterministic), and replay that batch. Memory falls by the number of batches; time rises by one golden run per batch.
  - (b) Write the log to disk and read it back one neuron at a time.
- (a) is the simpler correct design.

### TD16. Small code issues

- **Status:** in progress. **Owner:** Claude; the user for `readout_input`. **Resolve by:** any time; none affects results.
- **`readout_input`** (`tasks/mackey_glass/mg_task.c`): an opt-in key that adds the current input as a readout feature. The user decided against using it (2026-12-17). It is off by default and unused. **User's call:** remove it, or keep it for a robustness variant; say which in the plan.
- **`hr_kv_num`: done (2026-12-17).** It calls `exit(2)` when a value is not a number, while the other config functions return -1. Kept as is, since every caller is a command-line tool for which exit status 2 means "bad config"; now documented in `harness.h`, with a warning not to call it from code that must survive a bad config.
- **LF1 and LF6/LF9 drivers** (`tests/linear_model/`) were written before the harness. They have their own RNG and hash code and use synthetic operating points (75% active, γ ~ U[0.05, 0.3], r ~ U[0.02, 0.2]). Optional: rerun LF1 and LF6 with OP2-measured (γ, r) once calibrated configs exist (`handoffs/HANDOFF_general_simulations.md` lists this), and port them to the harness at that time.

---

## Documents and housekeeping

### TD13. TK1a's criterion needs a bounded horizon

- **Status:** open. **Owner:** user (the plan's wording). **Resolve by:** PR1.
- **Context:**
  - Plan TK1: "The series matches a reference integration … to 10⁻⁶".
  - Mackey-Glass is chaotic: separations grow at about 0.006 per time unit (measured 0.0061, consistent with the literature). Two correct integrators agree to 10⁻⁶ only up to t ≈ 2700–2900, while one run uses about 25,000 time units.
  - TK1a was judged over t ∈ [0, 1000] (and passed at 1.2e-10).
- **Resolving it means:** amend the plan to state the horizon: "to 10⁻⁶ over the first 1000 time units, plus a self-convergence order ≥ 2.5". These are the checks actually run.

### TD14. The plan and the metrics document have fallen behind the findings

- **Status:** in progress (updated 2026-12-22). **Owner:** Claude drafts, user approves. **Resolve by:** PR1, since the pre-registration should rest on current text.
- **Where it stands:** done: plan §5.2 (ε_L), plan §5.3 (summer generator, input, lengths, readout), the metrics NRMSE section and "Where α enters", plan §5.1 and §9 for L = 1024, the mean-level switch and WO1. Still open, from the list below:
  - metrics "Effective recurrent gain" (γ = 0 below threshold; TD1);
  - metrics "Output-level shift" (TD19, drafted);
  - plan TK1 wording (TD13, TD3);
  - plan Phase 1 (LF6's outcome, LF1's report);
  - plan §7 (TD15, drafted);
  - plan §9 Mackey-Glass gate "NRMSE ≤ 0.1" (TD3, R1).
- **Items:**
  - **Plan §5.2** says that with the operating point matched, "differences in M(α) come only from ε_L and the spread of γ". LF1 showed that at a matched g·G_DC, ε_L cancels exactly from the state-level shift δ*: G_DC scales out (`RESULTS.md`, LF1). So the α-dependence of the prediction comes from the measured (r, γ) and the readout, not from ε_L directly. The sentence should be corrected; this is also worth a sentence in the thesis.
  - **Metrics document, "Effective recurrent gain":** "neurons far below threshold have γ_j = 0". Neurons near but below threshold have γ > 0 (TD1).
  - **Metrics document, "Output-level shift":** the direct channel uses x̄_S, the free-potential mean; with a post-reset readout it should be the readout state's golden mean (TD19, with drafted text).
  - **Plan §5.3** points to the summer generator for reuse "after fixing its delay interpolation if needed". It was wrong in all three delayed values and used other parameters (`RESULTS.md`, TK1); the text should say it was replaced.
  - **Plan TK1 and §5.3:** the λ, input and series-start choices (TD5, TD6) and the bounded horizon (TD13).
  - **Plan Phase 1:** LF6's outcome (fail, per seed) and LF1's ε_L report.
  - **Plan §7** (layout): see TD15.
- **Drafts for plan §5.2 and §5.3 (Claude, 2026-12-22, at the user's request). APPLIED to the plan 2026-12-22 (user: "Yes, apply the drafts to the plan").** This settles the items above on plan §5.2 (ε_L), plan §5.3 (summer generator) and the §5.3 half of "Plan TK1 and §5.3". Still open from that item: TK1's own wording (TD13, TD3). The drafts supersede TD5's draft of §5.3's second bullet (folded in below, with the washout length stated). Kept below as applied.

  **§5.2, the paragraph after "Decision D1"**, replacing it whole:

  > Changing α changes three things at once: the DC gain $G_{\mathrm{DC}}$ (Section 5.1), the effective recurrent gain $g$ (through each neuron's γ), and the memory kernel. Only the last is the object of study. Option (b) holds the first two fixed, so H1 asks: *at the same activity and the same distance to instability, is a fractional memory kernel less fault-tolerant?* It also makes H2 a sharp test. With $g_0 G_{\mathrm{DC}}$ matched, the truncation leak $\varepsilon_L$ cancels exactly from the predicted state-level shift $\delta^*_L(\mathcal{S})$. In LF1, a linear reservoir given the same operating point at every α had the same $\delta^*$ at every α and at both L, to 7 printed digits (`RESULTS.md`, LF1). So differences in $M(\alpha)$ come from the measured operating point, meaning the rates and the spread of γ, which calibration does not equalize, and from the readout. They do not come from $\varepsilon_L$ directly.

  **§5.3, Mackey-Glass**, replacing the three bullets:

  > - Series: $\tau_{\mathrm{MG}} = 17$, $a = 0.2$, $b = 0.1$, exponent 10. Generated by `tasks/mackey_glass/mg.c`: fixed-step RK4 at step 0.01, with cubic Hermite interpolation for the delayed value at the midpoint. It starts from a constant pre-history drawn per seed from the task stream, $U[0.5, 1.3]$, and discards the first 1000 time units (DEBT TD5, provisional). TK1a checks it against a `scipy` method-of-steps reference: within $1.2\times10^{-10}$ over the first 1000 time units, with self-convergence order 2.93. The series is chaotic, so agreement with any reference holds only over a bounded time (TD13). The summer-project generator (`summer-GRA-research/code/faulty_mackey_glass_prediction/`) was reviewed and not reused: it read the delayed value at the wrong time points and used other parameters (`RESULTS.md`, TK1).
  > - One input channel, $u_n = \tanh(x_n - 1)$ (Jaeger 2001, §6.1; the standard shift for this benchmark, Wringe et al. 2025, eq. 13), so the input carries no large DC component that would act as a per-neuron bias. Target $x_{n+6}$, untransformed. The 6-step horizon is the usual one for direct prediction of this series [citation to verify]. The reservoir-computing benchmark's 84-step free run (Jaeger 2001, §6.3.1) needs output feedback and is not used. Sampling step 1; washout $\max(5L, 5000)$ steps, 5120 at L = 1024 (at least the reservoir's memory, Wringe et al. §9.2); 10 000 training and 5 000 test steps (**D4**; lengths still proposed).
  > - Readout: ridge regression on post-reset $V$ with a bias column (D11). The input is not a readout feature (user, 2026-12-17). It is solved by SVD with a rounding-noise cutoff (TD7). λ is fixed once per calibrated configuration. On each calibration seed, the 80/20 split of the training window gives a validation NRMSE for each λ on the grid $10^{-14}$ to $10^{2}$, in factors of 10. The λ that minimizes the mean squared validation NRMSE over the 10 calibration seeds is then used for every seed and every fault level (`tasks/mackey_glass/mg_pick_lambda.py`; TD6; Section 5.2, Stage 2).

  **Metrics document, "Predicted mean shift (H2)", paragraph "Where α enters" (Claude, 2026-12-22, at the user's request). APPLIED 2026-12-22 (user: "Yes, apply the "Where α enters" paragraph"); compiles cleanly.** Kept below as applied. The current text says any α-dependence comes from the operating point and from ε_L. That holds for a fixed W, but the experiments scale W per α to match the loop gain, and then ε_L cancels (LF1). Replace the whole paragraph with:

  ```
  \paragraph{Where $\alpha$ enters.} With $\Delta t = 1$, the diagonal of $A_{\mathcal{U}\mathcal{U}} - \varepsilon_L\Id$ is $-(\tau_m^{-1} + \varepsilon_L) = -G_{\mathrm{DC}}^{-1}$, so $\varepsilon_L$ enters the shift only through the DC gain. For a fixed weight matrix $W$ and a fixed operating point $(r, \gamma)$, the shift therefore depends on $\alpha$ only through $\varepsilon_L$ (Section~\textit{Where the reservoir settles} of~\cite{theory}). The experiments do not fix $W$. Calibration sets the scale of $W$ at each $\alpha$ so that the loop gain $g_0 G_{\mathrm{DC}}$ matches a common target (simulation plan, Section~5.2). If $r$ and $\gamma$ were also the same at every $\alpha$, that scale would be proportional to $G_{\mathrm{DC}}^{-1}$, and $G_{\mathrm{DC}}$, and with it $\varepsilon_L$, would cancel from the shift exactly: for $W = W_0/G_{\mathrm{DC}}$,
  \[
  \delta^*_L(\mathcal{S}) = \big(-\Id + (W_0\,\mathrm{diag}(\gamma))_{\mathcal{U}\mathcal{U}}\big)^{-1} (W_0)_{\mathcal{U}\mathcal{S}}\; r_{\mathcal{S}}.
  \]
  A linear-reservoir test confirms this to 7 printed digits at every $\alpha$ and at $L = 256$ and $1024$ (test LF1 of the simulation plan). In the spiking reservoirs, $r$ and $\gamma$ differ between orders even at a matched loop gain. Any $\alpha$-dependence of the prediction therefore comes from the measured operating point $(r, \gamma)$, from the calibrated scale of $W$ that goes with it, and from the readout through $\Delta\bar y$ below, not from $\varepsilon_L$ on its own. This is why the prediction must use each order's own golden measurements.
  ```

  Derivation check (Claude): with W = W₀/G_DC, A_UU − ε_L Id = G_DC⁻¹(−Id + (W₀ diag γ)_UU) and W_US r_S = G_DC⁻¹ (W₀)_US r_S, so the two factors of G_DC cancel. This is the cancellation `RESULTS.md` LF1 states for the matched mode.

  **Metrics document, "Mackey-Glass prediction: NRMSE": APPLIED 2026-12-22 (user: "Yes, apply them"),** all three edits below. The document compiles cleanly (pdflatex, two passes, no undefined citations). The original drafting note follows. **(Claude, 2026-12-22, at the user's request; for approval, the document is not edited).** This supersedes TD5's one-sentence draft for the same paragraph: it adds the untransformed target, the second citation, the bibliography entries and the gate row. Bibliography details are from the user's Zotero library. Wringe et al.'s section and equation numbers are those of arXiv:2405.06561v2, the version read.

  *(1) Definition paragraph:* replace
  `the standard chaotic setting. The reservoir is driven by $x_n$ and the readout predicts $x_{n+h}$ for horizon $h$ \decide{prediction horizon $h$, sampling step, and train and test lengths}.`
  with
  `the standard chaotic setting. The reservoir is driven by $u_n = \tanh(x_n - 1)$, the shift used for this benchmark~\cite{jaeger2001,wringe2025}, so that the input carries no large constant component that would act as an extra bias. The readout predicts the untransformed $x_{n+h}$ with horizon $h = 6$, the usual horizon for direct prediction of this series \decide{citation for the 6-step horizon, to be verified; sampling step, and train and test lengths}.`

  *(2) Table of tasks, Mackey-Glass row, gate column:* replace
  `\decide{threshold, e.g.\ $\le 0.1$}`
  with
  `\decide{threshold. The example $\le 0.1$ assumed a 1-step horizon: at $h = 6$ the linear control reaches about 0.29 and persistence 0.82, so the threshold must be restated before calibration}`

  *(3) Bibliography,* two new entries after `orchard2015`:
  ```
  \bibitem{jaeger2001}
  H.~Jaeger,
  ``The `echo state' approach to analysing and training recurrent neural networks---with an erratum note,''
  GMD Report 148, GMD -- German National Research Center for Information Technology, Sankt Augustin, 2001.
  \href{https://doi.org/10.24406/publica-fhg-291111}{doi:10.24406/publica-fhg-291111}.

  \bibitem{wringe2025}
  C.~Wringe, M.~Trefzer and S.~Stepney,
  ``Reservoir computing benchmarks: a tutorial review and critique,''
  \emph{International Journal of Parallel, Emergent and Distributed Systems}, vol.~40, no.~4, pp.~313--351, 2025.
  \href{https://doi.org/10.1080/17445760.2025.2472211}{doi:10.1080/17445760.2025.2472211}.
  Section and equation numbers cited here are those of arXiv:2405.06561v2.
  ```

  **Not covered by these drafts, still stale elsewhere in the plan:** TK1's "to 10⁻⁶" and "beats NRMSE 0.1" (§6, Phase 0; TD13, TD3), and the Mackey-Glass gate "NRMSE ≤ 0.1" (§9; calibration handoff, review point R1).

### TD15. Folder housekeeping

- **Status:** in progress. **Owner:** Claude (files), user (approval of plan text, git). **Resolve by:** PR1.
- **`simulations/` in git: done by the user.** The first version of this entry (2026-12-17) said the folder was untracked. The user has since committed it, in `96c0ef5` ("Added ai chat logs, simulation code, technical docs"); 52 files are tracked.
- **`.gitignore`: done (2026-12-17, user request).** `simulations/dropout_verification/.gitignore` ignores `build/`, `results/`, `__pycache__/` and `*.pyc`, and vim swap files.
- **`README.md`: done (2026-12-17).** Requirements, build, provenance, layout, how to run one experiment run and how to fix λ per α, and a table of every test script with what it checks.
- **Handoffs in their own folder: done (2026-12-21, user request).** `HANDOFF.md` → `handoffs/HANDOFF_general_simulations.md`, `DECISIONS_HANDOFF.md` → `handoffs/HANDOFF_open_decisions.md`, new `handoffs/HANDOFF_regime_rule.md`, and `handoffs/README.md` as an index. References updated in README, GLOSSARY, this file, `harness/harness.h` (a comment) and the handoffs themselves. Past usage logs keep the old names, since they record what was true then. The layout draft below includes the folder.
- **Plan §7's layout: drafted, for the user to approve.** The plan is the user's document, so Claude has not edited it. Proposed replacement for the code block under "Layout":

```
README.md        build and run instructions, test table
Makefile         builds build/; embeds provenance (see "Data")
RESULTS.md (one entry per test ID), DEBT.md (deferred items),
SPIRES_BUGS.md, GLOSSARY.md
handoffs/        session handoffs for agents, HANDOFF_<purpose>.md
harness/         C: fresh reservoir per run, seed streams, configs, nested faults,
                 ridge readout (SVD), NRMSE, metadata (harness.*); OP2 by replay (op2.*);
                 OP3 stationarity (op3.*)
tasks/           mackey_glass/ (generator, task setup, mg_run, mg_op2, mg_pick_lambda.py);
                 nmnist/, cartpole/ to come
tests/spires/    SPIRES-level tests (H0, H1, T4–T6, A1, A2, A5, step 5, alloc)
tests/linear_model/  Phase 1 (LF1, LF6, LF9)
tests/tasks/     TK1, FP1, H5, H6, OP2/OP3 tooling, ridge numerics
analysis/        Python: S(f), f50, bootstrap, rankings, M(alpha) (numerics only)
figures/         pgfplots .tex sources and their .dat files
experiments/     one config per (task, alpha) and per robustness variant
build/, results/ generated, gitignored
```

  And in the "Data" paragraph, replace "git commit and dirty flag of SPIRES and `ms_research`, compiler flags" with: "the build's provenance (commits and dirty flags of SPIRES and of this folder's code, hashes of any uncommitted SPIRES diff, of the linked `libspires.a` and of the binary's sources; compiler flags; see the Makefile header), the reservoir hash and its scale-free pairing fingerprint".

---

## Resolved

### TD17. Work deferred on 2026-12-17

- **Status:** resolved (2026-12-18, Claude): all three parts done. **Owner:** Claude.
- **H6** (scalar step response): **done (2026-12-17).** `tests/tasks/h6_step_response.c` covers all six rows of plan Appendix A, not just the one T3 ran. All pass; `RESULTS.md`, H6.
- **OP3** (stationarity): **tool done (2026-12-17).**
  - `harness/op3.{h,c}`; `mg_op2` now reports it (`"op3"`, plus `"op3_sensitivity"` at 5 and 20 batches per half).
  - Checked on synthetic spikes with a known answer (`op3_unit.c`), and recomputed independently in numpy (`op3_check.py`), from `run_op2.sh`.
  - The plan's wording leaves three details open; the provisional choices are TD18.
  - Judged on calibrated configs in OP1.
- **δ*_L(S) and M(α): tool done (2026-12-18).** `analysis/mean_shift.py`, fed by `mg_run` (readout, mean post-reset V, optional W) and `mg_op2`. Checked: δ* against LF1's steady states (1.7e-13) and the whole chain on a linear reservoir (≤ 3.5e-4 against a 1% criterion); a spiking preview reported (`RESULTS.md`, "Mean-shift prediction tool"). Theory Section 9 read; its post-reset correction is implemented as an option. The open choices this exposed are the user's: **TD19**.
- **Ongoing (not part of this item):** run the tool on the calibrated configs; the PR1 ranking itself needs TD19, TD1 and TD9 decided.

### TD7. Ridge numerics at very small λ

- **Status:** resolved (2026-12-17, Claude). The readout is now solved by SVD, with rounding-noise directions given zero weight; checked on the real feature matrices.
- **The problem:** `hr_ridge` solved the normal equations (Xc'Xc + λI) W = Xc'Y by Cholesky, which squares the condition number of the features.
- **What the check found** (`tests/tasks/run_ridge_numerics.sh`; the three TK1c configs, seed 1, every λ of `mg_run`'s grid against a numpy SVD solve on the same features):
  - Spiking reservoirs, with and without the input feature: wherever Cholesky ran, predictions agreed to 2e-11 of std(y), and the same λ was chosen. Cholesky refused λ ≤ 1e-13; those λ would not have been chosen anyway.
  - The linear control, whose features are nearly low-rank (about 20 significant directions of 400): Cholesky refused λ ≤ 1e-12 and was off by up to 5e-5 std(y) at 1e-11. `mg_run` therefore chose 1e-11 where the true best on the grid is 1e-14.
  - Correction to this entry's first version: it said the readout-with-input variant had chosen 1e-14. For the fixed TK1c configs it chose 0.1; the 1e-14 must have come from one of the earlier scan configurations, which can't be checked now.
- **The fix:**
  - `hr_ridge_path` (`harness/harness.c`) solves every λ of a grid from one LAPACK SVD (`dgesdd`); `hr_ridge` is the one-λ case. `mg_run`'s λ selection uses it.
  - Singular values below max(T, F)·ε·s_max are treated as zero for every λ: they are rounding noise. Without this cut, a first SVD version gave a zero feature column weight 7.6e-10 at λ = 1e-6 (found by `tk1_ridge_check.py`, which then agreed only to 5.3e-10).
  - On the spiking features, the no-cut solution at λ = 1e-14 puts 44% of the weight's norm on null directions. That weight is invisible without faults, but acts as soon as faults wake a silent neuron.
- **After the fix:**
  - The ridge numerics check passes on all three configs: same λ chosen, predictions within 6e-14 (spiking) and 1.2e-8 (linear) of std(y), no weight on null directions.
  - TK1's ridge check: 3.4e-12 at λ = 1e-6.
  - The spiking TK1c results are unchanged to the printed digits (NRMSE 0.5363 and 0.0679).
  - The linear control's NRMSE changed from 0.060 to 0.045 (λ 1e-14, now at the grid edge).
- **Limitation:** on the linear control, the null-weight criterion's tolerance has to follow the subspace perturbation bound (7.6e-4 there). The no-cut solution's null weight (7.3e-4) falls under it, so there that criterion can't tell the fix from no fix. On the spiking configs it can (tolerance 1e-10).
- **Watch out: this might come back to bite us** (noted at the user's request, 2026-12-17; left as resolved by the user's choice).
  - On nearly redundant features, like the linear control's, nothing pass/fail verifies that the readout puts no weight on silent or redundant neurons. Criterion 3 passes there, but would also have passed without the fix.
  - The only evidence is reported, not judged: the harness's weights differ from numpy's by 2.9e-7 at λ = 1e-14, against an expected ~7e-4 without the fix.
  - If calibrated spiking configs turn out nearly redundant too, the same blind spot applies to them, and it would show up under faults, when silent neurons wake.
  - Remedy if needed: make that weight comparison a pass/fail criterion in `ridge_numerics_check.py`.
- **Ongoing:** run `run_ridge_numerics.sh` on the calibrated configs in OP1. Their λ may also land at the grid edge; whether the grid should extend is TD5's λ row.

### TD11. "SPIRES dirty" is always yes

- **Status:** resolved (2026-12-17, Claude): options (b) and (c). Option (a), untracking `lib/libspires.a`, is still available to the user but no longer needed.
- **The problem:** `lib/libspires.a` is tracked in `spires-rl-1.0` and changes on every rebuild, so the SPIRES dirty flag was always "yes". The `ms_research` flag had the same flaw, since logs and notes change constantly.
- **The fix** (Makefile; reported in every run's `"meta"`):
  - `spires_dirty` ignores `lib/libspires.a`;
  - `spires_diff_sha` hashes any uncommitted SPIRES source diff, or says "none";
  - `spires_lib_sha` hashes the `libspires.a` actually linked;
  - `ms_research_dirty` looks only at this folder's code (`harness/`, `tasks/`, `tests/`, `Makefile`), untracked files included;
  - `src_sha` hashes the `.c`/`.h` files the binary was compiled from.
  - Binaries now also rebuild when the Makefile changes.
- **Checked:** with SPIRES at `fc80df2` and only the rebuilt library modified, the JSON reads `spires_dirty: "no"` and `spires_diff_sha: "none"`. `spires_lib_sha` equals `sha256sum lib/libspires.a`. `src_sha` for `mg_run` equals the hash recomputed by hand from its sources.
