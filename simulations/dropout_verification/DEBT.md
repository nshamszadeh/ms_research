# Deferred items (technical debt)

Things that do not block the current step but must be dealt with later: undecided questions, shortcuts in the code, documents that have fallen behind the results, and design choices made provisionally. Each entry says why it exists, what resolving it means, and the latest point by which it must be resolved.

- **Started:** 2026-12-17 by Claude, at the user's request. Update it whenever an item is added, changes or is resolved.
- **Not tracked here:**
  - SPIRES defects: `SPIRES_BUGS.md`.
  - Test outcomes: `RESULTS.md`.
  - The plan's own decision list D1–D15: `simulation_plan.md` §9. Entries here point to those when they are involved.
- **Status values:** open; decided (with the date and the decision; work may remain); resolved (with the date and how). Resolved entries stay in the file, moved to the end.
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
| TD3 | TK1c and the Mackey-Glass gate threshold must be rechecked on the calibrated α = 1 config | test | Claude | end of OP1 | decided |
| TD4 | With the plan's readout, NRMSE can far exceed 1 under faults, so S(f) ≫ 1 and f₅₀ may fall below the first grid point | decision | user | PL1 | open |
| TD5 | Mackey-Glass task choices made provisionally by Claude (input encoding, series start, lengths, λ grid) | decision | user | PR1 | open |
| TD6 | λ is chosen per run; the plan says once per α, then fixed | code | Claude | PL1 | open |
| TD7 | The ridge solve uses normal equations; λ sometimes lands at 1e-11 to 1e-14 | code | Claude | PL1 | open |
| TD8 | The pairing of α by W can no longer be checked by hash once `spectral_radius` differs per α | code | Claude | MS1 | open |
| TD9 | OP2 policy for flagged neurons, and γ > 0 for silent neurons | decision | user | PR1 | open |
| TD10 | OP2 keeps whole-run logs in memory; too large for cart-pole | code | Claude | OP2 for cart-pole | open |
| TD11 | The "SPIRES dirty" flag in run JSON is always "yes", because of `lib/libspires.a` | code | Claude (user for git) | PL1 | open |
| TD12 | Platform for the main-sweep phase (D15) and the ORCA H1 rerun | decision | user | the 50-seed OP2 runs for PR1 | open |
| TD13 | TK1a's criterion needs a bounded horizon in the plan's wording | docs | user | PR1 | open |
| TD14 | The plan and the metrics document have fallen behind the findings | docs | Claude drafts, user approves | PR1 | open |
| TD15 | Folder housekeeping: no README, plan §7 layout out of date, `simulations/` untracked (.gitignore added 2026-12-17) | docs, git | Claude / user | before the user commits `simulations/` | open |
| TD16 | Small code issues: the unused `readout_input` key, `hr_kv_num` exits, LF1/LF6 predate the harness | code | Claude | any time | open |
| TD17 | Work deferred this session: H6 file, OP3, δ*_L(S) and M(α) | work | Claude | OP1 to PR1 | open |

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
- **Context:**
  - TK1c ("a fault-free α = 1 reservoir beats NRMSE 0.1") failed: 24 untuned configurations reached 0.33–0.71, against 0.06 for a linear reservoir and 0.146 for persistence.
  - None of them was near OP1's operating point: 23% of neurons were in the activity band against the 70% target, and g₀·G_DC was 0.31 against 0.8.
- **Work remaining:**
  - Replace `tests/tasks/tk1c_states.cfg`, which holds untuned values, with the calibrated α = 1 config, and rerun `run_tk1.sh`.
  - If it still fails, the gate threshold for Mackey-Glass (metrics document, proposed NRMSE ≤ 0.1, "check against TK1/TK2 sanity numbers first") needs a decision before GT1.
- **Until then:** `run_tk1.sh` exits with a failure on every run; that is expected.

### TD4. Fault-metric behaviour with the plan's readout

- **Status:** open. **Owner:** user. **Resolve by:** the PL1 pilot, which is when the f grid and seed counts are set.
- **Context:** in a one-seed preview on the untuned TK1c config (`RESULTS.md`, TK1, "Preview of the fault protocol"):
  - NRMSE went from 0.54 (f = 0) to 0.80 (f = 0.05), 3.99 (f = 0.1) and 11.8 (f = 1).
  - The frozen readout turns the survivors' mean shift into a large output bias.
  - So S(f) reached about 24, and S = 0.5 was crossed just below f = 0.05, the first grid point.
