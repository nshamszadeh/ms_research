# Results

One entry per test ID (`simulation_plan.md`, Section 7): date, configuration, outcome (pass, fail, inconclusive, characterization), key numbers, and any discrepancy with the theory or the metrics document. Newest first. Test sources are in `tests/spires/` and `tests/tasks/` (Phase 0) and `tests/linear_model/` (Phase 1); each file's header has its build command. The harness and tasks build with `make` in this folder.

SPIRES state for all entries below: `spires-rl-1.0` at `fc80df2` (`811d1a0` plus the linear neuron, A1, A2 and A5, committed by the user on 2026-12-15). Built with `make CC=gcc` on the laptop, and on ORCA as described in the next entry.

---

## Configurable λ grid: known-answer tests pass on the laptop (2026-12-30)

**Tool change for the wider-λ re-scoring** (design: `ms_research/technical_documents/fault_theoretical_analysis/lambda_rescore_note.md`). User: "Yes, write the code change and run the laptop tests". **Outcome: all pass.** Nothing has been re-scored yet.

**Code:**
- task keys `lambda_lo` and `lambda_hi` (integer exponents, default −14 and 2, at most 32 values), read in `tasks/mackey_glass/mg_task.c`, `mg_task.h`;
- used by `mg_run.c` and `mg_memcheck.c`, which no longer hard-code the 17-point grid;
- the JSON gains `lambda_grid_exponents` only for a non-default grid;
- `ridge_numerics_dump` (TD7) keeps its own grid;
- new test script `tests/tasks/run_lambda_grid.sh`.

**Build:** as for the memory-check tool, against SPIRES fc80df2 built in the session scratchpad (the laptop's tracked `libspires.a` doesn't link with gcc). `build/mg_wo1` was relinked against it too.

**Checks** (`run_lambda_grid.sh`, `memcheck_states.cfg`, seeds 1 and 2):
- **Defaults:**
  - no keys and explicit default keys give the same JSON, with no exponents key;
  - the grid is 17 values, 10⁻¹⁴ to 10².
- **Shared points:**
  - with `lambda_hi = 10`, `mg_run`'s first 17 validation values equal the default run's exactly, then 8 more follow;
  - the same holds for all three `mg_memcheck` readouts;
  - `mg_memcheck`'s V readout equals `mg_run`'s on the wide grid;
  - the exponents are recorded.
- **Top of the grid:** validation NRMSE 1.0000 at 10¹⁰, the largest on the grid: the readout is the constant prediction there, so the grid reaches underfitting.
- **Choice:**
  - `mg_run` picks the grid's argmin (10³ on seed 1), and the edge flag is correct;
  - `mg_pick_lambda.py` accepts the 25-point grid and picks the pooled argmin (10² over seeds 1 and 2).
- **Guards:** `lambda_lo` > `lambda_hi`, a non-integer exponent and 33 values are each refused, with exit 2 and no output.
- **Unchanged against the code before the change** (by hand, not in the script). `mg_run`, `mg_memcheck` and `mg_wo1` were built from ms_research HEAD d0697bd, extracted with `git archive` into the scratchpad. On the same config and seed, their JSON equals the new programs' default JSON, meta and wall time aside. Configs: `memcheck_states.cfg` for `mg_run` and `mg_memcheck`, `wo1_states.cfg` for `mg_wo1`.
- **`run_memcheck.sh` rerun:** all 16 checks pass.

**Test config's wide-grid curve, seed 1.** This is a test characterization, not a result; the knobs are the old probe point, P0. Validation NRMSE:
- 0.2107 at 10⁰, 0.2106 at 10¹, 0.2101 at 10², 0.2095 at 10³;
- then 0.2263 at 10⁴, 0.318 at 10⁵, 0.684 at 10⁶, and 1.000 at 10¹⁰.

So at this point the minimum is just above the old grid's top, 0.3% lower than at 10², and λ underfits from 10⁴ on.

---

## Stage 1's λ: at the grid's top edge for 95% of trials, because the grid never reaches a regularizing λ (2026-12-30)

**Read-only count on ORCA**, no new runs. User: "Yes, run the read-only lambda count on ORCA".
- **Script:** piped over ssh and kept in the session scratchpad as `memcheck/lambda_count.py`; nothing was written on ORCA.
- **What it read:** all 9 000 saved Stage 1 run JSONs (3 000 trials × 3 seeds) in `results/op1/mackey_glass{,_w1,_explore}/stage1/trials/`, pooled exactly as Stage 1 pools (`op1_lib.pooled_objective`).
- **Measured:** validation NRMSE at α = 1 only.

**Counts:**
- **Pooled λ at the top edge (10²):** 2 857 of 3 000 trials (95.2%). At the bottom edge (10⁻¹⁴): 29. Inside the grid: 114.
- **Per seed:** 8 183 of 9 000 seed runs have their own minimum at 10².
- **Among the best trials:** 14 of the best 15, 47 of 50, 94 of 100, 286 of 300 and 959 of 1 000.
- **By `input_strength` band:** the top-edge share is 77–99% in every band. It is 99.1% at 8–20 and 94–98% from 20 up.

**How much the edge costs.** The ratio v(10²)/v(10¹) is the pooled validation NRMSE at 10² divided by that at 10¹. Among top-edge trials in the best 1 000 its median is 0.9997 (minimum 0.9969). At the memory check's five points, each seed's whole curve is flat over the grid:
- P0, seed 10001: 0.2211 from 10⁻¹⁴ to 10¹, then 0.2209 at 10²;
- P20: 0.0939, then 0.0937;
- P320: 0.0764 at every λ.

The twin readouts are as flat: v(10²)/v(10¹) is 0.9991–1.0001 at all 15 runs. The drive readout's curve rises at 10² (1.001–1.024).

**What it shows:**
- **The flat curve is not a sign that λ is near its optimum.** Over 16 decades of λ the readout on V is effectively unregularized: the SVD solve's rounding-noise cut (TD7) does the only regularizing. λ only starts to act at 10².
- **Likely cause (not checked):** the post-reset V is not normalized, and at these drives its scale is large, so λ ≤ 10² is small next to the features' singular values squared.
- **So Stage 1's objective is, in effect, the unregularized validation error of every trial.** Whether a larger λ, in the range where it acts, would lower the errors or reorder the trials is unknown. The data in hand can't tell.
- **The twin-to-V ratio of about 2 in the memory check is unlikely to come from the λ grid at the λ values tested, since both curves are flat.** A larger λ could still change it.
- **Correction:** the λ paragraph of the entry below said that "a wider grid might lower the validation errors". It might, but the evidence here is that the whole grid sits below where λ acts, not that the error is still falling at its edge.
- **Not checked:** the bottom-edge trials (29) and the interior ones.

**What would settle it:** re-scoring some trials with a λ grid that reaches higher, for example up to 10⁸. That needs a small code change (the grid is fixed in `mg_run`; NLAM, LAM0) and new runs, so it isn't done here. Recorded in DEBT TD21 for the user.

---

## Memory check at α = 1: strong drive does not swamp the neuron's own memory (2026-12-30)

**Exploration, not calibration: nothing here is a reference or an OP1 result.** Design: `ms_research/technical_documents/fault_theoretical_analysis/memory_check_note.md`. User: "Yes, run the five commands on ORCA".

