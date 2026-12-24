# Glossary

Every abbreviation, ID and symbol used in this folder's notes (the handoffs in `handoffs/`, `RESULTS.md`, `DEBT.md`, `SPIRES_BUGS.md`, `README.md`) and in `simulation_plan.md`. Each entry gives a plain-language meaning and where the full definition lives.

Paths are relative to `ms_research/technical_documents/`:
- **plan** = `fault_theoretical_analysis/simulation_plan.md`;
- **metrics** = `metrics/experiment_metrics.tex`;
- **theory** = `fault_theoretical_analysis/neuron_dropout_FOR.tex`;
- **supplement** = `fault_theoretical_analysis/linearization_supplement.tex`.

**Watch out:** "H1" names two different things, the first hypothesis and a Phase 0 test (determinism and throughput). Context tells them apart; this glossary lists both.

## The research questions

| Term | Meaning | Defined in |
|---|---|---|
| H1 (hypothesis) | Integer-order reservoirs (α = 1) tolerate neuron loss better than fractional-order ones. Judged by f₅₀. | plan §1; metrics "Fault-tolerance verdict" |
| H2 | The most fault-tolerant α is the one whose predicted mean shift M(α) is smallest. Judged by rank correlation. | plan §1; metrics "Predicted mean shift", "Ranking agreement" |
| H2a | Supporting check for H2: the linear model predicts the mean shift accurately. | metrics "Mean-shift accuracy" |
| H3 | Most of the damage comes from the weakened recurrent gain; restoring the gain recovers at least half the lost skill. | metrics "Gain-restoration recovery" |
| H4 | Fault-free performance and fault tolerance trade off across α. | metrics "Skill–tolerance tradeoff" |

## Tests and steps, by phase (plan §6)

| ID | Plain meaning |
|---|---|
| **Phase 0: does the code do what it should?** | |
| H0 | SPIRES changes are opt-in: old behaviour is bitwise unchanged. |
| H1 (test) | Same configuration and seed give bitwise-identical reservoirs and runs; also measures speed. |
| H3 (test) | A neuron replayed alone on its recorded input reproduces its spikes exactly. This is what makes the γ measurement possible. |
| H5 | One neuron driven by noise matches the reference simulation in the supplement. |
| H6 | A linear neuron's response to a constant input matches the tabulated values (plan Appendix A). |
| T3–T7 | Tests of the linear neuron type added to SPIRES (`FLIF_GL_LINEAR`). T4: a linear reservoir matches an independent numpy implementation. |
| A1, A2, A5 (A6) | SPIRES additions. A1: read each neuron's input current. A2: read the input weights. A5: multiply the recurrent weights by a constant. A6 (not built): remove single edges. Spec: `fault_theoretical_analysis/spires_additions_A1_A2_A5.md`. |
| TK1, TK2, TK3 | The task pipelines: Mackey-Glass, N-MNIST, cart-pole. Each checks the task's code before it is used. |
| FP1 | The fault protocol: which neurons are dropped, in what order, and that the drop persists. FP1i: the pairing across α still holds after calibration. |
| **Phase 1: the linear model** | |
| LF1 | In a linear reservoir, the measured shift of the surviving neurons equals the formula δ*. |
| LF6 | Removing neurons shrinks the effective gain as g₀√(1 − f_act). |
| LF9 | Rescaling the surviving weights (A5) restores the gain exactly. |
| **Phase 2: the operating point** | |
| OP1 | **Calibration.** For each task and α, tune bias, input strength and spectral radius so that every α sits at the same activity level and the same distance from instability. plan §5.2. |
| OP2 | **Measurement of the operating point** of a fault-free run: firing rates, mean inputs, γ per neuron, and the effective gain g₀. plan §5.6. |
| OP3 | Stationarity: firing rates don't drift during the measurement window. |
| **Phase 3: before the main experiment** | |
| GT1 | The fault-free gate: which α perform well enough without faults to be included. metrics "Fault-free gate". |
| PL1 | The pilot: 50 seeds at three α, to measure cost and set seed counts. plan §5.7. |
| PR1 | **Pre-registration.** Compute the predicted ranking M(α) and freeze every open decision, committed with a date, before any faulted data exist. Target 2027-01-01. |
| **Phase 4: the main experiment** | |
| MS1 | The main sweep: every task, α, seed and fault fraction. Produces S(f) and f₅₀ (H1). |
| TR1 | H4's correlation, computed from MS1. |
| **Phase 5: mechanisms** | |
| MX1 | H2a in the spiking reservoir: measured vs predicted mean shift. |
| MX2 | H2: predicted ranking vs measured f₅₀ ranking. |
| MX3 | LF6's gain-shrinkage check, in the spiking reservoir. |
| MX4 | H3: rescale after faults and measure how much skill comes back. |
| **Phase 6: robustness (optional)** | |
| RB1, RB2, RB3 | Robustness variants: other network topologies; edge removal instead of neuron removal; other operating points. |
| RS1 | The H1 verdict doesn't depend on the time step. |
| **Appendix C (optional)** | LF2–LF8, SF1–SF5, IV1, CD1: theory checks from the plan's previous version, not tied to a hypothesis. |