- **Why it matters:**
  - If this persists at calibrated configs, f₅₀ is resolved only as "< 0.05" for many seeds. The grid's step (5 points, 20 neurons) is then too coarse to rank the orders.
  - The metrics document assumes S(f) roughly between 0 and 1 (floor NRMSE = 1); values of 20 or more make seed means dominated by a few large values.
  - Plan D13 only covers the opposite case, S staying below 0.5 at f = 0.40.
- **Options, if needed after OP1:**
  - A finer grid at low f (for example 0.01 steps up to 0.1).
  - A robust summary (median over seeds, or f₅₀ with censoring).
  - Report S unclipped and note it.
- **Note:** this is also exactly the mean-shift mechanism H2 is about, so it is a finding as well as a measurement problem.

### TD5. Mackey-Glass task choices made provisionally

- **Status:** open. **Owner:** user. **Resolve by:** PR1, since these are part of what gets pre-registered.
- **Context:**
  - D4 (metrics document; plan §5.3) leaves the horizon, sampling and lengths open, with proposals.
  - Writing `mg_task.c` required concrete values. Claude used the plan's proposals where they exist and chose the rest.
  - None was explicitly approved.
- **The choices** (all config keys, defaults in `tasks/mackey_glass/mg_task.h`):

| Choice | Value used | Source |
|---|---|---|
| Horizon, sampling step | h = 1, one sample per time unit | plan proposal |
| Washout, train, test | max(5L, 5000) = 5120 at L = 1024; 10,000; 5,000 | plan proposal |
| Input encoding | u_n = x_n, raw (mean about 0.93, std about 0.23), no centring or scaling | Claude; plan says only "one input channel" |
| Series start per seed | constant pre-history x_hist ~ U[0.5, 1.3] from the task stream, first 1000 time units discarded | Claude; plan §5.5 says only that the task stream sets the "Mackey-Glass start" |
| Integration | RK4, h = 0.01, Hermite midpoint delay | Claude; plan says "RK4" |
| Evaluation segment | after each fault level: reset, washout on the segment before the test window, then test; P(0) is measured the same way | Claude, following plan §5.4 |
| λ selection | 80/20 split of the training window, grid 1e-14…1e2 in factors of 10 | Claude; see TD6 |

- **Why the input encoding matters most:** a raw input with mean 0.93 is a DC drive of input_strength·W_in·0.93, so it interacts with the bias in calibration. Centring the input would separate the two (bias sets activity, input_strength sets fluctuation).
- **Resolving it means:** the user confirms or changes each row; the confirmed values go into the plan (D4) and into the calibrated config files.

### TD9. OP2 policy for flagged neurons and silent neurons with γ > 0

- **Status:** open. **Owner:** user. **Resolve by:** PR1, since M(α) uses γ.
- **Context:**
  - OP2 flags an active neuron when its γ estimates at h/2, h and 2h differ by more than 10% (flag 1), or when slope(h) = 0 (flag 2). In the TK1c config, 25 of 196 active neurons were flagged.
  - The plan says "otherwise flag the neuron" and sets an acceptance target (≥ 80% unflagged), but not what γ a flagged neuron gets in g₀ and M(α).
  - The code currently uses slope(h)/G_DC for every neuron, flagged or not, and includes silent neurons whose γ > 0 (TD1).
- **Options for flagged neurons:** keep slope(h) (current); use the median of the three; set to 0; or exclude the neuron from g₀ and M(α).
- **Resolving it means:** a rule stated in the plan before PR1, implemented in `op2.c`.

### TD12. Platform for the main-sweep phase, and the ORCA H1 rerun

