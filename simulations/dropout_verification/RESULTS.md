# Results

One entry per test ID (`simulation_plan.md`, Section 7): date, configuration, outcome (pass, fail, inconclusive, characterization), key numbers, and any discrepancy with the theory or the metrics document. Newest first. Test sources are in `tests/spires/` and `tests/tasks/` (Phase 0) and `tests/linear_model/` (Phase 1); each file's header has its build command. The harness and tasks build with `make` in this folder.

SPIRES state for all entries below: `spires-rl-1.0` at `811d1a0` plus the linear neuron, A1, A2 and A5, which the user committed as `fc80df2` on 2026-12-15. Built with `make CC=gcc`.

---

## OP2 tooling (2026-12-17)

Sources: `harness/op2.{h,c}` (the measurement, any task), `tasks/mackey_glass/mg_op2.c` (Mackey-Glass driver), `tests/tasks/run_op2.sh` (H5 plus the checks below, about 70 s). `mg_task.{h,c}` now holds the task setup shared by `mg_run` and `mg_op2`. After that refactor, TK1's results were bitwise identical to before, and FP1 still passes.

**What it measures** (plan §5.6):
- The golden run is exactly `mg_run`'s training segment, with A1 logging.
- Per neuron, over the training window: rate, mean input, input std, and V̄ = G_DC(Ī + b).
- γ: each neuron is replayed alone with SPIRES's own `init_neuron`/`update_neuron` on its logged input, shifted by 0, ±h/2, ±h, ±2h (h = 0.2 σ_I). γ = slope(h)/G_DC. An active neuron is flagged if slope(h/2) or slope(2h) differs from slope(h) by more than 10%.
- Network: g₀ = ρ(W diag γ) by LAPACK, reported as g₀·G_DC, and the mean-input identity.
- Not yet included: δ*_L(S) and M(α), which need the readout and the post-reset correction (D11); they come with PR1.

**Outcome: pass** (`mg_op2` on `tk1c_states.cfg`, seed 1, untuned).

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
| FP1h: k = round(f N) = 0, 20, …, 160 at every level, NRMSE finite, 4 runs | pass |

- **Reported:** for a fixed seed, W does not depend on α (same hash at α = 0.5 and 1.0, same `spectral_radius`). After OP1 each α has its own `spectral_radius`, so W will differ across α only by a scale factor; the sparsity pattern and signs stay paired.

---

## TK1: Mackey-Glass pipeline (2026-12-17)

Sources: `tasks/mackey_glass/mg.c` (generator), `tasks/mackey_glass/mg_run.c` (one run: training, readout, fault levels, JSON), `harness/harness.c` (streams, configs, fresh reservoir with hash, nested faults, ridge, NRMSE, metadata). Tests in `tests/tasks/`: `tk1_mg_dump.c` and `tk1_mg_reference.py` (TK1a), `tk1_unit.c` and `tk1_ridge_check.py` (TK1b and the readout), three `tk1c_*.cfg`, and `run_tk1.sh` (all of it, about 20 s).

**Outcome: fail.** TK1a, TK1b, the readout check and determinism pass. TK1c fails with the plan's readout.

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
| Linear reservoir control (`FLIF_GL_LINEAR`, g·G_DC = 0.5) | 0.060 |
| Spiking, plan readout (best of 24 scanned) | 0.33 |
| Spiking, readout plus the current input u_n as a feature (3 configs) | 0.068–0.076 |

- **Why the plan's readout falls short here** (diagnosis, not a verdict):
  - All neurons share one membrane kernel, so subthreshold neurons give nearly the same smoothed, lagging copy of the input.
  - About half the neurons have negative input weights (ei_ratio 0.5) and stay silent in these configurations.
  - The firing neurons' post-reset V is a sawtooth.
  - Nearly removing recurrence doesn't help (0.38 at spectral_radius 0.01), so recurrent noise is not the main cause.
  - The linear control reaches 0.06 because its recurrence mixes the neurons into diverse filters.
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