## Decisions and tracking

| ID | Meaning | Where |
|---|---|---|
| D1–D15 | The plan's open design decisions, such as D1 calibration (decided: matched operating point), D2 history length L and D15 cart-pole runtime. | plan §9 |
| D1a, D1b, D1c | Sub-decisions of D1: the g·G_DC target value, per-task or shared calibration, and how to run the unmatched robustness variant. | plan §9 |
| TD1–TD21 | Deferred items in this folder's tracker. | `DEBT.md` |
| B1–B10, L1, N1 | SPIRES defects (B), limitations (L) and non-bugs (N). | `SPIRES_BUGS.md` |

## Symbols

| Symbol | Meaning | Defined in |
|---|---|---|
| α | Fractional order of the neuron's memory, 0 < α ≤ 1. α = 1 is the ordinary leaky integrate-and-fire neuron. | theory "The GL-FLIF reservoir" |
| L | How many past steps the neuron's memory sums over (the "history length"). Proposed 1024 (D2). | plan §5.1 |
| c_k | The memory weights for k steps back. | plan Appendix B |
| ε_L | The **truncation leak**: the extra leak caused by cutting the memory off at L steps. Large at small α (0.47 at α = 0.1, L = 1024), zero at α = 1. | plan §5.1 table; theory `eq:epsL` |
| G_DC | The neuron's **DC gain**: how far a constant input moves the membrane potential. G_DC = 1/(1/τ_m + ε_L); 10 at α = 1, 1.76 at α = 0.1 (L = 1024). | plan §5.1 |
| τ_m | Membrane time constant (10 steps). | plan §5.1 |
| V_th, V_reset, V_rest | Threshold (1), value after a spike (0), resting value (0, always). | plan §5.1 |
| b | Bias: a constant input added to every neuron. | plan §5.1 |
| N | Number of neurons (400). | plan §5.1 |
| W, W_in | Recurrent weights (neuron to neuron) and input weights. | plan §3.2 |
| r_j | Neuron j's mean firing rate, in spikes per step. | theory "Linearization" |
| Ī_j, σ_I | Neuron j's mean input current, and its standard deviation. | supplement "Step 2" |
| V̄_j | The mean of neuron j's **free potential** (the potential it would have without threshold and reset). | theory "Linearization" |
| γ_j | Neuron j's **gain**: how much its firing rate rises per unit rise in free potential. Measured by replaying the neuron with its input shifted up and down. Zero for a neuron that never comes near threshold. | theory `eq:fI`; supplement "Measuring r_j, γ_j and V̄_j" |
| g, g₀, g(S) | The **effective recurrent gain** ρ(W diag γ): how strongly the network feeds back on itself. g₀ is fault-free; g(S) after removing the set S. | metrics "Effective recurrent gain" |
| g·G_DC | The distance-to-instability measure used for calibration. The network becomes unstable near g·G_DC = 1. Target proposed 0.8 (D1a). | plan §5.2 |
| ρ(·) | Spectral radius: the largest eigenvalue magnitude of a matrix. SPIRES's `spectral_radius` sets ρ(W), which is *not* g. | plan §3.3, pitfall 1 |
| f | **Fault fraction**: the fraction of neurons removed (0 to 0.40 in steps of 0.05). | metrics "Experimental setting" |
| f_act | The fraction of *active* neurons removed. What "active" means is TD1. | metrics "Effective recurrent gain" |
| S, U | The removed set of neurons and the survivors. | metrics "Mechanism metrics" |
| π_s | The random order in which seed s removes neurons; the removed set at fraction f is its first round(fN) entries. | metrics "Nested fault sets" |
| P(f), P(0), P_floor | Task performance with fault fraction f; fault-free performance; the no-skill level (NRMSE = 1 for Mackey-Glass). | metrics "Task metrics" |
| S(f) | **Normalized skill loss**: 0 = no loss, 1 = down to the no-skill level. Not clipped. | metrics "Normalized skill loss" |
| f₅₀ | **Half-skill fault fraction**: the fault fraction at which half the skill is gone. The headline number. | metrics "Half-skill fault fraction" |
| δ*, δ*_L(S) | The predicted **mean shift**: how far the survivors' average potential moves when S is removed. | metrics "Predicted mean shift" |
| M(α) | The predicted output-level shift, averaged over seeds; ranks the α for H2. | metrics "The predicted score" |
| Δȳ(S), m(S) | How far the frozen readout's mean output moves when S is removed, and that divided by the target's std (one seed). M(α) is the seed mean of m. | metrics "Output-level shift"; `analysis/mean_shift.py` |
| Direct, propagated channel | The two parts of a fault's effect on the output: what the readout loses from the removed neurons themselves (direct), and the change in the survivors (propagated). | theory "Two channels and two components" |
| κ̄_j, post-reset correction | κ̄_j is neuron j's average reset size per spike. The readout reads the potential after resets, which moves by only (1 − G_DC κ̄ γ) times the free potential's shift, because extra spikes bring extra resets. Whether M(α) uses this is TD19. | theory "Theory versus implementation (SPIRES)" |
| ε_δ | Relative error between measured and predicted mean shift (H2a). | metrics "Mean-shift accuracy" |
| c | The rescaling factor for H3: c = g₀/g(S). | metrics "Gain-restoration recovery" |
| R(f) | The fraction of lost skill recovered by rescaling (H3). | metrics "Gain-restoration recovery" |
| NRMSE | Normalized root-mean-square error: prediction error divided by the target's standard deviation. Mackey-Glass's metric. | metrics "Mackey-Glass prediction" |
| λ | Ridge regularization strength of the readout. | plan §5.3 |
| h (in OP2) | The input shift used to measure γ: 0.2 σ_I. Also checked at h/2 and 2h. | plan §5.6 |
| h (in Mackey-Glass) | The prediction horizon (1 step) or, in `mg.c`, the integration step (0.01). Context tells which. | plan §5.3 |