- **Status:** open (plan D15). **Owner:** user. **Resolve by:** before the 50-seed OP2 runs that feed the pre-registered ranking.
- **Context:**
  - Results are bitwise reproducible per machine and build only, and plan §5.7 requires one platform per experiment phase, with "MS1 with its MX4 and OP2 runs" as one phase.
  - OP1 itself can run on the laptop (Claude's recommendation, 2026-12-17; not confirmed by the user), because its product is a config file of parameter values.
  - But the OP2 measurements used for H2's pre-registered ranking belong to the main-sweep phase, so they must run on whatever platform MS1 uses.
  - Cart-pole at L = 1024 is about 260 h on the laptop, so ORCA is the proposed main-sweep platform. It is untested: SPIRES is not built there, and H1 (determinism and throughput) has not been run there.
- **Resolving it means:** decide the MS1 platform. If it is ORCA, Claude writes the Slurm script for `run_h1.sh`, the user submits it, and H1 must pass there before any ORCA result is used.

---

## Code and tests

### TD6. λ chosen per run instead of once per α

- **Status:** open. **Owner:** Claude. **Resolve by:** PL1.
- **Context:**
  - Plan §5.3: "λ chosen once per α on the fault-free validation split, then fixed".
  - `mg_run` with `lambda = auto` chooses λ for every run, i.e. per (α, seed). In TK1 runs the choice ranged from 1e-14 to 100 across configs.
- **Why it matters:** λ per seed adds a per-seed tuning step that the plan excluded, and makes runs less comparable.
- **Resolving it means:**
  - Add a λ-selection step to OP1: choose λ on the fault-free validation split, pooled over the calibration seeds.
  - Write it into each calibrated config as `lambda = <value>`.
  - Use fixed λ in PL1 and MS1. `mg_run` already accepts a fixed λ.

### TD7. Ridge numerics at very small λ

- **Status:** open. **Owner:** Claude. **Resolve by:** PL1, or earlier if calibrated configs pick λ < 1e-8.
- **Context:**
  - `hr_ridge` (`harness/harness.c`) centres the features and solves the normal equations (Xc'Xc + λI) W = Xc'Y by Cholesky (`dposv`).
  - That squares the condition number. With 400 strongly correlated post-reset V features, small λ is numerically delicate.
  - The validation picked λ = 1e-14 (the grid edge, readout-with-input variant) and 1e-11 (linear control).
  - The independent check (`tk1_ridge_check.py`) agreed to 3.4e-12 at λ = 1e-6, but only on a small, well-conditioned problem (40 features).
- **Resolving it means:** if calibrated configs choose λ below about 1e-8, check the solution against an SVD- or QR-based solve on the real feature matrix, and switch `hr_ridge` to that if they differ materially. Or restrict the λ grid and record why.

### TD8. Checking the α pairing after calibration

- **Status:** open. **Owner:** Claude. **Resolve by:** MS1.
- **Context:**
  - Comparisons between orders are paired: the same seed gives the same weights and fault order at every α (metrics document §1).
  - FP1 checked this by the W/W_in hash, and found W independent of α because `spectral_radius` was equal.
  - After OP1, each α has its own `spectral_radius`, so W differs across α by a scale factor and the hashes differ, even though the pairing is intact.
- **Resolving it means:** record a scale-free fingerprint in each run's JSON, for example a hash of the sparsity pattern and signs of W and of raw W_in. Check in the analysis that it is equal across α for each seed. Extend FP1 to cover calibrated configs.

### TD10. OP2 memory for long runs

- **Status:** open. **Owner:** Claude. **Resolve by:** before OP2 on cart-pole (and N-MNIST).
- **Context:**
  - `mg_op2` logs the input current and spikes of every neuron at every step of the golden run, two (washout + train) × N arrays.
  - That is about 100 MB at the Mackey-Glass defaults (15,120 × 400 × 2 doubles).
  - Cart-pole golden runs are of order 10⁶ steps (plan §5.7): about 6 GB per process, which won't fit when running several in parallel.
- **Constraint:** the replay must see each neuron's exact double-precision input to reproduce its spikes bitwise (the H3 check), so storing the log at lower precision is not an option.
- **Options:**
  - (a) Run the golden reservoir several times, logging only one batch of neurons each time (the run is deterministic), and replay that batch. Memory falls by the number of batches; time rises by one golden run per batch.
  - (b) Write the log to disk and read it back one neuron at a time.
- (a) is the simpler correct design.

### TD11. "SPIRES dirty" is always yes

- **Status:** open. **Owner:** Claude (Makefile); user (git). **Resolve by:** PL1, the first runs whose provenance matters.
- **Context:**
  - The Makefile embeds SPIRES's commit and a dirty flag into every binary, and the run JSON reports them (plan §7).
  - `lib/libspires.a` is tracked in `spires-rl-1.0` and changes on every rebuild (HANDOFF, Housekeeping), so the flag is always "yes" and carries no information.
- **Options:**
  - (a) The user stops tracking `lib/libspires.a` (it's a build product).
  - (b) Compute the flag ignoring that file.
  - (c) Additionally record a hash of `libspires.a` and of the SPIRES source diff in the JSON.
  - (c) is the most robust and can be combined with (a) or (b).

### TD16. Small code issues

- **Status:** open. **Owner:** Claude. **Resolve by:** any time; none affects results.
- **`readout_input`** (`tasks/mackey_glass/mg_task.c`): an opt-in key that adds the current input as a readout feature. The user decided against it (2026-12-17). It is off by default and unused. Remove it, or keep it for a robustness variant; say which in the plan.
- **`hr_kv_num`** (`harness/harness.c`) calls `exit(2)` when a value is not a number, while the other config functions return -1. Harmless in command-line tools, but undocumented in `harness.h`. Make it return an error, or document it.
- **LF1 and LF6/LF9 drivers** (`tests/linear_model/`) were written before the harness. They have their own RNG and hash code and use synthetic operating points (75% active, γ ~ U[0.05, 0.3], r ~ U[0.02, 0.2]). Optional: rerun LF1 and LF6 with OP2-measured (γ, r) once calibrated configs exist (HANDOFF lists this), and port them to the harness at that time.

### TD17. Work deferred this session

- **Status:** open. **Owner:** Claude. **Resolve by:** as listed.
- **H6** (scalar step response): passed as T3 on 2026-12-01, but never saved as a test file (plan Phase 0). Small. Any time.
- **OP3** (stationarity): each neuron's rate in the two halves of the window must agree within 3 batch-means standard errors for ≥ 90% of neurons. The data are in `mg_op2`'s logs already. With OP1.
- **δ*_L(S) and M(α)** for the pre-registered ranking: need the frozen readout (W_out, x̄_S, σ_y) and D11's post-reset correction (theory Section 9, which Claude has not yet read). By PR1.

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

- **Status:** open. **Owner:** Claude drafts, user approves. **Resolve by:** PR1, since the pre-registration should rest on current text.
- **Items:**
  - **Plan §5.2** says that with the operating point matched, "differences in M(α) come only from ε_L and the spread of γ". LF1 showed that at a matched g·G_DC, ε_L cancels exactly from the state-level shift δ*: G_DC scales out (`RESULTS.md`, LF1). So the α-dependence of the prediction comes from the measured (r, γ) and the readout, not from ε_L directly. The sentence should be corrected; this is also worth a sentence in the thesis.
  - **Metrics document, "Effective recurrent gain":** "neurons far below threshold have γ_j = 0". Neurons near but below threshold have γ > 0 (TD1).
  - **Plan §5.3** points to the summer generator for reuse "after fixing its delay interpolation if needed". It was wrong in all three delayed values and used other parameters (`RESULTS.md`, TK1); the text should say it was replaced.
  - **Plan TK1 and §5.3:** the λ, input and series-start choices (TD5, TD6) and the bounded horizon (TD13).
  - **Plan Phase 1:** LF6's outcome (fail, per seed) and LF1's ε_L report.
  - **Plan §7** (layout): see TD15.

### TD15. Folder housekeeping

- **Status:** open. **Owner:** Claude (files), user (git). **Resolve by:** before the user commits `simulations/`.
- **The entire `ms_research/simulations/` folder is untracked in git** (`git status` on 2026-12-17: `?? simulations/`). That includes the harness, all tests and these notes. Until the user commits it, a lost or overwritten working tree loses all of it. The same holds for the plan's latest edits, the A1/A2/A5 spec, the FPGA design log and the logs since 2026-12-02. (Claude never commits; HANDOFF, Rules.)
- **`.gitignore`: done (2026-12-17, user request; not committed).** `simulations/dropout_verification/.gitignore` ignores `build/`, `results/`, `__pycache__/` and `*.pyc`, and vim swap files. Checked with `git status` and `git check-ignore`: what remains visible is 52 sources, configs and documents, with no binaries or bytecode.
- **No `README.md`** with build and run instructions (plan §7 lists one). Today that information is spread over the Makefile header, the test headers and HANDOFF.
- **Plan §7's layout is out of date.** It lists `tests/spires/` only. The folder now also has:
  - `tests/linear_model/` (Phase 1);
  - `tests/tasks/` (TK1, FP1, H5, OP2 checks);
  - `harness/op2.{h,c}`;
  - `tasks/mackey_glass/mg_task.{h,c}`;
  - `DEBT.md`.
- **Resolving it means:** Claude adds `README.md` and drafts the §7 update; the user commits.

---

## Resolved

(none yet)