**Run**
- **Jobs:**
  - build 382471 (orcaga01, 8 s, exit 0): ms_research 693866d clean, SPIRES fc80df2 clean, `libspires.a` 4009b75c (the Stage 1 build's), rebuilt identically;
  - memory check 382472 (orcaga08, whole node, `short`, 47 s, exit 0), job script `~/research/memcheck/memcheck.sbatch` (sha1 a7dfd219), outside the clone.
- **Tests first, all pass on ORCA:** `run_memcheck.sh` (every check) and `test_memcheck_summary.py` (11 of 11). The test config's numbers equal the laptop's to all printed digits.
- **Runs:** `mg_memcheck` on the five Stage 1 trial configs, which were read only and not modified. Seeds 10001–10003, 15 runs, 19 s each, no failures.
- **Where:** `results/explore/mg_memcheck/` on ORCA (summary sha1 507483ea). Not copied to the laptop.
- **Measured:** validation NRMSE at α = 1 only.
- **Cross-check, every run passes:** each run's readout on V reproduces its trial's saved Stage 1 validation curve at every λ, and the reservoir hash. The reconstruction is exact: max difference 0 and no spike mismatches over 25 120 steps.

**Per point.** Median [quartiles] over active neurons, for seeds 10001 / 10002 / 10003. "Carried share" is the share of |carried part| in |carried| + |present drive| on steps without a spike. "Hit" is the fraction of real spikes the memoryless twin also fires. "Extra" is the twin's spikes with no real spike, as a fraction of real spikes. Validation NRMSE is each seed's own minimum over λ; the ratio is twin ÷ V.

| Point (`input_strength`) | rate | carried share | twin R² | hit | extra | val. NRMSE on V | twin ÷ V | drive ÷ V |
|---|---|---|---|---|---|---|---|---|
| P0 (2.5) | 0.149 / 0.147 / 0.140 | 0.66 / 0.66 / 0.65 | −0.12 / −0.11 / −0.06 | 0.33 / 0.33 / 0.31 | 0.06 / 0.06 / 0.06 | 0.221 / 0.225 / 0.226 | 1.69 / 1.72 / 1.61 | 1.39 / 1.44 / 1.38 |
| P20 (19.8) | 0.329 / 0.319 / 0.305 | 0.84 / 0.84 / 0.84 | −0.37 / −0.34 / −0.32 | 0.975 / 0.976 / 0.972 | 0.28 / 0.28 / 0.28 | 0.094 / 0.089 / 0.094 | 2.05 / 2.11 / 2.03 | 1.81 / 1.83 / 1.81 |
| P40 (38.9) | 0.373 / 0.355 / 0.349 | 0.85 / 0.85 / 0.84 | −0.32 / −0.35 / −0.32 | 0.992 / 0.993 / 0.991 | 0.30 / 0.32 / 0.29 | 0.086 / 0.074 / 0.085 | 2.05 / 2.19 / 2.01 | 1.95 / 2.04 / 1.90 |
| P80 (118) | 0.388 / 0.367 / 0.363 | 0.85 / 0.85 / 0.85 | −0.34 / −0.40 / −0.35 | 0.999 / 0.999 / 0.999 | 0.36 / 0.38 / 0.34 | 0.075 / 0.074 / 0.076 | 2.08 / 1.88 / 1.98 | 2.08 / 1.88 / 1.97 |
| P320 (317) | 0.367 / 0.353 / 0.354 | 0.85 / 0.86 / 0.85 | −0.37 / −0.42 / −0.38 | 1.000 / 1.000 / 1.000 | 0.36 / 0.45 / 0.38 | 0.076 / 0.075 / 0.072 | 2.06 / 1.85 / 1.98 | 2.06 / 2.03 / 2.15 |

- **Pooled** validation NRMSE (V / twin / drive):
  - P0: 0.224 / 0.374 / 0.314;
  - P20: 0.092 / 0.190 / 0.168;
  - P40: 0.082 / 0.170 / 0.160;
  - P80: 0.075 / 0.148 / 0.148;
  - P320: 0.075 / 0.147 / 0.155.

  The V values equal Stage 1's objective at each trial.
- **Mean steps since the last reset:** 9.5–11.4 at every point and seed.

**What it shows:**
- **The reading of 2026-12-29 is not supported for the readout.** It held that very strong drive swamps the neuron's own memory. At every point and every seed, the readout on the memoryless twin is 1.6–2.2 times worse than on the real potential. From P20 upward the ratio is 1.85–2.19, with no trend toward 1 as the drive grows. The carried share rises from 0.65–0.66 at P0 to 0.84–0.86 from P20 on, and stays flat across the plateau. Under the example rule in the note ("negligible if, on every seed, the twin's validation error is within 5% of the real one"), the neuron's memory is not negligible at any point on any seed. That rule was not adopted before the run, so this is a reading, not a verdict.
- **The spike times, though, are almost entirely set by the present drive at strong drive.** The twin fires 97–98% of the real spikes at P20, 99% at P40, 99.9% at P80, and 100% (rounded) at P320, against 31–33% at P0. So for what the neurons send to each other, they act nearly as threshold units there. What they keep, and the readout uses, is in the sub-threshold potential. The twin also fires 28–45% extra spikes: steps where the present drive crosses threshold but the carried part, which is negative, holds the real neuron below it.
- **Caution on the carried share (Claude's reading, not checked).** V has no lower bound. At strong drive, much of the carried part may be V climbing back from deep negative excursions, rather than a fine record of past input. The share is computed from magnitudes, so it doesn't separate the two. The readout comparison is the measure that bears on the task.

**New finding about Stage 1's objective: λ sits at the grid's top edge.** The pooled λ of the V readout is 10² at all five points. That is the largest value on the grid (10⁻¹⁴ … 10²). Because these curves equal Stage 1's, Stage 1's objective at these trials was taken at the top of the λ grid. The same holds for the twin readout. The drive readout's λ is inside the grid except at P0, where it is 10⁻¹⁴.
- **Likely cause, not checked:** the features are not normalized, and V grows with the drive, so a fixed λ penalizes relatively less at stronger drive.
- **Consequence:** a wider grid might lower the validation errors, and it could change the twin-to-V ratios and Stage 1's ranking of trials. Plan fallback F5 covers a pooled λ at the grid edge, but only from Stage 2 on; Stage 1 doesn't check it. Recorded in DEBT TD21 for the user.

---

## Memory-check tool: known-answer tests pass on the laptop (2026-12-30)

**Tool tests for the memory check at α = 1** (exploration, not calibration; design in `ms_research/technical_documents/fault_theoretical_analysis/memory_check_note.md`). User: "Yes, write the memory-check tool and run the laptop tests". **Outcome: all pass.** The check itself has not run at its five points.

**Code:**
- `tasks/mackey_glass/mg_memcheck.c` (new; Makefile target `build/mg_memcheck`);
- `analysis/memcheck_summary.py`;
- tests `tests/tasks/run_memcheck.sh` (configs `memcheck_states.cfg`, `memcheck_tau1.cfg`) and `tests/analysis/test_memcheck_summary.py`.

**Build:** the laptop's `spires-rl-1.0/lib/libspires.a` is now the copy tracked in the repository since the merge fefc27d. It was built elsewhere with clang's OpenMP and does not link with gcc (undefined `__kmpc_*`). So the tests were built against SPIRES fc80df2, extracted with `git archive` into the session scratchpad and built there with `make CC=gcc`. The SPIRES tree was not touched. `build/mg_run` was relinked against that build too. ms_research dirty (the new files).

**Checks, `run_memcheck.sh` (5 runs, seed 1):**
- **Reconstruction, exact.** V rebuilt from the logged currents with the α = 1 update equals SPIRES's V at every one of the 25 120 steps (washout and training window), at τ_m = 10 and τ_m = 1: max difference 0, spike mismatches 0. This confirms that at α = 1 the GL update is exactly V = (1 − 1/τ_m)·V_prev + I + b with reset.
- **Same readout as `mg_run`:** the readout on V has `mg_run`'s validation curve at every λ, and the same reservoir hash.
- **Zero-memory case (τ_m = 1, leak factor exactly 0):**
  - carried share 0 for all 228 active neurons;
  - twin R² 1;
  - the twin fires exactly the real spikes;
  - the twin readout's validation curve equals the V readout's (relative difference 0).
- **Repeat:** a second run of the same (config, seed) gives identical measures.
- **Guards:** α = 0.9, t_ref = 1, the linear neuron, a fixed λ and `readout_input` = 1 are each refused, with exit 2 and no output.
- **Summary:** `memcheck_summary.py` runs on the outputs.

**`test_memcheck_summary.py`:** 11 of 11 pass. They check:
- grouping and sorting;
- active = rate > 0, with a silent neuron's values ignored;
- quartiles and dropped nulls;
- the pooled validation NRMSE, which equals Stage 1's pooling (via `op1_lib.pooled_objective`);
- that non-memcheck JSONs and duplicate seeds are refused.

**Test config's numbers, printed by the script.** These are a test characterization, not a result. Laptop build, seed 1: a sweep seed, not a search seed. The test config is the old probe point (`spectral_radius` 1.5, `input_strength` 2.5, `bias` 0.11), which is the knob setting of point P0 in the note. P0 itself runs on ORCA, on the search seeds.
- 379 of 400 neurons active;
- rate 0.157; the twin's rate 0.086;
- carried share, median [quartiles] over active neurons: 0.66 [0.48, 0.79];
- mean steps since the last reset: 10.7 [5.4, 19];
- twin R²: −0.10 [−0.41, 0.11];
- the twin fires 34% [18%, 55%] of the real spikes;
- validation NRMSE: 0.210 on V, 0.363 on the twin, 0.305 on the drive.

So at this low drive the neuron's own memory carries most of V and the readout uses it.

**Run time (laptop):** `mg_memcheck` 20 s per run, `mg_run` 25 s on the same config.

---

## OP1 Stage 1, exploratory wide search: the error levels off at very strong drive (2026-12-29)

**Exploration, not calibration: nothing here is a reference or an OP1 result.** User: "Widen the search again such that it takes roughly one hour to run on orca. Not necessarily to find the minimum, but just out of curiosity. I want to see what is happening in the wider search space."

**Run**
- **Job:** ORCA job 380888 (orcaga08, whole node, `short`), 46 min 7 s, exit 3 (F1). ms_research 5260aa1 clean, SPIRES fc80df2 clean.
- **Ranges:**
  - `input_strength` [0.05, 320] log;
  - `spectral_radius` [0.05, 32] log;
  - `bias` [−0.30, 1.0].
- **Trials:**
  - 1 200 imported, read only: the trials of jobs 377347 and 380845, from `mackey_glass_w1`'s summary;
  - 1 800 new, in 90 batches of 20, sampler seed 20261231 + batch, nothing enqueued.
- **Seeds:** 10001–10003.
- **Measured:** the pooled validation NRMSE at α = 1 only. No test NRMSE.
- **Where:** `results/op1/mackey_glass_explore/` on ORCA. The earlier folders are unchanged.
- **Valued:** all 1 800 new trials; no failed runs.

**Best trial:** trial 1715, at `spectral_radius` 17.3, `input_strength` 317.3, `bias` 0.867.
- Pooled validation NRMSE 0.0746.
- Range positions: `input_strength` 0.999 (F1), `spectral_radius` 0.90, `bias` 0.90.
- Rate 0.367 / 0.353 / 0.354; silent 0.007 / 0.010 / 0.013.

**The error levels off.** Best per band of `input_strength`:

| `input_strength` | trials | best NRMSE |
|---|---|---|
| 10–20 | 602 | 0.0923 |
| 20–40 | 342 | 0.0811 |
| 40–80 | 252 | 0.0760 |
| 80–160 | 661 | 0.0749 |
| 160–320 | 659 | 0.0746 |

- From 80 to 320 the gain is 0.4%.
- `spectral_radius` levels off the same way: 0.0854 at 2–4, 0.0775 at 4–8, 0.0749 at 8–16, 0.0746 at 16–32.
- At `input_strength` ≥ 160, every `bias` band from 0.5 to 1.0 is within 0.0746–0.0753. Lower bias costs more: 0.077 at 0.1–0.5, 0.084–0.086 below 0.1.
- The 15 best trials lie within 0.0746–0.0755, spread over `input_strength` 100–317, `spectral_radius` 12–32 and `bias` 0.55–1.0. Their ratio `input_strength`/`spectral_radius` is 8–20.

**The firing rate hardly moves with drive.**
- Per run, over the new trials: median 0.370, 90th percentile 0.411, maximum 0.670.
- At `input_strength` ≥ 80, 1 291 of the 1 320 new trials fire at a mean of 0.35–0.40.
- The 15 best trials fire at 0.347–0.389, while `input_strength` goes from 40 to 317.
- Silent fractions at the best trials are 0.7–5.8%.

**Where the search does badly.** Strong recurrence with almost no input fails: 60 new trials score NRMSE above 0.5, worst 1.10, which is worse than persistence (0.819). The worst examples have `spectral_radius` 10–30 and `input_strength` below 0.7. They fire at 0.39–0.44 with 18–29% of neurons silent: self-sustained activity that ignores the input. One run had every neuron silent.

**A reading, not checked:**
- At this drive the membrane potential is dominated by the present input. Neurons may then act almost like threshold units that fire whenever their drive is positive. That would explain the rate settling near a constant fraction of steps, and the error depending little on scale beyond about 80.
- If so, the neuron's own memory (its fractional kernel) matters less there. That bears on the thesis question and is worth a check before a reference is chosen in this region. It is not tested here.

---

## OP1 Stage 1, widened once (F1): `input_strength` to 40, best trial on the new edge again (2026-12-29)

**OP1, Stage 1, Mackey-Glass, α = 1, fallback F1's widened search (DEBT TD21; user: "Widen input_strength once, draft the ORCA job."). Outcome: stopped for the user at F1 again; no reference chosen.**
- **Jobs:**
  - **Tests, 380844** (orcaga02, 2 min 32 s, exit 0): `test_op1.py`, `test_op1_driver.py` and `test_op1_search.py` all pass, 95 checks, including the 11 new checks of the widened search.
  - **Search, 380845** (orcaga14, whole node, `short`), chained on the tests: 6 min 32 s, exit 3 (F1). ms_research 5260aa1 clean, SPIRES fc80df2 clean; optuna 4.9.0.
- **Settings:**
  - ranges `spectral_radius` [0.05, 8] log, `input_strength` **[0.05, 40]** log, `bias` [−0.30, 0.50];
  - the 960 trials of job 377347 imported (summary sha1 e284e52c, read only);
  - 240 new trials in 12 batches of 20, sampler seed 20261229 + batch, nothing enqueued;
  - seeds 10001–10003; the objective is the pooled validation NRMSE (no test NRMSE used or shown).
- **Where:** `results/op1/mackey_glass_w1/` on ORCA. Not copied to the laptop. The earlier folder is unchanged.
- **All 240 new trials valued; no failed runs.**
- **Best trial 1095:** `spectral_radius` 5.282, `input_strength` 38.93, `bias` 0.429, pooled validation NRMSE **0.0819**, against 0.0923 before widening (11% lower). Its range positions are 0.996 (`input_strength`, log: F1), 0.92 (`spectral_radius`, log) and 0.91 (`bias`). So only `input_strength` is within the 5% edge, but the other two have moved toward their upper ends (they were at 0.85 and 0.59).
- **The error still falls with `input_strength`, by about 2–4% per band:** best 0.0923 at 16–20, 0.0895 at 24–28, 0.0864 at 28–32, 0.0838 at 32–36, 0.0819 at 36–40. TPE put 148 of the 240 new trials at 36–40 and few in 20–28 (1 at 20–24, 3 at 24–28), so the 20–28 values are thin.
- **The 15 best trials** (0.0819–0.0837) are all new, with `input_strength` 36.3–39.9, `spectral_radius` 4.5–6.1 and `bias` 0.14–0.44.
- **At `input_strength` ≥ 32, bias and `spectral_radius` matter little above a point:**
  - by bias band from 0.1 up: 0.0819–0.0832;
  - by `spectral_radius` band from 4 up: 0.0819–0.0826 (0.0854 at 3–4, 0.097 at 2–3).
- **Activity of the 15 best (training window, seeds 10001 / 10002 / 10003):**
  - mean rate 0.320–0.373 / 0.327–0.355 / 0.320–0.350;
  - silent 0.020–0.028 / 0.048–0.075 / 0.025–0.040.

  At trial 1095 these are 0.373 / 0.355 / 0.349 and 0.025 / 0.060 / 0.040. Highest mean rate in the new trials: 0.406. The mean-driven share and G were not measured (no `mg_op2` runs, since Stage 1 stopped before its tie-break).

---

## TD22, Mackey-Glass's side: the regime of Stage 1's trials and low-order activity matching (2026-12-29)

**Viability study (DEBT TD22; handoff steps 1 and 8, Mackey-Glass's side), run by the decisions session.** Not calibration: nothing here is an OP1 result or a reference. User: "Run the two measurements you mentioned at the end of your response. If the primary issue is a calibration mismatch then I don't want to discard the task just yet."
- **Run:** ORCA job 379771 (orcaga09, whole node, `short`), 8 min 57 s, exit 0, no failed runs. ms_research ee79787 clean, SPIRES fc80df2 clean, `libspires.a` 4009b75c (the H1 build's).
- **Code and outputs:** script `analysis/td22_mg_regime.py` (sha1 f17f9139), run from `~/research/td22/` on ORCA (outside the clone); outputs in `~/research/td22/out_379771/` (`regime_summary.json`, `match_summary.json`, configs and JSONs), log `td22_mg_379771.out`; not copied to the laptop.
- **Seeds** 10001–10003; Stage 1's configs and run JSONs read, not modified.
- **Status of the criteria:** V4 was made reported only on 2026-12-29 (TD22), so the regime numbers below have no pass or fail. The V6 rule (pass 1 only) is applied as agreed.

### Step 1: regime of 16 Stage 1 trials (`mg_op2`, α = 1, 48 runs)

**Sample, by a rule fixed before the run:**
- (A) the rate-cap table's six bests;
- (B) with `input_strength` ≥ 16, the best trial in each `bias` band of width 0.1 from −0.3 to 0.5 (−0.3 to −0.2 had no trial; the 0.1–0.2 band is the best trial);
- (C) the best trial in each cell of mean rate [0.10, 0.15) and [0.30, 0.36) × `input_strength` < 2, 2–8, ≥ 8 (rate 0.10–0.15 at `input_strength` ≥ 8 had no trial).

**Columns:**
- "mean-driven" is V4's measure: the share of *all* neurons that are active with V̄ ≥ V_th (`score_activity_rules.measures()`);
- "of active" is the share among active neurons;
- CV is the mean coefficient of variation of the interspike intervals;
- c₁ is the mean pairwise correlation at a bin of 1 step.

Validation NRMSE is Stage 1's pooled value.

| trial | (`spectral_radius`, `input_strength`, `bias`) | val. NRMSE | mean rate, per seed | silent | mean-driven (V4) | of active | median V̄ of active | CV | c₁ |
|---|---|---|---|---|---|---|---|---|---|
| 357 (best) | 3.74, 19.8, +0.172 | 0.0923 | 0.329 / 0.319 / 0.305 | 0.030 / 0.085 / 0.048 | 0.522 / 0.490 / 0.512 | 0.54 / 0.54 / 0.54 | 2.70 / 2.80 / 3.02 | 2.0–2.1 | 0.045–0.049 |
| 215 | 3.73, 19.3, +0.316 | 0.0924 | 0.356 / 0.344 / 0.330 | 0.028 / 0.085 / 0.045 | 0.550 / 0.530 / 0.540 | 0.57–0.58 | 4.2–4.5 | 2.0 | 0.034–0.039 |
| 634 | 3.72, 19.3, +0.267 | 0.0925 | 0.348 / 0.336 / 0.321 | 0.030 / 0.090 / 0.050 | 0.540 / 0.527 / 0.530 | 0.56–0.58 | 3.7–4.0 | 2.0 | 0.037–0.042 |
| 440 | 4.52, 20.0, +0.055 | 0.0945 | 0.322 / 0.310 / 0.293 | 0.048 / 0.098 / 0.058 | 0.505 / 0.460 / 0.490 | 0.51–0.53 | 1.7–2.6 | 2.0 | 0.037–0.042 |
| 842 | 5.10, 19.9, −0.058 | 0.0959 | 0.314 / 0.300 / 0.283 | 0.053 / 0.108 / 0.063 | 0.480 / 0.445 / 0.477 | 0.50–0.51 | 0.8–1.6 | 2.0 | 0.033–0.038 |
| 925 | 3.43, 19.7, +0.439 | 0.0970 | 0.375 / 0.362 / 0.350 | 0.028 / 0.073 / 0.040 | 0.585 / 0.562 / 0.583 | 0.60–0.61 | 4.8–5.8 | 2.0 | 0.032–0.037 |
| 546 (cap 0.30) | 3.71, 19.9, +0.000 | 0.0984 | 0.295 / 0.287 / 0.274 | 0.038 / 0.093 / 0.050 | 0.470 / 0.460 / 0.480 | 0.49–0.51 | 0.7–1.6 | 2.1 | 0.064–0.068 |
| 688 | 3.11, 19.6, −0.100 | 0.1190 | 0.258 / 0.252 / 0.245 | 0.038 / 0.073 / 0.055 | 0.435 / 0.425 / 0.458 | 0.45–0.48 | −0.85 to 0.33 | 2.1 | 0.103–0.111 |
| 831 (cap 0.25) | 2.43, 10.4, +0.048 | 0.1248 | 0.249 / 0.244 / 0.232 | 0.045 / 0.093 / 0.058 | 0.465 / 0.450 / 0.487 | 0.49–0.52 | 0.8–1.6 | 1.9 | 0.069–0.071 |
| 628 | 2.22, 7.83, +0.304 | 0.1358 | 0.321 / 0.317 / 0.299 | 0.043 / 0.098 / 0.050 | 0.588 / 0.588 / 0.590 | 0.61–0.65 | 3.4–4.2 | 1.6 | 0.023–0.024 |
| 110 (cap 0.20) | 2.38, 15.7, −0.249 | 0.1669 | 0.198 / 0.191 / 0.189 | 0.058 / 0.095 / 0.080 | 0.370 / 0.335 / 0.362 | 0.37–0.39 | −2.1 to −1.1 | 2.1 | 0.154–0.163 |
| 742 | 1.53, 3.42, +0.081 | 0.2028 | 0.150 / 0.145 / 0.141 | 0.043 / 0.090 / 0.063 | 0.482 / 0.477 / 0.505 | 0.50–0.54 | 1.0–1.3 | 1.3 | 0.038–0.046 |
| 0 (cap 0.15, probe point) | 1.50, 2.50, +0.110 | 0.2237 | 0.149 / 0.147 / 0.140 | 0.058 / 0.098 / 0.058 | 0.510 / 0.512 / 0.537 | 0.54–0.57 | 1.3–1.6 | 1.1–1.2 | 0.019–0.026 |
| 71 (cap 0.10) | 1.81, 5.42, −0.167 | 0.2559 | 0.099 / 0.091 / 0.093 | 0.083 / 0.150 / 0.108 | 0.230 / 0.188 / 0.203 | 0.22–0.25 | −1.2 | 1.6 | 0.116–0.121 |
| 65 | 1.69, 1.28, +0.104 | 0.2655 | 0.135 / 0.141 / 0.130 | 0.080 / 0.138 / 0.103 | 0.472 / 0.527 / 0.502 | 0.51–0.61 | 1.1–1.8 | 0.9 | 0.003–0.007 |
| 91 | 3.27, 1.53, +0.205 | 0.3909 | 0.315 / 0.329 / 0.296 | 0.253 / 0.250 / 0.210 | 0.507 / 0.537 / 0.517 | 0.66–0.72 | 4.9–7.5 | 0.9 | 0.000–0.001 |

**What it shows:**
- **Stage 1's best trial is about half mean-driven, not mostly.** Its V4 measure is 0.522, 0.490 and 0.512 on the three seeds (0.54 of active neurons). The inference recorded on 2026-12-28 ("probably mean-driven", from the rates through the probe table) overstated it. That table gives the share per *neuron* rate bin (99% of neurons firing 0.10–0.15 had V̄ ≥ V_th), not per configuration.
- **At high input strength the share follows `bias`, and the error hardly moves.** With `input_strength` ≥ 16, the share rises steadily with `bias`:

  | `bias` | −0.10 | −0.06 | +0.00 | +0.06 | +0.17 | +0.27 | +0.32 | +0.44 |
  |---|---|---|---|---|---|---|---|---|
  | mean-driven share | 0.43–0.46 | 0.45–0.48 | 0.46–0.48 | 0.46–0.51 | 0.49–0.52 | 0.53–0.54 | 0.53–0.55 | 0.56–0.59 |

  The NRMSE stays within 0.0923–0.0984 from bias −0.06 to +0.44. Trial 842 (bias −0.058) is below 0.5 on every seed at 0.0959, 3.9% above the best. Just below the 16 cut, trial 110 (`input_strength` 15.7, bias −0.25) is at 0.34–0.37 with NRMSE 0.167.
- **At those trials the median V̄ of active neurons ranges from −0.85 to +5.8, while the share stays at 0.43–0.59.** So V̄ is spread widely across neurons at strong input. This fits each neuron getting its own offset from its input weight times the input's nonzero mean, but that cause is an inference, not measured.
- **The rate, not the mean-driven share, is what sets the best trials apart.** The sampled trials within 7% of the best error fire at 0.27–0.38 spikes per step. The low-rate trials 0 and 742 (0.14–0.15) are as mean-driven (0.48–0.54) and score 0.20–0.22. Only trial 71 (rate 0.09, bias −0.17) is clearly fluctuation-driven (0.19–0.23), at 0.256.
- **Irregular and asynchronous throughout.** CV is 1.86–2.17 at `input_strength` ≥ 10 and 0.86–1.36 at `input_strength` ≤ 3.4. Pairwise correlation is at most 0.16 and below 0.05 at the best trials.
- **The loop gain is measurable at the high rates** (from the same runs' `regime_summary.json`).
  - Best trial 357: g₀·G_DC 0.649 / 0.606 / 0.635; γ usable (rate ≥ 0.02 and step sizes agree) for 76–81% of neurons; OP3 stationary on every seed.
  - G's spread across the five γ-handling choices is 4.3% / 7.4% / 7.4%, against 2.2–3.9% at the rate-0.15 probe point (trial 0). The plan's matching tolerance on G is 5%, so the estimation choice alone moves G by more than the tolerance on two seeds at the best trial (TD9).
  - IQR of ln(rate) 0.85–1.06, below candidate B's 1.376. Only 13–17% of neurons are in the old 0.02–0.15 band; 74–75% fire above 0.15.
- **Regime penalty, from this sample only** (V4's report measure; best NRMSE with the share ≤ m on every seed, divided by 0.0923). It is an upper bound, since only 16 of the 960 trials have V̄:
  - m = 0.3: 2.77 (trial 71);
  - m = 0.5: 1.04 (trial 842);
  - m = 0.7: 1.00.

### Step 8 (V6) for Mackey-Glass: activity-only matching at α = 0.3 and 0.1 (`mg_run`, 648 runs)

**Setup:**
- **References:** Stage 1's best trial (357) and the best trial with rate ≤ 0.15 on every seed (trial 0, the probe point), the second standing in for a regime-restricted Stage 1.
- **Bands:** method D item 3, from each reference's three Stage 1 runs.
  - Trial 357: rate 0.3177 ± 0.0371, silent 0.0542 ± 0.0843.
  - Trial 0: rate 0.1454 ± 0.0141, silent 0.0708 ± 0.0693.
  - The silent fraction's seed spread is large (σ 0.023–0.028), so its band is wide and the rate decides.
- **Pass 1 (V6 as agreed):** 27 points around the DC-normalized start (`spectral_radius` × 0.25, 0.5, 1; `input_strength` × 0.5, 1, 2; `bias` −0.1, 0, +0.1 in α = 1 units).
- **Pass 2 (extra, reported apart from V6):** 27 finer points around pass 1's nearest point, run only where pass 1 has no match.
- **G is not matched here** (activity only), so a match is necessary but not sufficient for method D.
- **Withheld:** task error at α < 1 is not read or shown (G2 rule), though `mg_run` writes it into its JSONs.

**Points inside the bands on every seed** (knobs in each order's own config units; d is the worst seed's distance, 1 = band edge):

| reference | α | pass 1 (V6) | pass 2 | nearest point and worst-seed d |
|---|---|---|---|---|
| 357, rate 0.318 | 0.3 | **8 of 27: V6 met** | not run | d 0.48 at (3.67, 38.9, +0.533) |
| 357 | 0.1 | **0 of 27: V6 missed** on every seed (rates 0.387–0.496, all above the band) | 0 of 27 (rates 0.358–0.434); pass 3 (below): **18 of 27 matched** | pass 2: d 1.50 at (3.76, 79.6, +0.123), rate too high on every seed (z +1.09 to +1.50); pass 3: d 0.23 at (1.88, 79.6, −0.445) |
| 0, rate 0.145 | 0.3 | **0 of 27: V6 missed** (nearest d 1.24, seed 10001's rate z +1.24, seed 10003's +1.02) | 3 of 27 matched | d 0.63 at (1.04, 3.47, +0.216) |
| 0 | 0.1 | **0 of 27: V6 missed** (nearest d 1.24, seed 10001's rate z +1.24) | 1 of 27 matched | d 0.63 at (3.01, 10.0, −0.227) |

**Pass 3, α = 0.1, reference 357** (ORCA job 379835, orcaga16, 1 min 10 s, exit 0, no failed runs; same commits and `libspires.a`; script sha1 2d4f7892, which adds the `--centre` option; the first job's version is kept on ORCA as `td22_mg_regime_f17f9139.py`; output `out_379835/match_best_a0.1_pass3.json`). User: "Yes, run the extended α = 0.1 batch."
- **Grid:** 27 points below pass 2's nearest point (3.757, 79.62, +0.123): `spectral_radius` and `input_strength` × 0.5, 0.707, 1; `bias` −0.1, −0.05, 0 in α = 1 units (× 5.68).
- **18 of 27 points inside the bands on every seed.** Nearest d 0.23, at (1.878, 79.62, −0.445): rate 0.326 / 0.313 / 0.315, silent 0.035 / 0.050 / 0.058.
- The matches lie as low as `spectral_radius` 1.88, 0.088 of the DC-normalized start (21.25), so DC normalization overshoots by about 11× at α = 0.1 (about 3× at α = 0.3).

**What it shows:**
- **The high-rate reference's activity can be matched at both orders.**
  - At α = 0.3 it is met by V6's rule.
  - At α = 0.1 it is missed by V6's rule (pass 1) and met once the grid extends below pass 2's edge (pass 3). V6's 27-point grid was too narrow for an 11× overshoot.
  - So for activity, the remaining gap at α = 0.1 was the grid, not the order.
- **The capped reference misses V6 on the coarse grid at both orders, and is matched at both once the grid is refined.** Its rate band (±0.014) is narrow for a 27-point grid with steps of 2× in each knob.
- **Neither result says whether G can be matched as well.** The earlier probes found G the binding target at α = 0.3 (RESULTS "OP1 feasibility probe").

---

## Mackey-Glass baselines at horizons 6, 17, 50 and 84: how much past the task needs (2026-12-28)

**Characterization, for the choice between a longer horizon and a separate memory task (user: "Yes, run the baselines at horizons 17, 50 and 84").** No reservoir; laptop, single-threaded; not an OP1 result. Same four 200 000-sample series as the horizon-6 entry below, regenerated from `analysis/mg_baselines/dump_series.c` (byte-identical to the 2026-12-24 files). Fit on the 0.6 series, scored on the other three; the three test values agreed to within 0.005 in every row, and the table gives their range midpoint, rounded. `mg_baselines.py` gained two options for this: `--lags` (any list of k) and `--nonlinear`: ridge on 1000 random tanh features of the standardized last k values (feature seed 20261228 + k, λ from 10⁻⁸ to 10² chosen on an 80/20 split of the fit series). The nonlinear model is a stand-in for "a readout that is handed the past k values"; it is not optimal. Command: `mg_baselines.py DIR h --lags 2,4,8,17,34,68,136,272 --nonlinear`. The horizon-6 rows reproduce the earlier entry to all printed digits.

| Predictor, NRMSE out of sample | h = 6 | h = 17 | h = 50 | h = 84 |
|---|---|---|---|---|
| Persistence | 0.819 | 1.729 | 0.774 | 1.639 |
| Best memoryless (binned, 100 bins) | 0.732 | 0.790 | 0.645 | 0.856 |
| Linear, last k = 4 / 17 / 68 / 272 values | 0.198 / 0.117 / 0.097 / 0.083 | 0.582 / 0.513 / 0.355 / 0.268 | 0.692 / 0.670 / 0.505 / 0.392 | 0.672 / 0.543 / 0.538 / 0.453 |
| Nonlinear, last k = 2 | 0.241 | 0.253 | 0.393 | 0.426 |
| Nonlinear, last k = 4 | 0.026 | 0.018 | 0.035 | 0.071 |
| Nonlinear, last k = 8 | 0.0011 | 0.0004 | 0.0062 | 0.0138 |
| Nonlinear, last k = 17 / 34 / 68 | < 0.0001 at all three | < 0.0001 at all three | 0.0020 / 0.0015 / 0.0031 | 0.0078 / 0.0071 / 0.0071 |
| Nonlinear, last k = 136 / 272 | 0.0002 / 0.0022 | 0.0004 / 0.0032 | 0.0055 / 0.0156 | 0.0106 / 0.0288 |

- **At every horizon, the last 8–34 values determine the target almost exactly.** A nonlinear readout of them reaches below 0.0001 (h = 6, 17), 0.0015 (h = 50) and 0.0071 (h = 84). Values older than 34 steps never help it, and at k = 136 and 272 it gets worse, because 1000 random features are spread over more inputs (a limit of this model, not evidence that old values hurt). The series is noise-free and, as these numbers show, still almost fully predictable from a short window 84 steps ahead, so a longer horizon asks for a more precise nonlinear map of a short window, not for a longer memory.
- **The linear models keep improving with k up to 272 at every horizon**, including h = 6 (0.110 at k = 34, 0.083 at 272). They use extra lags as extra features, to make up for being linear. So the k-lag linear baselines measure memory and nonlinearity together, and are not a measure of how far back the task's information reaches. The horizon-6 entry and DEBT TD5 had read them as showing that the useful memory is a few tens of steps. The conclusion holds, but this nonlinear result is the evidence for it, not the linear plateau, which isn't one.
- **For the reservoir:** Stage 1's best (0.092 at h = 6, a validation score) is far above what the information in a 17-step window allows (< 0.0001). The reservoir's limit is extracting a nonlinear function of the recent past, not how much past it keeps.
- Lag autocorrelation ρ(h): 0.664, −0.494, 0.700, −0.343; persistence and the linear-in-x_n fit match √(2(1 − ρ)) and √(1 − ρ²) at each horizon.

---

## OP1 Stage 1 (α = 1 reference search): stopped at F1, best trial on the `input_strength` edge (2026-12-28)

**OP1, Stage 1, Mackey-Glass, α = 1. Outcome: stopped for the user (F1); no reference chosen.** ORCA job 377347 (orcaga17, whole node, `short`), ms_research ee79787 clean, SPIRES fc80df2 clean, `libspires.a` sha 4009b75c (the H1 build's); after build 377345 and driver tests 377346 (all pass), chained on both. Settings as approved at G0 on 2026-12-28 (plan §5.2, Stage 1): ranges `spectral_radius` [0.05, 8] log, `input_strength` [0.05, 20] log, `bias` [−0.30, 0.50]; TPE, 100 random trials, 960 trials in 48 batches of 20, sampler seed 20261222 + batch; seeds 10001–10003; washout 5120, train 20 000; objective the pooled validation NRMSE (no test NRMSE used or shown). Wall time 38 min 42 s; exit 3 (Slurm shows FAILED, which is how a stop for the user appears). Results in `results/op1/mackey_glass/stage1/` on ORCA (summary, journal, 2 880 run JSONs); not copied to the laptop.

- **All 960 trials valued; none failed.** Pooled validation NRMSE: best 0.0923, quartiles 0.103 / 0.129 / 0.176, worst 1.06. The enqueued probe point (1.5, 2.5, 0.11) scored 0.224, rank 788 of 960.
- **Best trial 357: `spectral_radius` 3.742, `input_strength` 19.83, `bias` 0.172, at position 0.999 of the `input_strength` range: F1.** The local grid and tie-break were not run (the driver stops at F1).
- **The error falls steadily with `input_strength` up to the range's end.** Best per band of `input_strength`: 0.27 at 1–2, 0.19 at 2–4, 0.13 at 4–8, 0.11 at 8–12, 0.100 at 12–16, 0.092 at 16–20. TPE put 454 of the 960 trials in 16–20. The 15 best trials all have `input_strength` 18.9–20.0 and `spectral_radius` 3.2–4.5, over a wide `bias` range (0.10–0.32), within 0.0923–0.0940.
- **Activity at the best trials (training window, mean of seeds 10001–10003): mean rate 0.32–0.34 spikes per step, silent 4–7%.** That is about twice the plan's upper rate edge (0.15) and three times the onset of mean-driven firing (about 0.10; RESULTS "Candidate activity rules"). So the lowest-error region is a strongly input-driven, high-rate regime.
- **This contradicts part of the justification added to the plan's "Ranges" bullet the same day.** That text says points far beyond the old ends "are expected to fail the activity targets, and trials spent there are wasted". They do have high rates, but they have the best validation error, and Stage 1's objective doesn't consider activity. The sentence needs correcting (DEBT TD21).
- **Error against activity (read-only check of the saved runs, 2026-12-28, user: "Run the read-only check on ORCA now").** Best pooled validation NRMSE among trials whose mean rate is at most a cap on every search seed:

  | rate cap | trials | best NRMSE | at (`spectral_radius`, `input_strength`, `bias`) | mean rate |
  |---|---|---|---|---|
  | 0.10 | 60 | 0.256 | 1.81, 5.42, −0.167 | 0.094 |
  | 0.15 | 73 | 0.224 | 1.50, 2.50, 0.110 (the enqueued probe point) | 0.145 |
  | 0.20 | 86 | 0.167 | 2.38, 15.7, −0.249 | 0.193 |
  | 0.25 | 124 | 0.125 | 2.43, 10.4, 0.048 | 0.242 |
  | 0.30 | 242 | 0.098 | 3.71, 19.9, 0.000 | 0.285 |
  | none | 960 | 0.092 | 3.74, 19.8, 0.172 | 0.318 |

  - The rate is not hard-capped: `t_ref` is 0, and the highest mean rate in the 2 880 runs is 0.42 (median 0.32, 90th percentile 0.37). 558 of the 960 trials have mean rates of 0.30–0.36.
  - **At the same mean rate, the error depends on `input_strength`, not on the rate.** At rates 0.30–0.36 the best NRMSE is 0.64 with `input_strength` below 0.5 (reached through a high `bias`, 0.47), 0.39 at 0.5–2, 0.14 at 2–8, 0.100 at 8–16, 0.092 at 16–20. The same ordering holds at rates 0.10–0.15 and 0.20–0.25.
  - **With `input_strength` ≥ 16, `bias` and `spectral_radius` matter little:** best NRMSE 0.092–0.095 for every `bias` band from −0.1 to 0.5, and 0.092–0.093 for `spectral_radius` 2.5–8 (0.104 at 1.5–2.5, 0.134 at 0.5–1.5, 0.21 below 0.5). The best trial's positions in its ranges: `spectral_radius` 0.85 (log), `bias` 0.59, `input_strength` 0.999 (log); only `input_strength` is at an edge.
- Minor: the per-batch log line said "best so far" but printed the best of that batch only; relabelled "best in this batch" in `op1_calibrate.py` (not yet on ORCA).

---

## OP1 driver: known-answer tests on synthetic inputs (2026-12-27)

**Tests of the calibration code before any run (plan §5.2, "Known-answer tests before any run"). No simulation was run; nothing here is an OP1 result.** Code: `analysis/op1_lib.py` (method D's rules), `op1_runner.py`, `op1_search.py` (Optuna), `op1_calibrate.py` (the driver), `tasks/mackey_glass/mg_wo1.c` (WO1; builds cleanly, its own checks in `tests/tasks/run_wo1.sh` run simulations and wait for gate G0). Tests: `tests/analysis/`. The implementation choices the plan leaves open are listed in DEBT TD21.

**Laptop: `test_op1.py` passes all 53 checks, `test_op1_driver.py` all 12 (Stage 1's part skipped: no Optuna on the laptop).**

**ORCA (job 376164, orcaga01, ms_research 83fa4a7 clean, SPIRES fc80df2 clean, Optuna 4.9.0; submitted with the user's approval): all pass, 81 checks in 1 minute.** `test_op1.py` 53, `test_op1_driver.py` 15 (Stage 1's three included), `test_op1_search.py` 13:
- **Minimum:** the full search (12 batches of 20) found the synthetic optimum to within 0.006 (bias), 0.012 (input_strength) and 0.004 (spectral_radius) of the range widths (log widths for the log-scaled knobs). The tolerance was 0.05.
- Trial 0 is the enqueued probe point. The 3 trials with bias > 0.27 (the synthetic "failed runs") were told FAIL, with no value.
- **Replay:** two searches with the same seed asked identical parameters (exact floats), and the 5-batch search equals the first 100 trials of the 12-batch one.
- **Resume:** identical after stopping at each of 1–4 complete batches; after a job killed during the runs (20 trials asked, none told); after one killed after 7 of 20 tells; and after one killed while asking (7 of 20 asked: discarded as FAIL, the batch asked again).
- **Control:** another seed shares none of 99 non-enqueued trials.
- **Stage 1 end to end** (fake programs, 3 batches of 6): search, local grid, tie-break and reference config written; a rerun resumes from the journal and reproduces the trials.

Not yet run: `tests/tasks/run_wo1.sh` (simulations; after gate G0).

| Plan's known-answer test | Where | Laptop |
|---|---|---|
| Objective extraction and pooling over seeds | `test_op1.py`, objective: sqrt(min over λ of the seed-mean squared NRMSE) by hand; equal to `mg_pick_lambda.py`'s choice and pooled value on the same JSON files | pass |
| Tolerance with floors | bands: 3σ (n − 1) when wider; 5% of μ_G, 2% of μ_r̄ and 0.005 for *s* when not | pass |
| Distance d | d = max_k \|x_k − μ_k\|/h_k = 1.2 on a constructed point; on a subset of keys (F3a) | pass |
| Mean-level switch, both verdicts | seeds on μ pass both; every seed in its band but the rate's 10-seed mean 5 floors off: passes per seed, fails with the mean condition; every miss listed per seed | pass |
| Edge, cap and stop logic | edge positions 0.97 (log) and 0.02 (linear) flagged, 5.1% not; on a synthetic linear order: matched, bracket shifts counted as rounds, refinement reaching d ≤ 1, an unreachable G stopping at the cap, OP3 failures never matched (F7), retarget recentring the 10-seed mean, an infeasible spread stopping after 2 retargets with all 9 misses, the switch on triggering a retarget the switch off doesn't, F3a | pass |
| Search finds a known minimum; same-seed replay; resume | `test_op1_search.py` (also: killed during the runs, between tells, and while asking) | needs Optuna; **pass on ORCA** (job 376164) |
| Pooled objective = `mg_pick_lambda.py` | as above | pass |
| Crash or non-finite NRMSE retried once, then a failed trial | `test_op1.py`, runner: a crash retried and recovered; two crashes and two non-finite results recorded as failed (no value); resume reuses good JSONs and never reruns a failed one | pass |
| WO1 (handoff) | identical copies give T_conv 0 and plateau 0; an exponential decay gives its known T_conv (8192 steps); ±30% noise converges only at the last window under both readings (a fail); added 2026-12-28 after the G0 decision: late dips below the plateau fail only the two-sided reading, and the verdict follows the one-sided one (laptop: `test_op1.py` 55 of 55, `test_op1_driver.py` 12 of 12). After Stage 1's settings changed at G0 the same day (wider ranges, 48 batches, 100 random trials): `test_op1.py` 56 of 56 (new check: the approved settings; the edge-rule checks now use fixed test ranges), `test_op1_driver.py` 12 of 12 | pass |

- **Driver end to end** (`test_op1_driver.py`, fake `mg_run`, `mg_op2` and `mg_wo1` that write synthetic JSONs): Stage 2 writes the bands, λ, the activity comparison, B's and C's measures, F6 and F9 flags and the fixed-λ reference. Stage 3 matches α = 0.9, writes the config with every header item the plan lists and both verdicts. A rerun makes no new runs. The activity check prints no NRMSE.
- **One thing the plumbing test caught.** `mg_run` writes the mean rate with 6 significant digits, `mg_op2` its per-neuron rates with 10. So the two activity sources can't be compared for exact equality. The driver now calls them in agreement when the reservoir hash and silent fraction are equal and the mean rates agree to 5 × 10⁻⁶ relative. The earlier check in `run_op2.sh` compared `mg_op2`'s own printed mean rate (also 6 digits) and passed exactly.
- **Training-window default changed** in `tasks/mackey_glass/mg_task.c` from 10 000 to 20 000 (decided 2026-12-22, DEBT TD5). Every test config without an explicit `train` now gets 20 000: `tk1c_*.cfg`, `td17_*.cfg`, and the configs `run_op2.sh`, `run_mean_shift.sh`, `run_tk1.sh` and the ridge-numerics check use. The FP1 configs set `train = 2000` and are unaffected. **Not rerun yet** (after gate G0); the changed numbers will be recorded here. SPIRES is unchanged, so H1 is not rerun (user, 2026-12-27).

---

## ORCA setup and H1 on ORCA (2026-12-24)

**Setup checks for OP1's platform (plan §5.7, "Platform rule"; DEBT TD12; `handoffs/HANDOFF_orca_setup.md`). Nothing here is an OP1 result.** Scripts: `orca/` (`env.sh`, `build.sbatch`, `h1.sbatch`, `tests.sbatch`, `timing.sbatch`, `optuna_smoke.py` and `.sbatch`; `orca/README.md`). Every job was submitted with the user's approval.

**Outcome: ready.**
- H1 passes on ORCA, including the new cross-node check.
- Every test's verdict matches the laptop's.
- The Optuna replay passes, and resume passes only when the sampler is reseeded every batch.

### Platform, frozen for the phase

| Item | Value |
|---|---|
| Nodes | `orcaga01`–`25`: AMD EPYC 9534, 64 cores, 1 thread per core, 4 NUMA nodes, about 570 GB. Two GPU types (Slurm features `l40s` on 01–06, `a30` on 07–25), not used. Login node: Intel Xeon Gold 6542Y, so nothing is built or run there |
| OS, scheduler | Rocky Linux 9.9, kernel 5.14.0-741; Slurm 25.05.9. Partitions: `short` 4 h, `normal` 1 day, `long` 7 days, `osg` 3 days (the site said 7 and 20 days) |
| Compiler | gcc 13.4.0 (Spack), flags as the Makefile's, `-O2 -std=c11 -Wall -Wextra` (laptop: gcc 15.2.0) |
| BLAS / LAPACK | module `openblas/0.3.30-gcc-13.4.0`: single-threaded build, kernels chosen at run time (`DYNAMIC_ARCH`), LAPACKE and CBLAS inside `libopenblas`. No separate `liblapacke`: `~/research/orca_lib/liblapacke.so` links to `libopenblas.so` so `-llapacke` works unchanged (laptop: OpenBLAS 0.3.32 with separate LAPACKE 3.12.1) |
| Python | `~/venv` on module `python/3.12.12-gcc-13.4.0`: numpy 2.5.2, scipy 1.18.1, Optuna 4.9.0 (laptop: 3.14.4, numpy 2.5.3, scipy 1.18.1, no Optuna) |
| Code | `ms_research` cloned at 8f5ff18, updated to 87c1a96 for the final build; SPIRES at `fc80df2`, branch `nshamsza/fault-simulations`. Both clean |
| Build (job 361156, orcaga01) | `libspires.a` sha256 4009b75c0c180a91…, built twice in the job with identical bytes; harness `src_sha` of `mg_run` 7e6737a59bb3bf6b, equal to the laptop's for the same source. Run JSONs: 87c1a96, not dirty |

**A provenance fix found on the way.** Two ORCA builds of the same source gave different `spires_lib_sha` (104c4a391db615a6, then 987a6d177172795b). Rocky's GNU `ar` and `ranlib` 2.35.2 store timestamps and user ids in the archive; the laptop's store zeros. `build.sbatch` now passes `ARFLAGS=rcsD RANLIB="ranlib -D"` (no compiler flag changes; both needed: tested with a two-object archive, plain `ranlib` re-stamps it). The code was unaffected: H1's hashes were the same before and after.

### H1 on ORCA (jobs 360511, 360512 and, after the rebuild, 361157)

**Determinism: pass on every node.**

| Node (feature) | 1 vs 4 threads | Hash of the 14 HASH lines |
|---|---|---|
| orcaga04 (`l40s`) | all 14 identical | 83cf187736889207 |
| orcaga07 (`a30`) | all 14 identical | 83cf187736889207 |
| orcaga14 (`a30`), after the rebuild | all 14 identical | 83cf187736889207 |

- **Cross-node: pass.** The two node types give identical hashes, line by line, so OP1 jobs may run on any node. Same CPU model and the same CPU-flags fingerprint on all three.
- **Against the laptop (reported only): all 14 hashes differ,** H1a's construction hashes included (laptop fingerprint fc215ecbf30b6108, laptop `libspires.a` e30dea9e09a8e063). Expected possible; it is why phases don't mix platforms. The test results themselves agree to every printed digit (below).

**Throughput (characterization).** Single process, single thread, spiking unless noted, α = 0.5 (orcaga07; orcaga04 within 0.3%):

| L | 1 input | 8 inputs | 578 inputs |
|---|---|---|---|
| 64 | 18 810 steps/s | 18 090 | 12 737 |
| 256 | 5 508 | 5 455 | 4 845 |
| 1024 | 1 454 (0.688 ms) | 1 451 (0.689 ms) | 1 398 |

- `FLIF_GL_LINEAR`, L = 1024, 8 inputs: 1 455 steps/s. N-MNIST-shaped (reset every 60 steps, 578 inputs): 16 058.
- One ORCA core is about 16% slower than one laptop core at L = 1024 (1 451 against 1 738 steps/s).

Under load (k single-threaded copies of spiking, L = 1024, 8 inputs; whole node, `--exclusive`):

| Copies | Per copy, orcaga07 / orcaga04 / orcaga14 (steps/s) | Total (steps/s) | Total ÷ one copy |
|---|---|---|---|
| 1 | 1 451 / 1 451 / 1 452 | 1 451 | 1.0 |
| 16 | 1 451 / 1 451 / 1 451 | 23 214–23 222 | 16.0 |
| 32 | 1 451 / 1 451 / 1 451 | 46 421–46 425 | 32.0 |
| 48 | 1 400 / 1 437 / 1 370 | 65 783–68 955 | 45–48 |
| 60 | 1 270 / 1 304 / 1 243 | 74 603–78 262 | 51–54 |
| 64 | 1 231 / 1 265 / 1 217 | 77 884–80 978 | 54–56 |

- **Plan §5.7 expected "order 10⁵ steps/s per node"; measured 7.5–8.1 × 10⁴.** Scaling is perfect to 32 copies; at 60 copies each copy runs 10–14% slower.
- One of 64 copies on orcaga14 ran at 716 steps/s (the others 1 217–1 271), a single outlier, not seen at 60 copies or on the other nodes.

### Tests on ORCA (job 361158, orcaga01, 87c1a96)

**Pass: every verdict matches the laptop's,** judged against a laptop rerun of the same eight scripts at 73c263a on 2026-12-24 (which itself matched the entries below).

| Script | ORCA verdict | Same as the laptop |
|---|---|---|
| `run_tk1.sh` | TK1a, TK1b, ridge check, determinism pass; **TK1c fails** (0.5947 against < 0.1; known, DEBT TD3) | yes |
| `run_fp1.sh` | pass | yes |
| `run_op2.sh` | H5, OP3 unit, regime unit, replay (0 mismatches), mean-input identity (6.7e-15), golden run pass | yes |
| `run_ridge_numerics.sh` | 3 of 3 pass | yes |
| `run_h6.sh` | 6 of 6 rows pass | yes (output identical) |
| `run_mean_shift.sh` | pass | yes |
| `tests/linear_model/run_lf1.sh` | pass at all 40 points | yes |
| `tests/linear_model/run_lf6_lf9.sh` | LF9 passes; **LF6 fails**: Gaussian, het, f = 0.4, N = 1000, seeds 6 and 10 (known, DEBT TD2) | yes |

- **Every simulation result agrees to all printed digits:** TK1c and its two reported variants, every λ choice, the ridge-numerics NRMSE columns, OP2 (g₀·G_DC 0.1876, 300 active neurons, 5.7% γ agreement), OP3, the regime block, LF1's δ*, and the whole LF6 table with its failing seeds.
- **Differences, all listed:**
  1. Rounding-error measures, all far inside their limits. Largest changes: the TK1 ridge check at λ = 1e-6, 3.4e-12 → 7.1e-12 (limit 1e-8); the linear control's null weight at the smallest λ, 4.1e-8 → 1.5e-7 (limit 7.9e-4); its prediction difference at the chosen λ, 4.12e-8 → 4.93e-8 (limit 1e-6); LF9 2.6e-14 → 2.3e-14; FP1i 4.4e-16 → 2.2e-16.
  2. TK1a's reported chaos diagnostic, the first time at which two integrations part by 1e-6: 2864 / 2723 / 2723 on the laptop, 2919 / 2919 / 2920 on ORCA; the reference against itself at rtol 1e-12, 9.4e-11 → 9.2e-11. Reported only; TK1a's judged checks (1.2e-10, order 2.93) are unchanged.
  3. Wall times.

### Run times for OP1 (job 361316, orcaga14; timing only)

Copies of two probe configs with Stage 1's settings (`orca/timing/t_a1.cfg`, `t_a03.cfg`: `train = 20000`, `lambda = auto`, `fault_fracs = 0`), seeds 1–60, whole node:

| Program | α | Alone | 60 at once: median (max) | Batch of 60, wall |
|---|---|---|---|---|
| `mg_run` | 1 | 25.0 s | 30.5 s (30.9) | 31 s |
| `mg_run` | 0.3 | 25.0 s | 30.7 s (35.8) | 36 s |
| `mg_op2` | 1 | 135.2 s | 148.9 s (149.8) | 150 s |
| `mg_op2` | 0.3 | 135.4 s | 149.2 s (156.0) | 156 s |

- On the laptop the same `mg_run` configs took 22.6 and 21.6 s alone.
- **Stage 1 (Claude's arithmetic):**
  - the search, 12 batches of 60 `mg_run`: 6–7 min;
  - the 81-run local grid, as 60 then 21: about 1 min;
  - at most 10 `mg_op2` at once: about 2.3 min.

  That is **about 10 min of wall time** on one node, plus queueing, and **about 7.1 CPU-hours**. Plan §5.2 said about 4 CPU-hours, from 20 s per run at laptop speed. Corrected in the plan 2026-12-25 (DEBT TD12).

### Optuna replay and resume (jobs 361809 and 361827, orcaga07)

`orca/optuna_smoke.py`: Stage 1's search on a synthetic objective (a quadratic in the log-scaled knobs over plan §5.2's ranges), no simulations.
- Settings: TPE, multivariate, constant liar, 40 random startup trials, seed 20261222; 5 synchronous batches of 20, told in trial order; the probe point enqueued as trial 0.
- Storage: `optuna.storages.JournalStorage(optuna.storages.journal.JournalFileBackend(...))`, Optuna 4.9.0.
- Every search ran in its own process. Parameters were compared as exact floats.

| Check | One sampler per process, seed 20261222 | Fresh sampler per batch, seed 20261222 + batch index |
|---|---|---|
| Replay: two searches, 100 trials | pass | pass |
| Resume after 1 batch | **FAIL**: differs from trial 20 | pass |
| Resume after 2 batches | pass | pass |
| Resume after 3 batches | **FAIL**: differs from trial 60 | pass |
| Resume after 4 batches | **FAIL**: differs from trial 80 | pass |
| Control: seed + 1000 shares none of 99 non-enqueued trials | pass | pass |

- **Why.** The TPE sampler keeps two random generators in memory, its startup sampler's and its own, and the journal saves neither. A restarted process starts both from the seed again. Each failure begins at the first trial after the restart.
- **Why resume after 2 batches passes anyway.** 40 trials is exactly where TPE takes over from the startup trials, so its own generator hasn't drawn yet. The handoff asked for that check only, and the first run (361809) passed both schemes there. Resume after every other boundary was added, with the control, before the verdict.
- **Consequence for the driver:** the calibration driver must use a fresh sampler per batch, seeded 20261222 + batch index. Then plan §5.2's exact-replay claim holds, also after a resume at a batch boundary.
- Not tested: resuming from a job killed in the middle of a batch. The journal would then hold unfinished trials, and the driver needs a rule for those.

---

## Mackey-Glass baselines at horizon 6 (2026-12-24)

**Characterization, for the gate rule (DEBT TD3; user: "Yes, compute the memoryless predictor's error").** No reservoir. Four series from `tasks/mackey_glass/mg.c` (standard parameters, RK4 step 0.01, constant pre-history 0.6, 0.9, 1.2 and 0.75, first 1000 time units discarded, one sample per time unit), 200 000 samples each. Every predictor is fitted on the 0.6 series and scored on the other three. It is also scored on their 117 disjoint 5000-step windows, the task's test length. NRMSE is normalized by the target's std over the part scored. Code: `analysis/mg_baselines/` (`dump_series.c`, `mg_baselines.py`). Rebuilt from the saved files, the generator reproduced the first series byte for byte.

| Predictor of x_{n+6} | NRMSE, out of sample (3 series) | 5000-step windows: min / median / max |
|---|---|---|
| Persistence, x_n | 0.8193 | 0.816 / 0.819 / 0.822 |
| Linear in x_n | 0.7474 | 0.745 / 0.747 / 0.749 |
| Polynomial in x_n, degree 3 / 9 / 25 | 0.7356 / 0.7333 / 0.7326 | 0.734 / 0.733 / 0.733 (medians) |
| Binned mean of x_{n+6} given x_n, 50 / 100 / 200 bins (memoryless optimum) | 0.7319 / 0.7317 / 0.7318 | 0.730 / 0.732 / 0.734 (100 bins) |
| Linear in the last k values, k = 2 / 4 / 8 / 17 / 34 (uses memory) | 0.370 / 0.198 / 0.136 / 0.117 / 0.110 | not computed |

- The autocorrelation at lag 6 is ρ = 0.6643–0.6645 on all four series. Persistence matches √(2(1 − ρ)) = 0.8192 and the linear fit matches √(1 − ρ²) = 0.7473, as they must. The scratch value of 2026-12-17 (0.820) is confirmed.
- **The best memoryless predictor is 0.732.** Binning settles at 50–200 bins, and 400 bins starts to overfit (0.7307 on the fitting series, 0.7322 out of sample). Polynomials approach it from above.
- For comparison: the best α = 1 spiking probe (0.214, a test score, seed 1, λ = 0.01) and the linear-control reservoir (about 0.29) are both worse than a linear readout of the last 4 values of x (0.198).

---

## Candidate activity rules scored on the probe points (2026-12-21)

**Characterization; draft rules, none decided (DEBT TD20; user: "draft the candidate rules and score them. Be sure to use cite your arguments").** No new simulation: the 33 saved OP2 files in `results/op1_probe_2026-12-18/` (32 distinct points; α = 1 seeds 1–3, α = 0.3 seeds 1–3) were rescored. Source: `analysis/score_activity_rules.py`. Its recomputed in-band fraction matches the stored `frac_in_band_0.02_0.15` exactly at every point. Literature quotes and pages are in DEBT TD20 (the three reading-round bullets). Below, "Brunel", "Roxin" and so on refer to those entries.

### Two findings from the per-neuron data that the rules use

Pooled over all 13,200 neurons of the 33 runs:

| Rate (spikes/step) | Neurons | γ estimates agree (flag 0) | Median V̄ | V̄ ≥ V_th (mean-driven) |
|---|---|---|---|---|
| 0 (silent) | 577 | — | −0.91 | 0% |
| (0, 0.002) | 415 | 1.7% | −0.16 | 0% |
| 0.002–0.01 | 658 | 23–37% | 0.09 | 0% |
| 0.01–0.02 | 945 | 54.5% | 0.29 | 0% |
| 0.02–0.05 | 3203 | 75.7% | 0.64 | 2.6% |
| 0.05–0.10 | 4293 | 93.9% | 1.11 | 69.4% |
| 0.10–0.15 | 1975 | 97.3% | 1.67 | 99.0% |
| 0.15–0.20 | 745 | 97.9% | 2.25 | 99.7% |
| > 0.20 | 389 | 98–100% | 3.1–5.1 | 100% |

- **A measured basis for the lower rate edge.** γ agreement (TD9's three-step-size test at the 10% tolerance) is 55% at 0.01–0.02, 76% at 0.02–0.05 and ≥ 94% above 0.05. Below 0.02, most neurons' γ, and so their contribution to g₀, can't be measured reliably. The theory document gives the same edge from the other side: its closed forms "fail for neurons near threshold" (Limitations, "Linearization"), and its "Threshold crossings" subsection says near-silent neurons can switch off or on under a fault.
- **A cited basis for the upper rate edge.** V̄ = G_DC(Ī + b) is the mean drive in threshold units (theory, Eq. for V̄_j; V_th = 1). V̄ < V_th means the mean input is subthreshold and spikes come from fluctuations: the fluctuation-driven regime in which "highly irregular spiking activity occurs" (Roxin p. 16217; Brunel's AI state; Maass 2002 and 2007 also set their background current below threshold, though they don't say why). Above about 0.10 spikes per step almost every neuron here is mean-driven (99%). Roxin p. 16222 says the high-rate tail leaves "the fluctuation-driven regimen". By this criterion the edge would be nearer 0.10 than the plan's 0.15. V̄ is defined through G_DC(α), so the criterion means the same thing at every order.
- **Our reservoirs are only partly fluctuation-driven.** 22–68% of all neurons are mean-driven at every point, and mean CV at α = 1 is 0.47–0.89 at `input_strength` ≤ 1.0 (previous entry), well below Brunel's "close to or higher than one" (p. 188). So a strict asynchronous-irregular test would reject most α = 1 points that meet the plan's rule. The next block explains why it can't be applied yet.

### What can't be scored from stored data

- **Irregularity:** the CV is inflated by the slowly varying shared input (handoff, open question 2) and at low α by intrinsic adaptation (Teka p. 3). A local measure (Shinomoto's LV; not read, not in Zotero) and per-neuron values are needed: a `regime.c` change and a rerun.
- **Asynchrony:** raw correlation includes the input-locked part. At 10-step bins it is 0.21–0.25 at α = 0.3, against 0.006–0.20 at α = 1, consistent with Teka's finding that reliability rises as α falls (p. 7). Renart's method, correlation about each neuron's time-varying mean activity (ms p. 3), needs repeated input presentations: a code change and new runs.
- **Silent by default:** needs `spectral_radius` = 0 runs, which don't exist. All rules below count every silent neuron, which is conservative. The 2026-12-18 nesting result says excluding only default-silent neurons would change little.
- **Stationarity** (OP3; Brunel p. 184) passes at all 32 points, so it is included but doesn't discriminate here.

### The three candidate rules

| Rule | Parts | Basis of each part |
|---|---|---|
| **A: plan band, edges re-justified** | ≥ 70% of all neurons at 0.02–0.15 spikes/step | Lower edge: γ measurability (table above) and the theory's near-threshold failure. Upper edge: onset of mean-driven firing (Roxin pp. 16217, 16222; V̄ table), which suggests 0.10 rather than 0.15. **70%: no citation or measurement basis.** |
| **B: rate distribution (Roxin)** | silent ≤ 10% of all neurons; interquartile range of ln(rate) over active neurons ≤ 1.376; stationary (OP3) | Silent cap: about 10% silent neurons in O'Connor et al. 2010, treated as a separate component (Roxin p. 16224). Spread: a broad, skewed rate distribution is the signature of the fluctuation-driven regime (Roxin p. 16217); the cutoff is the interquartile range of a lognormal with Roxin's reference variance of ln(rate) of 1.04 (from Hromádka 2008; p. 16221). Stationarity: Brunel p. 184; the theory's "stationary asynchronous state". **Weakness:** both numbers are cortical statistics, not derived for a reservoir. |
| **C: measurement** | spread of g₀·G_DC across the γ estimation choices (default, median, 2h slope, flagged neurons zeroed, silent zeroed; `td9_variants`) ≤ 5%; silent ≤ 10%; stationary | The plan matches g₀·G_DC across α within 5% (§5.2), so an operating point whose g₀·G_DC moves more than that with an arbitrary estimation choice can't be matched meaningfully. **Weakness:** it depends on how TD9 is settled, and it is noisy near the cutoff (same point, three seeds: 1.5%, 6.0%, 4.1%). |

### Scores (per seed; highest g₀·G_DC that meets the rule, at (`spectral_radius`, `input_strength`, `bias`) in each order's units)

| Rule | α = 1, seed 1 | α = 1, seed 2 | α = 1, seed 3 | α = 0.3, seeds 1 / 2 / 3 |
|---|---|---|---|---|
| A | 0.530 (1.0, 1.0, 0.08); 12/22 pass | 0.554 (0.75, 0.3, 0.11); 2/2 | 0.571 (1.0, 1.0, 0.08); 2/2 | 0.442 / 0.444 / 0.447 (0.589, 0.589, 0.216); 2/2 each |
| B | 0.530 (1.0, 1.0, 0.08); 13/22 | 0.554; 2/2 | 0.571; 2/2 | 0.442 / 0.444 / 0.447; 2/2 each |
| C | 0.588 (1.0, 0.6, 0.10); 9/22 | 0.550 (1.0, 1.0, 0.08); 1/2 | 0.571; 2/2 | 0.442 / 0.444 / 0.447; 2/2 each |

**Every miss** (α = 1, seed 1 unless marked; g₀·G_DC, then the point):
- **A:** 0.789 (1.5, 0.3, 0.10); 0.754 (1.5, 0.6, 0.10); 0.588 (1.0, 0.6, 0.10); 0.566 (1.0, 0.6, 0.08); 0.561 (1.5, 1.5, 0.02); 0.558 (1.25, 1.0, 0.05); 0.492 (1.5, 1.5, 0.0); 0.482 (1.1, 1.0, 0.05); 0.474 (1.5, 2.5, −0.02); 0.458 (1.25, 1.5, 0.02). All miss on the in-band fraction (0.345–0.688).
- **B:**
  - Both silent and spread: 0.789, 0.754 (silent 0.158, 0.145; IQR 2.01, 1.94).
  - Spread only: 0.588 (1.41), 0.566 (1.40), 0.561 (1.59), 0.558 (1.42), 0.492 (1.69), 0.474 (1.55), 0.458 (1.43).
  - B passes 0.482 (1.1, 1.0, 0.05), which A rejects (in band 0.688; IQR 1.24, silent 0.062).
- **C:**
  - Both spread and silent: 0.789, 0.754 (spread 0.153, 0.084).
  - Spread only: 0.561 (0.103), 0.558 (0.094), 0.492 (0.191), 0.482 (0.149), 0.478 (0.6, 0.3, 0.11: 0.064), 0.474 (0.131), 0.458 (0.170), 0.438 (1.0, 1.5, 0.05: 0.122), 0.417 (0.75, 1.0, 0.08: 0.117), 0.388 (0.6, 1.0, 0.11: 0.0502), 0.377 (0.5, 0.6, 0.12: 0.063); seed 2: 0.554 (0.75, 0.3, 0.11: 0.060).

### What it shows

- **The common target is bounded by α = 0.3 under every rule, at about 0.44 (lowest seed 0.442), but for a data reason, not a rule reason.** The only α = 0.3 points with OP2 are the six that met the plan's rule. α = 0.3 activity runs at `spectral_radius` 0.4–0.75 (α = 1 units) have ≤ 10% silent neurons (e.g. 0.6, 1.0, 0.08: 7.0% silent, in band 0.48), so B or C might accept them at a higher gain. This is untested: it needs OP2 runs there.
- **At α = 1, B accepts almost the same set as A** (one extra point, and the same highest gain per seed). Its parts carry citations where A's 70% does not.
- **C reaches higher at α = 1, seed 1 (0.588), only at a point not run on seeds 2–3.** It also rejects several low-gain points that A and B accept, because their g₀·G_DC depends on the γ choice by more than 5%.
- **No rule reaches the plan's proposed 0.8.** Both high-gain points fail every rule, on two parts each.

---

## Firing-regime descriptors: irregularity and synchrony in OP2 (2026-12-18)

DEBT TD20 (an activity rule based on the asynchronous irregular state; user: "Yes, add the CV and synchrony measures to OP2"). Sources: `harness/regime.{h,c}`, `tests/tasks/regime_unit.c`, `regime_check.py`, run by `run_op2.sh`. `mg_op2` writes a `regime` block: the mean, mean-square and median CV of the interspike intervals (neurons with ≥ 10 intervals in the window), and the mean Pearson correlation of spike counts over all pairs of neurons with non-constant counts, in bins of 1, 2, 5 and 10 steps (Kumar et al. 2008, §2.6, who use 2 ms bins at τ_rest = 15 ms, about 0.13 τ_m, and warn of bin-size dependence). Reported only; no rule is applied.

**Outcome: pass**, after one test criterion was corrected (below).

| Check (synthetic spikes, known answers) | Criterion | Value |
|---|---|---|
| R1: 100 independent Bernoulli trains, p 0.02–0.15: mean CV against the mean of √(1 − p) | within 2% | −0.18% |
| R2: 50 regular trains: mean CV | exactly 0 | 0 |
| R3: neuron and pair counts (silent excluded; regular trains' 10-step counts constant) | exact | exact |
| R4: independent trains: mean correlation, every bin | \|·\| ≤ 0.003 | ≤ 0.00023 |
| R5: shared drive (copy probability 0.5): mean correlation, known c² = 0.25 | within 3 replicate sd: 0.017, 0.019, 0.025, 0.032 | 0.2438, 0.2440, 0.2349, 0.2397 |
| numpy recomputation of every C value, both sets | counts exact, values 1e-12 relative | counts exact, max difference 1.0e-14 |

**R5 failed as first written** (±0.01 at every bin, fixed before running): 0.2349 at 5-step bins. The numpy recomputation matched the C code to 1.0e-14, so the code was right; the tolerance was not. All 200 neurons share one master train, so the pairs' sampling errors move together and don't average out. 40 independent replicates of the same model (numpy) gave means of 0.2491–0.2495 with spreads of 0.0056, 0.0063, 0.0081 and 0.0104 at the four bin widths; 0.2349 is 1.9 spreads from 0.25. The criterion is now 3 spreads per bin; the original values are kept in the test's header.

**On the untuned TK1c config (seed 1), reported:** mean CV 0.455 over 261 neurons; mean pairwise correlation 0.038, 0.072, 0.143, 0.183 at 1, 2, 5, 10-step bins (bursty firing: well below Poisson-like irregularity, and correlation growing with bin width).

**Probe points rescored (characterization).** `mg_op2` rerun on the 33 OP2 points of the OP1 probes (entry below; 32 distinct, since α = 1, (1.0, 0.6, 0.08) is in both grids and its two runs agree exactly). All earlier OP2 fields came out unchanged. Selected rows (`spectral_radius`, `input_strength`, `bias` in each order's own units):

| α | Point | Seed | g₀·G_DC | in band | silent | mean CV | corr, 1-step bins | corr, 10-step bins |
|---|---|---|---|---|---|---|---|---|
| 1 | 0.5, 0.6, 0.12 | 1 | 0.377 | 0.930 | 0.005 | 0.640 | 0.0037 | 0.024 |
| 1 | 0.75, 0.3, 0.11 | 1 / 2 / 3 | 0.530 / 0.554 / 0.553 | 0.767 / 0.815 / 0.750 | 0.04 / 0.02 / 0.04 | 0.487 / 0.500 / 0.482 | 0.0012 / 0.0015 / 0.0020 | 0.007 / 0.008 / 0.011 |
| 1 | 1.0, 1.0, 0.08 | 1 / 2 / 3 | 0.530 / 0.550 / 0.571 | 0.705 / 0.745 / 0.720 | 0.04 / 0.04 / 0.05 | 0.832 / 0.824 / 0.801 | 0.017 / 0.017 / 0.016 | 0.092 / 0.092 / 0.090 |
| 1 | 1.0, 1.5, 0.05 | 1 | 0.438 | 0.710 | 0.07 | 0.988 | 0.043 | 0.178 |
| 1 | 1.5, 0.3, 0.10 | 1 | 0.789 | 0.345 | 0.16 | 0.591 | 0.0001 | 0.006 |
| 1 | 1.5, 2.5, −0.02 | 1 | 0.474 | 0.575 | 0.10 | 1.236 | 0.068 | 0.195 |
| 0.3 | 0.589, 0.589, 0.216 | 1 / 2 / 3 | 0.442 / 0.444 / 0.447 | 0.795 / 0.807 / 0.772 | 0.01 / 0.003 / 0.005 | 0.968 / 0.987 / 0.996 | 0.047 / 0.047 / 0.053 | 0.223 / 0.239 / 0.247 |
| 0.3 | 0.589, 1.178, 0.216 | 1 / 2 / 3 | 0.410 / 0.423 / 0.424 | 0.715 / 0.723 / 0.725 | 0.015 / 0.003 / 0.007 | 1.179 / 1.153 / 1.141 | 0.066 / 0.063 / 0.063 | 0.214 / 0.213 / 0.216 |

- **Irregularity mostly follows `input_strength`, not the gain.** At α = 1, mean CV is 0.47–0.59 at `input_strength` 0.3, 0.63–0.70 at 0.6, 0.80–0.89 at 1.0 and 0.99–1.24 at 1.5–2.5. At α = 0.3 it is 0.97–1.18 at both settings. The two highest-gain points (0.754, 0.789) have CV 0.69 and 0.59.
- **Pairwise correlation also rises with `input_strength`,** and with bin width. That is expected in a driven reservoir: every neuron receives the same input u_n through its input weight, so part of the correlation is input-locked, not network synchrony. Brunel's and Kumar's asynchronous state is defined for networks without a shared time-varying signal, so a correlation cutoff would have to separate the two (e.g. the correlation left after removing the input-locked part, or compared against the same reservoir with the recurrence off). Not done.
- **The regime descriptors don't capture the rate spread** that blocked the high-gain points: at g₀·G_DC 0.79 the network is asynchronous (correlation 0.0001 at 1-step bins) and its CV is 0.59, but 16% of neurons are silent and 32% fire above 0.15.

---

## OP1 feasibility probe at α = 1: the activity target and g₀·G_DC = 0.8 conflict (2026-12-18)

**Characterization, before calibration; one seed (1), α = 1 only; judges nothing.** Done to prepare OP1 (user: "Let's focus the remainder of this session on getting everything ready for calibration"). Configs: the harness defaults (N 400, p 0.1, L 1024, τ_m 10, input tanh(x − 1), horizon 6) with `bias`, `input_strength` and `spectral_radius` varied, `fault_fracs = 0`, `lambda = 1e-2`. Activity from `mg_run` (`activity_train`, about 10 s per point; 90 points); g₀·G_DC from `mg_op2` (about 70 s; 12 points). Inputs and outputs were in the session scratchpad; every point can be rerun from the three values listed. **Update 2026-12-21:** the configs and JSONs of this probe, the mapping probe and the α = 0.3 follow-up were copied, before the scratchpad was cleared, to `results/op1_probe_2026-12-18/` (gitignored, so local to the laptop; its `README.md` says which subfolder holds which run). The `*_op2r.json` files there are the rescored OP2 runs with the `regime` block.

**Plan targets (§5.2):** ≥ 70% of neurons at 0.02–0.15 spikes per step, and g₀·G_DC within 5% of a common target, proposed 0.8 (D1a; RB3 adds 0.6 and 0.95).

**Activity scan** (best fraction in band over the biases tried: 0.06, 0.08, 0.10, 0.12, 0.15, 0.20 for `input_strength` ≤ 0.6; 0.02, 0.05, 0.08, 0.11 above):

| `spectral_radius` | `input_strength` 0.1 | 0.3 | 0.6 | 1.0 | 1.5 | 2.5 |
|---|---|---|---|---|---|---|
| 0.5 | 0.875 | 0.920 | 0.930 | – | – | – |
| 1.0 | 0.627 | 0.652 | 0.682 | 0.705 | 0.710 | 0.657 |
| 1.25 | – | – | – | 0.645 | 0.637 | 0.598 |
| 1.5 | – | – | – | 0.555 | 0.585 | 0.535 |
| 2.0 | 0.237 | 0.260 | 0.270 | – | – | – |

**g₀·G_DC with activity** (OP2; γ by the current rule, slope(h)):

| `spectral_radius`, `input_strength`, `bias` | g₀·G_DC | in band | silent | γ step sizes agree (10%) |
|---|---|---|---|---|
| 0.5, 0.6, 0.12 | 0.377 | 0.930 | 0.005 | 0.87 |
| 0.75, 0.6, 0.10 | 0.485 | 0.835 | 0.03 | 0.81 |
| 1.0, 0.6, 0.08 | 0.566 | 0.682 | 0.04 | 0.79 |
| 1.0, 0.6, 0.10 | 0.588 | 0.667 | 0.04 | 0.82 |
| 1.0, 1.5, 0.05 | 0.438 | 0.710 | 0.07 | 0.74 |
| 1.25, 1.0, 0.05 | 0.558 | 0.645 | 0.06 | 0.76 |
| 1.25, 1.5, 0.02 | 0.458 | 0.637 | 0.09 | 0.65 |
| 1.5, 0.3, 0.10 | 0.789 | 0.345 | 0.16 | 0.66 |
| 1.5, 0.6, 0.10 | 0.754 | 0.345 | 0.14 | 0.79 |
| 1.5, 1.5, 0.00 | 0.492 | 0.557 | 0.10 | 0.66 |
| 1.5, 1.5, 0.02 | 0.561 | 0.585 | 0.07 | 0.74 |
| 1.5, 2.5, −0.02 | 0.474 | 0.575 | 0.10 | 0.71 |

**What it shows:**
- **No point tried meets both targets.** Raising `spectral_radius` raises g₀·G_DC but spreads the rates both ways. At g₀·G_DC 0.79, 16% of neurons are silent, 18% fire below 0.02 and 32% above 0.15; even a band of 0.01–0.3 would hold only 58%. Of the points measured with OP2, those with ≥ 70% in band reach at most 0.485 (at 83.5%); the nearest misses are 0.566 and 0.588, at 68.2% and 66.7% in band.
- **A stronger input doesn't help.** It narrows the rate spread a little, but lowers γ (input fluctuations smooth the rate curve), so g₀·G_DC falls: at `spectral_radius` 1.5, `input_strength` 1.5 gives 0.561 against 0.754 at 0.6.
- **Fault-free NRMSE** (reported only) improves with `input_strength`: best 0.214 at 2.5 and 0.248 at 1.5, against 0.366 at 0.6 (over all points scanned).
- **Not tried:** other biases outside −0.02 to 0.20, and anything outside the three calibration knobs (connectivity, N, the E/I split), which the plan fixes.
- So the 0.8 target (D1a) and the activity rule conflict at α = 1 with this architecture, on this seed. Recorded as DEBT TD20 (user decision, before OP1).

**Mapping probe, α = 1 and 0.3 (2026-12-18, user: "Yes, run the mapping probe on the laptop.").** `analysis/op1_probe.py --alpha 1.0 0.3 --jobs 6 --cand 0.68`, about 70 CPU-minutes. Grid in α = 1 units, multiplied at α = 0.3 by G_DC(1)/G_DC(0.3) = 1.963 (plan §5.2 step 1): `spectral_radius` 0.6, 0.75, 0.9, 1.0, 1.1, 1.25; `input_strength` 0.3, 0.6, 1.0; `bias` 0.05, 0.08, 0.11, 0.14. Stage A: activity on seed 1 at all 72 points per α. Stage B: OP2 (seed 1) at each (`spectral_radius`, `input_strength`) whose best bias puts ≥ 68% in band. Stage C: the two highest-gain points meeting the activity rule, on seeds 2 and 3 as well, judged per seed. Outputs were in the scratchpad; the script is resumable and reruns them.

- **α = 1:** 9 of 11 OP2 candidates meet the activity rule on seed 1; the highest g₀·G_DC among them is 0.530 (two points). The point just above, 0.566, has 68.2% in band.

  | Point (`spectral_radius`, `input_strength`, `bias`) | Seed | g₀·G_DC | in band | activity rule | γ agree at 10% (target ≥ 80%) |
  |---|---|---|---|---|---|
  | 1.0, 1.0, 0.08 | 1 | 0.530 | 0.705 | met | 0.84 |
  | | 2 | 0.550 | 0.745 | met | 0.85 |
  | | 3 | 0.571 | 0.720 | met | 0.85 |
  | 0.75, 0.3, 0.11 | 1 | 0.530 | 0.767 | met | 0.77 (miss) |
  | | 2 | 0.554 | 0.815 | met | 0.75 (miss) |
  | | 3 | 0.553 | 0.750 | met | 0.78 (miss) |

  So at α = 1 the reachable gain with the activity rule met is about 0.53–0.57 on these seeds (seed-to-seed spread about ±4%, close to the 5% tolerance). At 1.0, 1.0, 0.08 every seed is only 0.5–4.5 points above 70%. Zeroing flagged neurons (TD9) lowers g₀·G_DC by 0.9–13% at the candidates (most at 1.1, 1.0, 0.05).
- **α = 0.3: inconclusive; no grid point meets the activity rule**, so no OP2 run was made. Best in band 0.552 (`spectral_radius` 0.6, `bias` 0.08, `input_strength` 0.3), falling steadily as `spectral_radius` rises (0.42 at 0.75, 0.34 at 0.9, 0.24 at 1.0). Above `spectral_radius` 0.6 the best bias is the lowest tried (0.05), so the optimum lies **outside the grid**, at a lower `spectral_radius` and bias than DC normalization predicts. The rates split two ways: at `spectral_radius` 1.0, 21–26% silent while the mean rate is 0.17. So DC normalization from α = 1 is a poor starting point at α = 0.3; the reachable gain there is unknown.
- **α = 0.3 follow-up (user: "Yes, run the α = 0.3 follow-up on the laptop.").** Two runs of `op1_probe.py --alpha 0.3`, same stages, `--inp 0.3 0.6 1.0`: first `--sr 0.3 0.4 0.5 0.6 --bias -0.02 0 0.02 0.05` (48 points; every best bias was the highest tried, 0.05, and the best in band was 40.5%), then the remaining gap `--sr 0.3 0.4 0.5 --bias 0.08 0.11 0.14` (27 points). About 40 CPU-minutes for both.
  - Only `spectral_radius` 0.3, the lowest tried, meets the activity rule (bias 0.11, with `input_strength` 0.3 or 0.6). At 0.4 and 0.5 the best are 62.0% and 59.3% in band.

  | Point (`spectral_radius`, `input_strength`, `bias`; α = 1 units, × 1.963) | Seed | g₀·G_DC | in band | activity rule | γ agree at 10% |
  |---|---|---|---|---|---|
  | 0.3, 0.3, 0.11 | 1 | 0.442 | 0.795 | met | 0.96 |
  | | 2 | 0.444 | 0.807 | met | 0.92 |
  | | 3 | 0.447 | 0.772 | met | 0.94 |
  | 0.3, 0.6, 0.11 | 1 | 0.410 | 0.715 | met | 0.95 |
  | | 2 | 0.423 | 0.723 | met | 0.93 |
  | | 3 | 0.424 | 0.725 | met | 0.94 |

  - So at α = 0.3 the reachable g₀·G_DC with the activity rule met is about 0.44–0.45 on these seeds; the frontier lies between `spectral_radius` 0.3 (met, 77–81% in band) and 0.4 (62%), and the bias grid is coarse (steps of 0.03), so a finer search may gain a little. In-band activity falls as `spectral_radius` rises, so lower values would give lower gain.
  - γ step sizes agree far better than at α = 1 (92–96% at 10%), and zeroing flagged neurons changes g₀·G_DC by at most 3%.
  - The calibrated `spectral_radius` here is about 0.3/1.0 of what DC normalization from α = 1's best point would give: at low orders the procedure's step 1 overshoots badly, and the search must start from a probe, not from DC normalization.
- **Across both orders:** a common target with the activity rule met must be at most about 0.44 (set by α = 0.3; α = 1 reaches 0.53–0.57). α = 0.1 and 0.2, where G_DC is smaller still (1.76, 3.18), are untested and may set a lower bound.

**TD9 evidence (γ for flagged neurons).** `mg_op2` now also reports g₀·G_DC under the alternative rules and the agreement fraction at looser tolerances (`op2.td9_variants`; original fields unchanged, `run_op2.sh` and `run_mean_shift.sh` pass):
- At the 12 points above (all far denser than the untuned config), 65–87% of active neurons pass the 10% agreement (≥ 80% is the plan's target), against 6% in the sparse untuned config; at 20%, 85–97%.
- Median of the three slopes and slope(2h) give g₀·G_DC within 4.1% of the current slope(h) rule at every point (median within 0.8%); never-firing neurons set to 0 changes it by at most 0.3%; flagged neurons set to 0 lowers it by 0.9–15% (most at `spectral_radius` 1.5).
- In the untuned config (seed 1): slope(h) 0.188, median 0.190, slope(2h) 0.192, flagged → 0 0.059, silent → 0 0.189. Its flagged neurons' slope disagreement goes both ways (40% bend up, 30% down), with median spike-count differences of 42, 91 and 203 behind the h/2, h and 2h slopes: so not few-spike counting noise, more likely the jagged rate curve of bursty firing.

---

## Mean-shift prediction tool: δ*_L(S), m(S) and M(α) (2026-12-18)

Tracker item TD17. Sources: `analysis/mean_shift.py` (the prediction), `tests/tasks/td17_check.py`, `run_mean_shift.sh` (about 75 s), configs `td17_linear_a10.cfg`, `td17_linear_a05.cfg`, `td17_states.cfg`. `mg_run` now writes the readout weights, each neuron's mean post-reset V (training window, and per fault level over the test window), the test target's mean and std, the mean prediction per level, and optionally W. The readout bias is now printed to 17 digits (was 10), which the tool's consistency check needed. TK1, FP1, the OP2 tooling and the ridge numerics check were rerun afterwards: same outcomes and numbers as before.

**What it computes** (metrics document, "Predicted mean shift"; theory eq:dstar and Section 9): for each fault level of a run, δ = (A_UU − ε_L Id)⁻¹ W_US r_S; the readout-state shift dV = (1 − G_DC κ̄ γ) δ, with κ̄ each neuron's mean reset size, from mean V = V̄ − G_DC κ̄ r on the golden window; Δȳ = w_U·dV − w_S·(mean V_S); m = |Δȳ|/σ_y; M(α) = the seed mean of m at each f. Also reported: "free" (dV = δ, no post-reset correction) and "as written" (the metrics document's w_S·x̄_S, the free-potential mean, for the direct channel). Open choices: DEBT TD19.

**Outcome: pass** (judged checks).

| Check | Criterion | Value |
|---|---|---|
| δ* against LF1's measured steady states (α 0.5 and 1.0, L = 256, matched and fixed, 3 levels each) | ≤ 1e-8 | max 1.7e-13 |
| Linear reservoir, α = 1, seeds 1 and 2, f = 0.05, 0.1, 0.2, 0.4 (golden = f = 0 test window): survivors' measured mean-V shift vs δ | ≤ 1% at every seed and level | 1.5e-4 to 2.5e-4 |
| Same: measured mean output shift vs Δȳ | ≤ 1% at every seed and level | 1.3e-5 to 3.5e-4 |

The 1% was fixed before running: the linear model is exact for this neuron, so only the finite window's edge effect separates the two.

**Reported:**
- **Linear, α = 0.5** (long memory, not judged): state 7e-5 to 9e-5, output 7e-5 to 1.1e-4.
- **Linear, α = 1, golden = training window** (what the pre-registration would use): state 9e-5 to 1e-4, output 1.2e-5 to 4.2e-4. So the train-to-test window difference costs little here.
- **Spiking preview, untuned TK1c config with fault levels, seed 1** (sparse, bursty; one seed; judges nothing; this is what MX1 will do on calibrated configs):

| f | 0.05 | 0.10 | 0.20 | 0.40 |
|---|---|---|---|---|
| m, measured | 0.493 | 0.194 | 0.185 | 1.162 |
| m, free (no post-reset correction) | 0.497 | 0.204 | 0.202 | 1.187 |
| m, corrected | 0.488 | 0.249 | 0.294 | 1.029 |
| m, metrics document as written | 0.567 | 0.095 | 0.049 | 1.533 |
| direct channel, in σ_y (measured exactly) | −0.477 | +0.338 | +0.490 | −0.586 |
| propagated channel, measured | −0.016 | −0.143 | −0.307 | −0.581 |
| propagated, free / corrected | −0.019 / −0.011 | −0.135 / −0.090 | −0.288 / −0.195 | −0.601 / −0.443 |

- What this shows, for one untuned seed only:
  - The output shift is a sum of a large direct channel, which uses the golden mean V of the removed neurons and is exact, and a propagated channel, which is the theory's prediction.
  - The uncorrected prediction of the propagated channel is within 3.5–25% of the measured one (25% at f = 0.05, 5.9%, 6.3% and 3.5% at 0.1, 0.2, 0.4).
  - The post-reset correction makes it worse, 24–37% too small. Its factor 1 − G_DC κ̄ γ has median 0.62 over firing neurons (range −0.008 to 1).
  - Neuron by neuron the prediction is poor in both forms (relative error 1.0 to 1.6). Only the readout-weighted sum agrees.
  - The metrics document's direct channel (free-potential mean x̄_S) is wrong for a post-reset readout: it misses the measured m by a factor of 2 to 4 at f = 0.1 and 0.2.
  - Silent neurons' V̄ (from OP2) and mean V (from `mg_run`) agree to 4.8e-4, as they should without resets.

---

## Mackey-Glass input encoding and horizon changed; TK1, FP1, OP2 tooling rerun (2026-12-17)

**User decisions (2026-12-17; `DEBT.md` TD5):** the input is u_n = tanh(x_n − 1), Jaeger's encoding (2001, GMD Report 148, §6.1), and the horizon is 6 steps (was 1). The target stays x_{n+6}, untransformed.

**Change:** `tasks/mackey_glass/mg_task.{h,c}`. A new key `input_encoding` (`tanh_shift`, the default, or `raw`); `horizon` now defaults to 6. The input is held in its own array; the target still points into the series. Run JSON records `"mg": {..., "input_encoding": "tanh(x-1)"}`. `run_tk1.sh` now also checks that every TK1 run reports these defaults.

**Backward compatibility: pass.** With `input_encoding = raw` and `horizon = 1` added, the eight `mg_run` runs of TK1 and FP1 (all three TK1c configs, all five FP1 runs) give JSON identical to the runs saved before the change, apart from the new `input_encoding` field and the provenance block.

**Outcomes with the new defaults** (seed 1, the untuned configs): TK1 fails on TK1c only, as before; FP1 passes; the OP2 tooling passes (H5, OP3 unit, replay identity 0 mismatches, mean-input identity 6.7e-15, golden run = `mg_run`'s window); the ridge numerics check passes on all three configs (same λ chosen; on the linear control, predictions within 4.1e-8 std(y) and null-direction weight ≤ 7.9e-4 |W|, the same limits as before).

| Number (seed 1) | Before (raw, horizon 1) | After (tanh(x − 1), horizon 6) |
|---|---|---|
| TK1c, plan readout, test NRMSE (criterion < 0.1) | 0.536 (fail) | 0.595 (fail) |
| Readout + input u_n, reported | 0.068 | 0.272 |
| Linear control, reported | 0.045 | 0.293 |
| Persistence, x_{n+h} = x_n (from a 50,000-time-unit series) | 0.146 | 0.820 |
| Mean rate; in band 0.02–0.15; silent | 0.071; 0.23; 0.51 | 0.009; 0.18; 0.25 |
| OP2: active neurons (r > 0) | 196 | 300 |
| OP2: γ step sizes agree (plan target ≥ 80%, judged after OP1) | 87.2% (25 flagged) | 5.7% (283 flagged) |
| OP2: g₀·G_DC | 0.31 | 0.19 |
| OP2: mean-input identity without the edge term | 1.3e-4 | 6.7e-15 |
| OP3: active neurons stationary (10 / 5 / 20 batches per half) | 100 / 96.9 / 100% | 100 / 100 / 100% |

**What changed and why** (diagnosis on the untuned config, not a verdict):
- **Fewer silent neurons, as expected:** 51% → 25%. The raw input's mean of 0.93 had driven the neurons with negative input weights below threshold.
- **The network now fires in sparse bursts.** A scratch count of spikes per step over the 10,000-step window (not kept as a test): 70.1% of steps have no spike at all, 6.5% have 20 or more, at most 42 in one step, mean 3.6. Before: no silent steps, 84.8% with 20 or more, mean 28.4. The untuned bias (0.06) was picked with the raw input's DC drive present; without it, the neurons sit below threshold and fire only when the recurrence synchronizes them. OP1 retunes the bias.
- **γ flags:** before, flags were concentrated in slow neurons (86–100% flagged below rate 0.02; 0% above 0.15). Now 93–96% are flagged in every rate band, with median rate 0.009 (about 90 spikes in the window). This fits counting noise plus burst-locked firing, where a small input shift changes the rate in steps. It is a risk for the OP2 acceptance target (≥ 80% agree) and for TD9, if calibrated configs are sparse too.
- **Edge term:** it corrects for the spikes on the steps just before and at the end of the window. With 70% of steps silent, those steps likely carry no spikes (the first and last window steps had none), so the term vanishes and both forms of the identity agree.
- **Thresholds:** the TK1c sanity threshold and the Mackey-Glass gate (NRMSE ≤ 0.1) were set for a 1-step horizon; at 6 steps the linear control reaches 0.29. Both must be restated after OP1 (TD3).

---

## Readout solve: ridge numerics at small λ (2026-12-17)

**Changed the solver after a fail; now passes.** Tracker item TD7, now resolved; the details are in `DEBT.md`.

- Sources (`tests/tasks/`):
  - `ridge_numerics_dump.c` runs exactly `mg_run`'s training run and λ selection;
  - `ridge_numerics_check.py` re-solves each λ with numpy's SVD;
  - `run_ridge_numerics.sh` runs it on the three TK1c configs at seed 1, or on given configs.
- Criteria, per config:
  1. the chosen λ is the same;
  2. at the chosen λ, the predictions agree to 1e-6 std(y);
  3. no weight on the null directions.
- **First run, with the normal-equation (Cholesky) solve: 2 of 3 configs passed; the linear control failed.**
  - Cholesky refused λ ≤ 1e-12.
  - At 1e-11 it was off by 5.3e-5 std(y).
  - So it chose 1e-11 against the SVD's 1e-14.
  - On the spiking configs it agreed to 2e-11 std(y) wherever it ran, with the same λ chosen.
- **The fix:** `hr_ridge_path` solves all λ from one SVD and gives zero weight to singular values below max(T, F)·ε·s_max, which are rounding noise.
  - A version without that cut passed this check but worsened TK1's ridge check from 3.4e-12 to 5.3e-10: a zero feature column received weight.
  - On the spiking features, the no-cut solution at λ = 1e-14 puts 44% of the weight's norm on null directions. That weight would act once faults wake a silent neuron.
- **Final run: 3 of 3 pass.**

| Config (seed 1) | λ chosen (both) | Max prediction difference / std(y) | Null weight / tolerance |
|---|---|---|---|
| spiking, plan readout | 1e-2 | 5.9e-14 | ≤ 1.4e-13 / 1e-10 |
| spiking, plus input feature | 1e-1 | 2.1e-14 | ≤ 1.9e-14 / 1e-10 |
| linear control | 1e-14 (grid edge) | 1.2e-8 | ≤ 2.0e-8 / 7.6e-4 |

- **Criterion 3 was changed once.**
  - It was first written as a fixed 1e-10, and the linear control failed it, at 2e-8.
  - Two correct SVDs agree on the null directions only to about ε × condition number (3.4e11 there).
  - So the tolerance is now max(1e-10, 10·ε·cond).
  - On the linear control that tolerance (7.6e-4) is above the no-cut solution's 7.3e-4, so there criterion 3 can't distinguish the fix from no fix. On the spiking configs it can.
- **Effect on earlier results** (TK1 rerun): TK1a, TK1b and the ridge check pass (3.4e-12); the spiking TK1c numbers are unchanged (0.5363; 0.0679 with the input feature). The **linear control's NRMSE moves from 0.060 to 0.045** (λ 1e-14). TK1c still fails.
- FP1, OP2 and all `mg_run` / `mg_op2` outputs were bitwise identical before the solver change. That comparison covered the provenance and fingerprint changes and moving the segment code into `mg_task.c`.

## Provenance and the pairing fingerprint (2026-12-17)

Tracker items TD11 (resolved) and TD8 (in progress). Every run's `"meta"` now has:
- SPIRES's dirty flag, ignoring the rebuilt `lib/libspires.a`;
- a hash of any uncommitted SPIRES diff;
- a hash of the linked library;
- this folder's dirty flag, limited to code;
- a hash of the binary's sources (`src_sha`).

**Checked:** `spires_dirty` "no", `spires_diff_sha` "none" (SPIRES at `fc80df2`, only the library rebuilt); `spires_lib_sha` = `sha256sum`; `src_sha` recomputed by hand.

Runs also record `reservoir_shape_hash`: the signs of W, then raw W_in. It is equal across α for one seed even when `spectral_radius` and `input_strength` differ, as they will after calibration. **FP1i: pass** (see FP1 below).

## H6: scalar step response (2026-12-17)

**Pass, all 6 rows.**

- Source: `tests/tasks/h6_step_response.c`. It keeps the T3 check of 2026-12-01, which had covered one row, and extends it to every row of plan Appendix A.
- Setup: a one-neuron `FLIF_GL_LINEAR` reservoir (W = 0, checked), with bias 1 and zero input, so the drive is exactly 1.
- Checks per row:
  - SPIRES against an independent recursion in the test, every step;
  - settled at G_DC;
  - ε_L and G_DC to the table's digits;
  - T₁% exactly.

| τ_m | L | α | SPIRES vs recursion | V_final vs G_DC | ε_L | G_DC | T₁% (table) |
|---|---|---|---|---|---|---|---|
| 10 | 64 | 0.3 | 1.0e-15 | 1.4e-16 | 0.2209 | 3.117 | 131 (131) |
| 10 | 64 | 0.5 | 1.0e-15 | 1.4e-15 | 0.0704 | 5.869 | 159 (159) |
| 10 | 64 | 0.7 | 1.9e-15 | 6.3e-15 | 0.0182 | 8.463 | 133 (133) |
| 10 | 64 | 1.0 | 0 | 7.1e-16 | 0 | 10.000 | 44 (44) |
| 10 | 1024 | 0.5 | 6.1e-15 | 4.4e-15 | 0.0176 | 8.501 | 1268 (1268) |
| 100 | 64 | 0.9 | 1.5e-15 | 3.5e-14 | 0.0025 | 80.079 | 538 (538) |

## OP3 tool: stationarity of firing rates (2026-12-17)

**The tool passes its checks.** OP3 itself is judged on calibrated configs in OP1.

- Sources:
  - `harness/op3.{h,c}`;
  - `tasks/mackey_glass/mg_op2.c`, which now reports `"op3"`, and `"op3_sensitivity"` at 5 and 20 batches per half;
  - `tests/tasks/op3_unit.c` and `op3_check.py`, both run by `run_op2.sh`.
- The plan's wording leaves the batch length, the denominator and how the two halves' errors combine open. The provisional choices are tracker item TD18: 10 batches per half, √(se₁² + se₂²), over neurons that fired.
- **Synthetic test** (520 neurons, 10,000-step window, Bernoulli spikes):
  - neurons whose rate doubles halfway: 0 of 100 agree (pass);
  - stationary neurons: 397 of 400 agree, 99.2% (criterion ≥ 97%), max |z| 4.6 (pass);
  - silent neurons: not counted as active (pass);
  - numpy recomputation: counts identical, (500, 397, 417) (pass).
- **Reported on the untuned TK1c config (seed 1):** 196 of 196 active neurons agree (100%). Also 100% at 20 batches per half and 96.9% at 5.
- **Caveat:** at 10 batches per half, a batch is 500 steps, about half the neuron's memory (L = 1024). Correlations longer than a batch could make the error estimate too small (TD18).

## OP2 tooling (2026-12-17)

Sources: `harness/op2.{h,c}` (the measurement, any task), `tasks/mackey_glass/mg_op2.c` (Mackey-Glass driver), `tests/tasks/run_op2.sh` (H5 plus the checks below, about 70 s). `mg_task.{h,c}` now holds the task setup shared by `mg_run` and `mg_op2`. After that refactor, TK1's results were bitwise identical to before, and FP1 still passes.

**What it measures** (plan §5.6):
- The golden run is exactly `mg_run`'s training segment, with A1 logging.
- Per neuron, over the training window: rate, mean input, input std, and V̄ = G_DC(Ī + b).
- γ: each neuron is replayed alone with SPIRES's own `init_neuron`/`update_neuron` on its logged input, shifted by 0, ±h/2, ±h, ±2h (h = 0.2 σ_I). γ = slope(h)/G_DC. An active neuron is flagged if slope(h/2) or slope(2h) differs from slope(h) by more than 10%.
- Network: g₀ = ρ(W diag γ) by LAPACK, reported as g₀·G_DC, and the mean-input identity.
- Not yet included: δ*_L(S) and M(α), which need the readout and the post-reset correction (D11); they come with PR1.

**Outcome: pass** (`mg_op2` on `tk1c_states.cfg`, seed 1, untuned). The numbers below are for the raw input and horizon 1; for the current defaults see "Mackey-Glass input encoding and horizon changed".

| Check | Criterion | Value |
|---|---|---|
| Replay identity (H3): the d = 0 replay reproduces every logged spike | 0 mismatches | 0 over 400 × 15,120 neuron-steps |
| Mean-input identity: Ī_j = Σ_k W_jk r′_k + (W_in,eff ū)_j, r′ shifted one step (edge term) | ≤ 1e-6 relative | 7.0e-15 (1.3e-4 without the edge term) |
| The golden run is `mg_run`'s training window | same hash and activity | identical |

- **Reported, not judged:** γ step sizes agree for 87.2% of active neurons (171 of 196; 25 disagree, none with a zero slope), against the plan's ≥ 80% target. This is to be judged on calibrated configurations during OP1.
- **Reported:** g₀·G_DC = 0.31 for this untuned configuration (target about 0.8).
- **Cost:** 66–68 s per seed at L = 1024 (golden run plus 7 replays per neuron), consistent with the OP1 estimate.

**A definition to settle:** 24 neurons that never fire in the golden window still get γ > 0, because they fire when their input is shifted up. The metrics document defines f_act as the fraction of *active* neurons removed, saying "neurons far below threshold have γ_j = 0". So "active" can mean r > 0 or γ > 0; the code reports r > 0. The two differ here by 24 of 400 neurons. This is for the user to decide before MX3/LF6-style comparisons.

---

## H5: single-neuron reference (2026-12-17)

Source: `tests/tasks/h5_single_neuron.c` (run by `run_op2.sh`, or `build/h5_single_neuron`).

**Setup:** the linearization supplement's neuron (`linearization_supplement_sim/neuron.c`): α = 0.5, L = 64, τ_m = 10, V_th = 1, V_rest = V_reset = b = 0, no refractory period, I_n = 0.22 + 0.1 ξ_n. The supplement's generator (xorshift, Box-Muller, same seed) and update rule are copied verbatim into the test. Run: 5,000 burn-in steps plus 4×10⁶ measured steps. The reference was rerun on 2026-12-17: rate 0.0936; replay γ = 0.1756 / 0.1754 / 0.1748 at h = 0.01 / 0.02 / 0.04.

**Outcome: pass, bitwise where possible.**
- **H5a:** SPIRES's `FLIF_GL` (through OP2's zero-shift replay) reproduces the reference neuron's spike train on the same input, with 0 mismatches over 4,005,000 steps. The plan asked for bitwise "if the generator is reused"; it is.
- **H5b:** `op2_measure` gives rate 0.0936 and γ = 0.1756 / 0.1754 / 0.1748 at h/2, h, 2h (h = 0.0200 from 0.2 σ_I), matching the reference's printed digits; criterion within 3%. V̄ = 1.2912 equals the reference's mean free potential, and G_DC = 5.8690.

This validates OP2's γ against independent code, not only for internal consistency.

---

## FP1: fault protocol (2026-12-17)

Sources: `tests/tasks/fp1_protocol.c` (harness level), `fp1_a05.cfg`, `fp1_a10.cfg`, `fp1_task.cfg`, `run_fp1.sh` (about 1 s). `mg_run` now records the dropped order (`dropped_order`) in its JSON.

**Outcome: pass.**

| Check | Result |
|---|---|
| FP1a: the permutation is valid for 5 seeds, reproducible, and seed-dependent; the weights, task and fault streams are distinct | pass |
| FP1b: nested sets, f = 0.05…0.40 (k = 20…160). The failed set read back from SPIRES (zero rows and columns of W) is exactly the first k of π_s, and every surviving weight is bitwise unchanged | pass |
| FP1c: faults persist across reset. W is unchanged by the reset; over 300 steps, all 160 failed neurons read V = 0, spike 0, output 0 and input current NaN; survivors are finite and spiked 2,950 times | pass |
| FP1d: `hr_fault_upto` with a smaller k is refused, and so is re-faulting a failed neuron | pass |
| FP1e: same (config, seed) gives an equal hash; another seed gives a different one | pass |
| FP1f (run level, `mg_run`): at seed 1, α = 0.5, α = 1.0 and other task data (another x_hist) have the same dropped order, fault stream and W | pass |
| FP1g: seed 2 has a different dropped order, W and task stream | pass |
| FP1h: k = round(f N) = 0, 20, …, 160 at every level, NRMSE finite, 4 runs (5 since FP1i) | pass |
| FP1i (added 2026-12-17, tracker item TD8): pairing after calibration, at harness level. Same seed, α = 1.0 with `spectral_radius` 0.9 and `input_strength` 0.7, against α = 0.5 with 0.5 and 0.3: W = (0.9/0.5)·W′ to 4.4e-16 with the same zeros; raw W_in bitwise equal; full hash differs, shape hash equal; another seed's shape hash differs. Run level (`fp1_a10_cal.cfg`): same dropped order and shape hash, different full hash | pass |

- **Reported:** for a fixed seed, W does not depend on α (same hash at α = 0.5 and 1.0, same `spectral_radius`). After OP1 each α has its own `spectral_radius`, so W will differ across α only by a scale factor; the sparsity pattern and signs stay paired. FP1i confirms this, and runs now record `reservoir_shape_hash` for checking it.

---

## TK1: Mackey-Glass pipeline (2026-12-17)

Sources: `tasks/mackey_glass/mg.c` (generator), `tasks/mackey_glass/mg_run.c` (one run: training, readout, fault levels, JSON), `harness/harness.c` (streams, configs, fresh reservoir with hash, nested faults, ridge, NRMSE, metadata). Tests in `tests/tasks/`: `tk1_mg_dump.c` and `tk1_mg_reference.py` (TK1a), `tk1_unit.c` and `tk1_ridge_check.py` (TK1b and the readout), three `tk1c_*.cfg`, and `run_tk1.sh` (all of it, about 20 s).

**Outcome: fail.** TK1a, TK1b, the readout check and determinism pass. TK1c fails with the plan's readout. The TK1c numbers in this entry are for the raw input and horizon 1; for the current defaults see "Mackey-Glass input encoding and horizon changed".

**The summer code** (`summer-GRA-research/code/faulty_mackey_glass_prediction/`) was reviewed and not ported. Its generator does not integrate the Mackey-Glass equation:
- k₁ reads the *current* value as the delayed value, k₂ and k₃ read x(t − 11), and k₄ reads x(t − 21), instead of x(t − 22) and its interpolants.
- The series already differs from a correct integration at t = 10 (0.412 against 0.373), while the delayed value is still the constant pre-history. Its std over t ≥ 500 is 0.15, against 0.29 for the same equation integrated correctly.
- It also uses τ = 22, β = 0.4, γ = 0.2, n = 11, not the metrics document's τ = 17, a = 0.2, b = 0.1, n = 10.
- Other differences from the plan: it uses `spires_train_ridge` (pitfall 3), dt = 0.1 (§5.8), V_rest = −65 (§5.1), a 1000-step series with no washout and no separate test window, RMSE rather than NRMSE, and faults injected at random times.
- Its fault-metric bookkeeping and output-scale checks don't apply to the fault-before-run protocol.

**TK1a, generator: pass.**
- Method: fixed-step RK4 at h = 0.01. τ/h is an integer, so the delayed values at a step's start and end are grid values; the midpoint uses cubic Hermite interpolation. Pre-history is constant.
- Reference: the method of steps with scipy DOP853 at rtol = atol = 1e-13, starting each interval at a breaking point.

| Check | Criterion | Value |
|---|---|---|
| max \|C − reference\|, t ≤ 1000 | ≤ 1e-6 | 1.2e-10 |
| Self-convergence order, t ≤ 200 (h = 0.01, 0.005, 0.0025) | ≥ 2.5 | 2.93 |
| Refuses h with τ/h not an integer | — | yes |

- **A generator bug found by the order check and fixed:** the Hermite interpolation on the last pre-history interval [−h, 0] used the right-hand derivative at t = 0, although x is constant there. The method was order 2 (error 6.8e-7 at t ≤ 200, 6e-6 at t ≤ 1000, which failed); after the fix it is order 2.9 and passes.
- **The order check was redesigned after it failed for the wrong reason:** the first version compared h = 0.01 and h = 0.005 with the reference, but after the fix both errors (2.8e-12) are below the reference's own accuracy (rtol 1e-12 against 1e-13 differ by 9.4e-11). Self-convergence doesn't depend on the reference.
- **Chaos limits any reference match.** Separations grow at 0.0061 per time unit, consistent with the published largest Lyapunov exponent for τ = 17 (about 0.006). Agreement to 1e-6 lasts until t ≈ 2700–2900, for the C generator and for the reference against itself at a looser tolerance. A run uses about 25,000 time units, so the plan's "matches a reference to 1e-6" can only be judged over a bounded horizon; it is judged over [0, 1000] here.

**TK1b, NRMSE of the constant prediction: pass.** On a 5000-sample test window, NRMSE(ȳ) − 1 = 0 exactly; NRMSE(y) = 0; the training-set mean gives 1.0000004 (slightly above 1, as the metrics document says). Every run also records NRMSE(ȳ) on its own test window: 1 exactly in all TK1 runs.

**Readout (ridge, unpenalized bias): pass.** `hr_ridge` (centred normal equations, LAPACK `dposv`) against numpy least squares on the augmented system with an unpenalized intercept column. Features have an all-zero column and offsets up to 10. Max relative difference 3.4e-12 (λ = 1e-6), 7.7e-15 (λ = 1), 1.2e-14 (λ = 100), criterion 1e-8.

**TK1c, fault-free α = 1 reservoir: fail.** Criterion (plan): NRMSE < 0.1 with the plan's readout (post-reset V and a bias column).
- Setup: `FLIF_GL`, α = 1, N = 400, L = 1024, washout 5120, 10,000 training and 5,000 test steps, horizon 1, input u_n = x_n raw, λ by 80/20 validation over 1e-14…1e2. Configurations are untuned: OP1 doesn't exist yet.
- Scan, seed 1, 24 configurations: bias ∈ {0.03, 0.06, 0.09, 0.12}, input_strength ∈ {0.1, 0.3, 1.0}, spectral_radius ∈ {0.01, 0.1, 0.2, 0.5, 1.0} (not a full grid). Test NRMSE 0.33–0.71; best 0.33 (bias 0.06, input_strength 1.0, spectral_radius 0.2).
- The fixed TK1c config (bias 0.06, input_strength 0.3, spectral_radius 0.5): NRMSE 0.536. Mean rate 0.071; 23% of neurons in the 0.02–0.15 band; 51% silent.
- Determinism: the same config and seed run twice give identical results, hash and readout.

| Reported comparison (seed 1, test NRMSE) | Value |
|---|---|
| Persistence (predict x_{n+1} = x_n) | 0.146 |
| Linear reservoir control (`FLIF_GL_LINEAR`, g·G_DC = 0.5) | 0.045 (0.060 before the readout solver change of 2026-12-17; see "Readout solve") |
| Spiking, plan readout (best of 24 scanned) | 0.33 |
| Spiking, readout plus the current input u_n as a feature (3 configs) | 0.068–0.076 |

- **Why the plan's readout falls short here** (diagnosis, not a verdict):
  - All neurons share one membrane kernel, so subthreshold neurons give nearly the same smoothed, lagging copy of the input.
  - About half the neurons have negative input weights (ei_ratio 0.5) and stay silent in these configurations.
  - The firing neurons' post-reset V is a sawtooth.
  - Nearly removing recurrence doesn't help (0.38 at spectral_radius 0.01), so recurrent noise is not the main cause.
  - The linear control reaches 0.045 because its recurrence mixes the neurons into diverse filters.
- **Not yet known:** whether OP1's calibrated operating point (≥ 70% of neurons in band, g·G_DC = 0.8) reaches 0.1 with the plan's readout. None of the scanned configurations was near that operating point.

**Preview of the fault protocol** (one seed, untuned, the TK1c config, f up to 1; reported only). The path works: nested faults, reset, washout, frozen readout, 12 levels in 60 s.

| f | 0 | 0.05 | 0.1 | 0.2 | 0.3 | 0.4 | 0.6 | 1.0 |
|---|---|---|---|---|---|---|---|---|
| NRMSE, plan readout | 0.54 | 0.80 | 3.99 | 6.29 | 11.0 | 8.09 | 6.10 | 11.8 |
| NRMSE, readout + input | 0.068 | 0.076 | 0.077 | 0.195 | 0.468 | 0.291 | 0.760 | 1.24 |

- With the plan's readout, NRMSE goes far above the floor of 1. The frozen readout turns the survivors' mean shift into a large output bias, and at f = 1 the intercept alone is far from ȳ. S(f) would reach about 24 at f = 1 (23 at f = 0.3), and S = 0.5 (NRMSE 0.77) would be crossed just below f = 0.05.
- With the input feature, the curve rises more gradually and ends near 1. But the input path can't fail, so a destroyed reservoir is not a no-skill predictor, which changes what S(f) and f₅₀ measure.

**User decision (2026-12-17):** keep the plan's readout (post-reset V and a bias column, no input feature), and recheck TK1c after OP1, on the calibrated α = 1 configuration. TK1c stays a fail until then. `readout_input` remains in `mg_run` as an opt-in key, off by default, and is not used in the experiments.

**Still open:** TK1a's criterion. The plan's wording needs a bounded horizon, because of chaos.

---

## LF1: set mean shift in the linear reservoir (2026-12-17)

Sources (`tests/linear_model/`): `lf1_mean_shift.c` (SPIRES runs and dump), `lf1_check.py` (independent numpy δ*, GL coefficients computed from α), `run_lf1.sh` (40 processes, about 4 minutes with 16 jobs).

**Setup:**
- `FLIF_GL_LINEAR`, N = 400, p = 0.1, ei_ratio 0.5, reservoir seed 31; α = 0.1…1.0; L ∈ {256, 1024}.
- Operating point: synthetic, because OP2 does not exist yet. Each neuron is active with probability 0.75, with γ ~ U[0.05, 0.3] and r ~ U[0.02, 0.2]; inactive neurons have γ = r = 0.
- The golden point is made exact: V̄ = G_DC(W r + input_strength·W_in u + b) and offset = r − γ V̄.
- Constant input u = (0.3, −0.2, 0.1), input_strength 0.5, bias 0.02.
- Runs: 15,000 steps (L = 256) or 40,000 steps (L = 1024). The slowest scalar mode settles to 10⁻¹⁰ in about 9,400 and 29,500 steps.
- Nested sets from one permutation, f ∈ {0.05, 0.2, 0.4} (f_act = 0.056, 0.218, 0.416). Faults are injected before step 1. Every run uses a fresh reservoir, whose W and W_in hash equals the golden run's.
- Two gain modes:
  - *matched* (D1): `spectral_radius` per α so that g₀·G_DC = 0.8;
  - *fixed*: the same W at every α (checked by hash), with g₀·10 = 0.8. Here δ* depends on α only through ε_L.
- The measured shift is the difference of the last 1000-step means, survivors only.

**Outcome: pass** at all 40 (mode, L, α) points and all three f.

| Check | Criterion | Worst value |
|---|---|---|
| ε_δ = ‖δ̂ − δ*‖ / ‖δ*‖ | ≤ 1e-8 | 3.1e-13 |
| Convergence (last two windows, relative to ‖δ*‖) | ≤ 1e-10 | 3.1e-15 |
| Golden mean V vs V̄, mean output vs r | ≤ 1e-10 | 1.6e-13 |
| Failed neurons read 0; hashes equal | — | yes |

**Sensitivity check.** Deliberate errors in the prediction at f = 0.2 give:
- α off by 1e-6: 2.3e-7 to 6.5e-6;
- history one term short: 5.0e-5 to 1.5e-4;
- r_S off by 1e-6 relative: 1.0e-6.

All are far above the measured 1e-13, so the pass is not vacuous.

**How much of the α-dependence comes from ε_L (the plan asks this):**
- **Fixed W:** all of it, by construction. ‖δ*‖ at f = 0.2 grows from 0.67 (α = 0.1) to 5.84 (α = 1) at L = 256, a factor 8.7, and from 0.75 to 5.84 at L = 1024, a factor 7.8. ‖δ*_L‖/‖δ*_∞‖, with ε_L set to 0, runs from 0.11 to 1. Relative to the survivors' own |V̄|, which also scales with G_DC, the shift varies much less: from 0.20 to 0.28.
- **Matched operating point (D1):** none. δ* is the same at every α and both L to 7 printed digits (5.839899 at f = 0.2). The reason: with g₀·G_DC fixed, A_UU − ε_L Id = G_DC⁻¹(−Id + 0.8·Ŵ_UU) and W_US ∝ 1/G_DC, so G_DC, and with it ε_L, cancels exactly. The relative shift ‖δ*‖/‖V̄_U‖ still varies, from 0.60 (α = 0.1) to 0.28 (α = 1), but only because V̄ scales with G_DC.
- **Consequence for H2:** under D1, the predicted state-level shift has no direct ε_L dependence. In the spiking experiment, any α-dependence of M(α) comes from the measured operating point (r, γ) and from the readout (W_out, x̄_S, σ_y), not from the truncation leak itself.

---

## LF6 and LF9: gain shrinkage and its restoration by A5 (2026-12-17)

Sources (`tests/linear_model/`): `lf6_lf9_gain.c` (SPIRES-style matrices, `CLAMP_LOW`, A5, LAPACK eigenvalues), `lf6_check.py` (Gaussian matrices, summary, cross-check), `run_lf6_lf9.sh` (about 2 minutes).

**Setup:**
- Matrices:
  - *SPIRES-style:* `SPIRES_CONN_RANDOM`, p = 0.1, ei_ratio 0.5, seeds 1–10;
  - *Gaussian:* dense, W_ij ~ N(0, 1/N), numpy, 10 seeds.
- N ∈ {400, 1000}.
- γ: *homog* (0.15 everywhere) and *het* (the synthetic OP2 stand-in of LF1, drawn per seed).
- Nested sets from one permutation per seed, f ∈ {0.1, 0.2, 0.4}. Each SPIRES case runs on a fresh reservoir with a hash check, and W_S is checked to be W₀ with exactly the failed rows and columns zeroed.
- C's LAPACK g₀ and g(S) agree with numpy to 9.4e-15 (seed 1).

**LF9: pass.**
- max |g_c/g₀ − 1| = 2.6e-14 against the criterion 1e-10, over 120 SPIRES cases (via A5, W read back) and 120 Gaussian cases.
- A5 gave exactly c·W_S, bitwise, in every case. c ranged from 1.014 to 1.413.
- The Gaussian LF9 cases are numpy only, because SPIRES has no call to load an arbitrary W.

**LF6: fail.** The criterion is |g(S)/(g₀√(1 − f_act)) − 1| ≤ 5% for every seed at N = 1000. The user decided on 2026-12-17 to judge per seed and not to use seed means.

**Counting.** A case is one (matrix kind, N, γ, seed, f): 2 × 2 × 2 × 10 × 3 = 240 cases. The 120 at N = 1000 are judged, in 12 groups of 10 seeds. Within one seed, the six cases share W and use nested sets of one permutation, so they are not independent; the independent unit is the seed.

**Result at N = 1000:** 2 of 120 cases exceed 5%, both in one of the 12 groups. Per-seed range of the relative error:

| Matrix | γ | f = 0.1 | f = 0.2 | f = 0.4 |
|---|---|---|---|---|
| SPIRES | homog | −1.6% … +4.0% | −1.6% … +4.2% | −2.1% … +2.3% |
| SPIRES | het | −2.5% … +2.8% | −2.9% … +4.3% | −3.8% … +4.1% |
| Gaussian | homog | −3.0% … +0.5% | −2.7% … +2.5% | −2.8% … +2.6% |
| Gaussian | het | −4.0% … +2.4% | −4.0% … +1.7% | **−5.8% … +2.5%**: seed 6 at −5.02%, seed 10 at −5.77% |

**N = 400 (reported, not judged):** 9 of 60 SPIRES cases and 3 of 60 Gaussian cases exceed 5%. The worst are −8.8% (SPIRES, het, f = 0.1) and +5.9% (Gaussian, het, f = 0.4). The full per-group table, with the seeds over 5%, is printed by `run_lf6_lf9.sh`; SPIRES per-case values are in its `lf6_N*.txt` output.

**Correction.** The first write-up of this entry, the same day, said 1 of 120 cases missed. That count came from a per-group maximum; the per-seed listing shows two.

**Diagnosis of the two misses** (characterization, not part of the verdict). Both are Gaussian, het, f = 0.4. Two effects contribute:
- **γ heterogeneity, which the formula ignores.** eq:geff counts removed active neurons and treats them as equal. Predicting instead with the removed γ², g₀√(Σ_U γ²/Σ γ²), reduces the errors to −2.9% (seed 6) and −3.9% (seed 10). So for heterogeneous γ, part of each miss is a real limitation of the count-based formula.
- **Single-seed fluctuation of the spectral edge.** g₀ lies 4.3% (seed 6) and 6.1% (seed 10) above its circular-law value √(Σγ²/N), while g(S) lies only 1.3% and 1.9% above. The prediction carries g₀'s excess into g(S), where the excess is smaller.

**What it affects.** eq:geff is used only for the predicted rescaling factor c ≈ 1/√(1 − f_act). MX4 (H3) computes c from the measured spectrum (metrics document, "Gain-restoration recovery"), and LF9 shows that this restores g exactly. So the failure limits what can be claimed about the closed-form prediction, not the H3 intervention.

---

## T4: linear reservoir vs numpy `eq:linfor` (2026-12-15)

Sources: `t4_linear_dump.c` (SPIRES run and dump), `t4_reference.py` (independent numpy implementation of `eq:linfor`, GL coefficients computed from α), `run_t4.sh`.

**Setup:**
- `FLIF_GL_LINEAR`, gains U[0.05, 0.3], offsets U[−0.05, 0.05], bias 0.02, 3 i.i.d. inputs U[−0.5, 0.5], 10⁴ steps, p = 0.1.
- `spectral_radius` chosen so that ρ(W·diag(gain))·G_DC ≈ 0.8 (measured 0.77–0.79).
- The reference uses zero history before the run, including x₀ = 0 (plan §5.1).

**Outcome: pass.** The criterion is max |V_SPIRES − x| ≤ 1e-10 · max |x|.

| Case | Setup | Max relative difference |
|---|---|---|
| T4a | N = 60, L = 64, α = 0.3 | 5.9e-16 |
| T4a | α = 0.7 | 2.0e-15 |
| T4a | α = 1.0 | 5.3e-16 |
| T4b | N = 400, L = 1024, α = 0.5 | 5.3e-15 |
| T4c | N = 60, L = 64, α = 0.5, 12 neurons failed after step 2000 | 9.3e-16; failed neurons read 0 after the fault |
| T4d (report) | as T4c's base, V_rest = 0.2, no faults | 4.6e-2 at step 1, decaying to below 1e-10 by step 1841 and 2e-16 at the end |

**Sensitivity check.** The same comparison against a reference with a deliberate error gives:
- α off by 1e-6: 6.6e-6;
- history one term short: 5.7e-3 (L = 64) and 1.3e-4 (L = 1024);
- offsets off by 1e-6 relative: 2.6e-7.

All are well above the threshold, so the pass is not vacuous.

**T4d explained.** With V_rest ≠ 0, SPIRES starts from x₀ = V_rest in the leak (and in the first transmitted value γ·V_rest + o) but leaves x₀ out of the history sum. The zero-history convention the FPGA uses starts from x₀ = 0. The difference is a start-up transient only: at α = 0.5, L = 64 it is gone (< 1e-10) after about 1800 steps. The plan fixes V_rest = 0, where the two agree exactly (T4a–c).

The first T4c run failed because of a bug in the reference: it zeroed the failed neurons' pre-fault trajectory in the comparison array. Fixed in the reference; SPIRES's survivors had matched to 4e-16 throughout.

---

## H1: determinism and throughput (2026-12-15)

Sources: `t_h1_determinism.c`, `b_h1_throughput.c`, `run_h1.sh`. Machine: Intel Core Ultra 7 155H (6 performance cores × 2 threads, 8 efficiency cores, 2 low-power cores; 22 hardware threads), 15 GB RAM, WSL2.

**H1a, construction: pass.**
- Setup: N = 400, p = 0.1, L = 1024, 8 inputs. `FLIF_GL` and `FLIF_GL_LINEAR`, sparse and dense, α ∈ {0.1, 0.5, 1.0}: 12 configurations.
- Two builds from the same seed have bitwise-identical $W$, $W_{\mathrm{in}}$ and initial $V$.
- A different seed gives a different $W$.

**H1b, stepping: pass.**
- Setup: `FLIF_GL` and `FLIF_GL_LINEAR` at α = 0.5, 10⁴ steps, 20 faults at step 3000 and a reset at step 6000.
- Spikes, $V$ and A1 input currents are bitwise identical at every step between two runs.

**Across thread counts: pass.** All 14 hashes (12 H1a, 2 H1b) are identical at `OMP_NUM_THREADS` = `OPENBLAS_NUM_THREADS` = 1 and 4. So multi-threaded runs would also reproduce, but the plan still runs single-threaded (pitfall 8).

**H1c, throughput: characterization.** Single process, single thread, spiking unless noted, α = 0.5, median of 3 repeats of 2000 steps after a full history window:

| L | 1 input | 8 inputs | 578 inputs |
|---|---|---|---|
| 64 | 21 769 steps/s (0.046 ms) | 21 197 (0.047 ms) | 14 332 (0.070 ms) |
| 256 | 6 711 (0.149 ms) | 6 650 (0.150 ms) | 5 587 (0.179 ms) |
| 1024 | 1 761 (0.568 ms) | 1 738 (0.575 ms) | 1 635 (0.612 ms) |

- `FLIF_GL_LINEAR`, L = 1024, 8 inputs: 1 755 steps/s (0.570 ms), the same as spiking.
- N-MNIST-shaped (reset every 60 steps, 578 inputs, L = 1024): 16 656 steps/s (0.060 ms).
- **Cost model.** The history sum dominates: about 1.4 ns per neuron per history term (0.575 ms / (400 × 1024)), so cost ∝ N·min(n, L). The 578-input product adds about 0.03 ms per step.

**Under load** (k concurrent single-threaded copies of spiking, L = 1024, 8 inputs):

| Copies | Per copy (steps/s) | Total (steps/s) | Total ÷ one copy |
|---|---|---|---|
| 1 | 1 736 | 1 736 | 1.0 |
| 6 | 1 481 | 8 888 | 5.1 |
| 12 | 898 | 10 777 | 6.2 |
| 16 | 763 | 12 214 | 7.0 |
| 22 | 621 (min 466, max 704) | 13 670 | 7.9 |

**Discrepancy with the plan.** §5.7 assumed 22 independent cores. The machine delivers about **7.9 single-core equivalents** at full load: hyperthreads add little, and the efficiency cores are slower. The runtime budget is updated in §5.7.

---

## Earlier tests (2026-12-14 and 2026-12-15)

| ID | Source | Outcome | Key numbers |
|---|---|---|---|
| T5 | `t5_linear_output.c` | pass | linear output reader and setter (T5a–f) |
| Step 5 | `t_step5_unsupported.c` | pass | linear neuron refused with plasticity and coarse-graining (S5a–e) |
| T6 | `t6_linear_fault.c` | pass | survivor δ matches the linear fault recursion to 2.1e-14 relative; restore bitwise |
| A2 | `t_a2_input_weights.c` | pass | V = input_strength·W_in[:,k] bitwise; size checks |
| A1 | `t_a1_input_log.c` | pass | logged input matches an independent computation to ≈2e-16 relative; replay (plan H3) 0 mismatches in 1.2×10⁶ neuron-steps |
| A5 | `t_a5_scale.c` | pass | c·w bitwise; restore refused after scaling; rebuild identical; linear recurrent input scales by c to 2.3e-16 |
| H0 | `run_h0.sh`, `h0_dump.c` | pass (2026-12-16) | against baseline `811d1a0` (before the linear neuron, A1, A2, A5): W, V and spikes byte-identical over 1000 steps with a fault at 400 and restore at 700, α = 0.3 and 1.0. Current tree `fc80df2`. (The 2026-12-15 check against a scratch copy without A1's stores and A5 also passed.) |
| alloc | `t_alloc_failure.c` | pass (no leaks) | pre-existing problems found: `SPIRES_BUGS.md` B3–B5 |