## Other terms

| Term | Meaning |
|---|---|
| SPIRES | The reservoir simulator (`spires-rl-1.0`). |
| FLIF, GL-FLIF | Fractional leaky integrate-and-fire neuron, computed with the Grünwald–Letnikov (GL) sum over past states. |
| `FLIF_GL_LINEAR` | The SPIRES neuron type without threshold or reset, used for the linear-model tests. |
| linear FOR, `eq:linfor` | The linearized reservoir of the theory document ("fractional-order reservoir"). |
| `CLAMP_LOW`, F-all | The fault type: a removed neuron's incoming and outgoing weights are zeroed and it reads 0. |
| Golden run | The fault-free run whose recordings define the operating point. |
| Readout | The trained linear map from reservoir states to the task output. Trained once without faults, then frozen. |
| Post-reset V | The membrane potential after the threshold-and-reset step: what SPIRES reports and what the readout uses (D11). |
| Washout | Steps run before recording, so the start-up transient doesn't count. |
| Matched operating point | D1: every α is calibrated to the same activity and the same g·G_DC. |
| Nested fault sets | The set removed at a larger f contains the set removed at a smaller f. |
| Fresh reservoir rule | Every run builds its reservoir anew from (config, seed) and never undoes faults (plan §3.3, pitfall 11). |
| Persistence | Predicting the next value as the current one; a baseline for Mackey-Glass. |
| Harness | The code in `harness/` that runs experiments on top of SPIRES. |
| Ridge numerics check | Compares the harness's readout solve with an independent SVD solve on real reservoir features, at every λ (`tests/tasks/run_ridge_numerics.sh`; DEBT TD7). |
| SVD | Singular value decomposition; the readout is solved with it because it stays accurate when the features are nearly redundant. |
| Pairing fingerprint, `reservoir_shape_hash` | A hash of the signs of W and of the raw input weights. It is the same for every α of one seed even after calibration rescales W, so it confirms runs are paired (DEBT TD8; FP1i). |
| Provenance, `"meta"` | The block in every run's JSON that says exactly which code built it: commits, dirty flags and hashes of SPIRES, the linked library and the binary's sources (README, "Build"). |
| Batch means | Estimating a standard error by cutting a time series into batches and taking the spread of the batch averages; used by OP3 (DEBT TD18). |
| ORCA | PSU's Slurm compute cluster, proposed for the main sweep (D15). |
| Censored f₅₀ | When S(f) never reaches 0.5 on the grid (reported as > 0.40), or already passes 0.5 at the first point (reported as < 0.05). |
