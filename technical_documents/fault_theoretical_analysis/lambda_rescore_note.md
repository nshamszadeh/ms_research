# Re-scoring Stage 1 trials with a wider λ grid

**Status:** drafted by Claude 2026-12-30. The code change is written and its known-answer tests pass on the laptop (2026-12-30, user: "Yes, write the code change and run the laptop tests"; RESULTS "Configurable λ grid"). The ORCA run is not yet approved. **Exploration, not calibration:** nothing here changes Stage 1's results, its folders or a reference. It answers whether Stage 1's ranking holds once λ can act.

**Why** (RESULTS "Stage 1's λ", 2026-12-30; DEBT TD21):
- 95% of Stage 1's 3 000 trials, and 14 of the best 15, pick the top of the λ grid (10⁻¹⁴ … 10², one point per decade).
- Their validation curves are flat over the whole grid, so λ ≤ 10² hardly regularizes the unnormalized post-reset V. Stage 1's objective has in effect been the unregularized validation error.
- The user's reading (2026-12-30): this "could affect the stage 1 results, which in turn affect stage 2". Plan F5 fixes λ only at Stage 2, for the reference already chosen.

**Underfitting** (the user's question, 2026-12-30). A larger λ can underfit, but λ is chosen on the held-out 20% of the training window, so an underfitting λ shows as a rising validation error and is not chosen. The grid only has to reach that rise. The drive readout of the memory check already does (its curve rises at 10²); the readout on V does not.

## Questions, fixed before any run

1. Does a minimum appear inside the wider grid, with the curve rising above it? Per trial and per seed.
2. How much lower is each trial's pooled validation NRMSE at its new best λ than at the old grid's best?
3. Does the ranking change?
   - (a) Among the best trials overall.
   - (b) Between `input_strength` bands. This is the F1 question: does the error still fall toward larger `input_strength` and level off past about 80?
4. At the memory check's five points: does the twin-to-V ratio (about 2) hold at the new λ?

All of it is reported only, with no pass or fail. If the user wants a rule fixed in advance, for example "Stage 1's ranking stands if its best trial stays within 1% of the best re-scored trial", it is stated before the run.

## Code change (Claude's to write)

- **Two task keys, read in `mg_task_read`:** `lambda_lo` and `lambda_hi`, the exponents of the λ grid's ends. They default to −14 and 2, the current grid.
  - Shared by `mg_run` and `mg_memcheck` (both now hard-code `NLAM 17`, `LAM0 −14`). The array size becomes a maximum of 32 points, one per decade.
  - `ridge_numerics_dump` (a TD7 test) keeps its own fixed grid.
- **Defaults leave the outputs unchanged:** with the default keys, every run JSON is as before, apart from meta and wall time. The grid's ends are written to the JSON only when they differ from the default.
- **Python needs no change.** `mg_pick_lambda.py` and `op1_lib.pooled_objective` already take a grid of any length, and both flag an edge.
- **Not changed:** Stage 1's driver and its folders, the plan's λ grid (D4/TD5's λ row), and how the readout is defined (no feature normalization).

## Known-answer tests (laptop, then ORCA)

1. **Defaults unchanged:** `mg_run` with the default keys gives the same JSON as `mg_run` before the change on the same (config, seed), apart from meta and wall time. The same holds for `mg_memcheck`.
2. **Same values on the shared points:** with `lambda_hi = 10`, the first 17 validation values equal the default run's exactly (one SVD; each λ's solution is independent of the others). The new points come after them.
3. **The wider grid reaches underfitting:** at 10¹⁰ the readout is close to the constant prediction, so its validation NRMSE is near the constant-prediction value (about 1). This checks that the top of the grid is far enough.
4. **Guards:** `lambda_lo > lambda_hi`, more than 32 points and non-integer exponents are refused (exit 2).
5. **Pooling:** `op1_lib.pooled_objective` and `mg_pick_lambda.py` on a 25-point grid give the edge flags and indices expected on synthetic JSONs.

## The run (ORCA, one node, after the tests)

**Grid:** 10⁻¹⁴ … 10¹⁰, 25 points (`lambda_hi = 10`). The lower 17 points stay as they are, so old and new values are compared point for point.

**Trials, chosen by rule before the run, from the three Stage 1 summaries (read only):**
- the best 10 trials in each `input_strength` band from 2 upward: [2, 8), [8, 20), [20, 40), [40, 80), [80, 160), [160, ∞). That is 60 trials, covering question 3 (a) through the top two bands and question 3 (b) through all six;
- the memory check's five points (four are in that set already).

So about 61 trials × seeds 10001–10003, about 183 `mg_run` runs. Each config is the trial's own file with `lambda_hi = 10` added, written to the new folder; the trial's own file is not changed. Plus 15 `mg_memcheck` runs at the five points with the same key.

**Output:** `results/explore/lambda_wide/` on ORCA, with no overwrite. Only validation NRMSE at α = 1. The test segment's NRMSE that `mg_run` writes is never read, as in Stage 1.

**Cost:**
- about 200 runs at about 30 s: about 1.7 CPU-hours;
- about 4 minutes of wall time on one node, in 4 waves of up to 60;
- a 3-minute test job first;
- the same build as Stage 1 (SPIRES fc80df2, `libspires.a` 4009b75c).

**Cross-check in the job:** each new run's first 17 validation values equal the trial's saved Stage 1 values exactly. This shows that the code change kept the old grid and that the build is the same.

## Report

- Per trial: the old and new pooled NRMSE, the new λ, whether that λ is inside the grid, and the per-seed values.
- Per band: the best old and new values, and whether the order of bands changes.
- Among the 20 trials of the top two bands: Kendall's τ between the old and new ranks.
- At the five points: the twin-to-V ratio at the new λ, per seed.

## What it cannot tell

- It re-scores 61 trials, not all 3 000. A trial that ranked poorly under the old grid but would gain most from regularization is missed unless it is in a band's best 10. If the ranking turns out to change a lot, re-scoring Stage 1 in full is the next question: about 9 000 runs, about 75 CPU-hours.
- Choosing λ on the same 20% that gives the score is slightly optimistic. The bias is the same for old and new grids, but larger when more λ values are on offer.
- It does not test feature normalization, which would change the readout's definition (plan and metrics document; the user's decision).

## Steps

1. Claude writes the code change and tests; laptop tests (SPIRES fc80df2 from the scratchpad build).
2. The user commits and pushes.
3. On ORCA: `git pull --ff-only`, the build, then the job. Each command is shown first.
