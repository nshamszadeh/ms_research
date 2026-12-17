# Simulation plan: fault tolerance of fractional-order reservoirs (H1–H4)

Redrafted 2026-12-15 around the hypotheses of the research proposal (`ECE 563, Fall 2026`, Section 5). The previous version (2026-11-04 to 2026-12-02) was organized around verifying the theory's predictions P1–P7. That version is in git at commit `97c3850`; its tests that no hypothesis needs are listed in Appendix C, with their IDs unchanged.

## 0. How to use this document

Read, in this order:

1. This file, Sections 1–5.
2. `technical_documents/metrics/experiment_metrics.tex`. **It is the authority for every metric and decision rule** ($S(f)$, $f_{50}$, the H1 verdict, $M(\alpha)$, $\tau_b$, $g$, $R(f)$, the H4 correlation). This plan says how to generate the data those metrics need; it does not redefine them. Items marked `\decide{}` there are listed again in Section 9.
3. `neuron_dropout_FOR.tex`, Sections 1.2 (linearization), 2 (fault as forcing), 4 (where the reservoir settles: `eq:dstar`, `eq:geff`) and 9 (SPIRES notes). The other sections matter only for Appendix C.
4. The SPIRES files in Section 3.1.

Conventions:

- Test IDs are stable. Use them in code, file names and `RESULTS.md`. IDs kept from the previous version keep their meaning.
- Equations are cited by LaTeX label (for example `eq:dstar`).
- **Proposed** means a starting point. Confirm with the user before reporting a proposed value as a pass/fail criterion.
- Priority: **must** = needed for the Heilmeier midterm (2027-02-21); **should** = strengthens it; **could** = if time allows.

## 1. The hypotheses and how they are tested

**Research question.** How tolerant are fractional-order reservoirs (order 0 < α < 1) to neuron dropout, compared with the integer-order reservoir (α = 1)? A dropped neuron has its incoming and outgoing weights set to 0 (F-all, `CLAMP_LOW` in SPIRES).

**Tasks.** Mackey-Glass prediction (NRMSE), N-MNIST classification (accuracy), CartPole-v1 control (mean episode return).

**Fault tolerance** is measured by the normalized skill loss $S(f)$ and the half-skill fault fraction $f_{50}$ (metrics document, Section 3).

| ID | Hypothesis (proposal §5.1) | Experiment | Metric and decision rule (metrics document) | Plan |
|---|---|---|---|---|
| H1 | The integer-order reservoir is more fault-tolerant than every fractional order | Main sweep: α = 0.1, 0.2, …, 1.0; f = 0, 0.05, …, 0.40; 400 seeds; frozen readout | $f_{50}(1) - f_{50}(\alpha) \ge 0.05$ with non-overlapping 95% CIs, for ≥ 2/3 of gate-passing fractional orders; one verdict per task | MS1 |
| H2 | The most fault-tolerant α is the one that minimizes the predicted mean shift | Rank α by $M(\alpha)$ from the linear FOR, before any faulted data exist; compare with the measured $f_{50}$ ranking | Kendall $\tau_b \ge 0.5$ supports, $\le 0.2$ refutes; must beat the naive ranking by $P(0)$ | PR1, MX2 |
| H2a | (supporting) The linear prediction of the mean shift is accurate | Measured vs predicted survivor shift | $\epsilon_\delta \le 0.10$ at every α | LF1, MX1 |
| H3 | Most of the degradation comes from the shrinking effective gain; restoring it recovers ≥ 50% of the lost skill at every α | Rescale the surviving recurrent weights so that $g$ returns to $g_0$, at f ∈ {0.1, 0.2, 0.4} | $R(f) \ge 0.5$ at every (α, f) | LF6, MX3, MX4 |
| H4 | Fault-free performance and fault tolerance are anti-correlated across α | Main sweep (no extra runs) | 95% CI of Spearman's correlation between $U(\alpha)$ and $f_{50}(\alpha)$ entirely below 0 | TR1 |

**What the theory is for now.** The theory no longer has its own list of predictions to verify. It supplies two mechanisms that the hypotheses test: the mean shift $\delta^*$ (H2, H2a) and the gain shrinkage $g\sqrt{1-f}$ (H3). The Feb 21 milestone also includes a derivation audit: every claim in `neuron_dropout_FOR.tex` is labelled proved, numerically verified or conjecture. Appendix C lists the old tests that can move a claim to "numerically verified" if time allows.

**Robustness (could, after the midterm).** The proposal's robustness variations (other topologies, edge removal, other operating points) are Phase 6.

### 1.1 Milestones (proposal §5.4) and status on 2026-12-15

| Date | Simulation and theory milestone | Status |
|---|---|---|
| 2026-12-14 | SPIRES additions and determinism tests pass. Linear FOR verified, throughput measured | **Behind.** The linear neuron is finished (Section 2). A1, A2, A5, H1 and the throughput measurement are not done |
| 2027-01-01 | Per-α calibration done. Task pipelines working, fault-free gate results for all α. Predicted α ranking committed | Not started. Needs the decisions in Section 9 first |
| 2027-01-17 | Main sweep running, Mackey-Glass first | — |
| 2027-01-31 | Main sweep complete on all tasks (H1, H4). Mean-shift accuracy checked (H2a). Most- and least-tolerant α identified (handed to the FPGA track) | — |
| 2027-02-21 | Gain rescaling (H3), α ranking analysis (H2), derivation audit. **Heilmeier midterm: simulation study complete** | — |
| 2027-03-07 | Robustness variations, if time allows | — |
| 2027-03-14 | Simulation frozen. **Heilmeier final: hardware agrees with simulation** (Spearman ρ ≥ 0.8 on the Mackey-Glass α ranking) | — |

### 1.2 Ground rules

1. Do not edit `neuron_dropout_FOR.tex` or `linearization_supplement.tex`. Record every disagreement between simulation and document in `RESULTS.md`, with numbers, and report it. The user decides what changes in the documents.
2. Never touch Lemma 1 (Section 1.1 of the theory). It is the user's own proof, still unfinished.
3. `eq:spikelin` may contain an unfinished edit. The equation to use is $s_{j,n} \approx r_j + \gamma_j (V^f_{j,n} - \bar V_j)$ with $\gamma_j = f_j'(\bar I_j)/G_{\mathrm{DC}}$.
4. **SPIRES checkouts and source control.**
   - **Use** `/home/spacebar/school/psu/research/spires-rl-1.0`, branch `nshamsza/fault-simulations` (origin: the user's fork `github.com/nshamszadeh/spires-rl-1.0`).
   - **Don't modify** `/home/spacebar/school/psu/research/spires`; it is a read-only reference.
   - **The user does all source control.** Never commit, push, branch, stash, reset or checkout. Edit working trees only, and at the end of each task list the tracked files you changed, including `lib/libspires.a`, which every rebuild modifies.
5. Keep SPIRES additions opt-in: a reservoir built from the same config and seed must have bitwise-identical weights and dynamics before and after a change (H0).
6. The user writes core SPIRES code; the agent writes specifications and tests, reviews, and implements when asked.
7. When reporting results, first say in plain terms what each test shows, then give the numbers. The user has a BS in mathematics but no background in perturbation theory or spiking networks.
8. Everything in the metrics document marked `\decide{}`, the gate thresholds and the predicted ranking are fixed and committed **before any faulted task data are generated** (pre-registration, metrics document Section 5).

## 2. What already exists (2026-12-15)

**SPIRES, branch `nshamsza/fault-simulations`.**
- The fault-injection port (commit `811d1a0`): `CLAMP_LOW` (F-all), random or chosen victim, restore from a pristine weight snapshot.
- The linear neuron `FLIF_GL_LINEAR` (uncommitted, steps 1–6 of `linear_model_spires_architecture.md` done):
  - the FLIF_GL update with no threshold, reset or refractory period, so its $V$ is the free potential $V^f$;
  - each neuron transmits `gain[j]*V_j + offset[j]` (`spires_set_linear_output`); with gain = γ and offset = $r - \gamma\bar V$ the reservoir is exactly the linear FOR `eq:linfor`;
  - `spires_read_output_state` reads what each neuron transmitted;
  - faults and restores work on it; plasticity and coarse-graining are rejected.
- Tests, kept in `ms_research/simulations/dropout_verification/tests/spires/`: T5 (output setter and reset), step 5 (unsupported combinations), T6 (a fault on a linear reservoir matches the plan's fault recursion to 2×10⁻¹⁴). Run earlier but not kept as files: T0 (spiking output unchanged), T1–T3, T7, and a 3.8×10⁻¹⁵ match between a linear reservoir and an independent `eq:linfor`.

**Documents.** `experiment_metrics.tex` (all metrics, with open decisions), `linear_model_spires_architecture.md`, `thesis_schedule.tex`.

**Not yet existing.** Task pipelines for all three tasks, the harness, the calibration, A1/A2/A5, and any task data.

## 3. SPIRES facts you need

### 3.1 Files

| File | What is in it |
|---|---|
| `include/spires.h` | Public API, including the fault-injection section and the linear-neuron calls |
| `src/reservoir.c` | `step_reservoir`, `neuron_output`, `compute_output`, `train_output_ridge_regression`, `reset_reservoir`, weight init and rescaling |
| `src/neurons/flif_gl.c`, `flif_gl_linear.c` | The GL-FLIF update (spiking and linear), history ring buffer, `MAX_MEM_LEN` |
| `src/neuron.c` | Neuron dispatch and the shared GL coefficients `compute_gl_coeffs` |
| `src/fault.c`, `src/fault.h` | `CLAMP_LOW`, chosen-neuron faults, restore |
| `src/synapse.c`, `src/synapses/simple.c` | Recurrent weights; `synapse_zero_neuron`, `synapse_restore_neuron` |

Build: `make CC=gcc` (the Makefile defaults to `clang`, which is not installed). Link with `lib/libspires.a -fopenmp -lopenblas -llapacke -lm`.

### 3.2 Symbol mapping

| Theory | SPIRES | Notes |
|---|---|---|
| $\Delta t$ | `cfg.dt` | Always 1.0 (Section 5.8) |
| $V_{\mathrm{th}}, V_{\mathrm{reset}}, V_{\mathrm{rest}}, \tau_m, \alpha, b, t_{\mathrm{ref}}$ | `neuron_params[0,1,2,3,4,6,7]` | Order `[V_th, V_reset, V_rest, tau_m, alpha, T_mem, bias, t_ref]` |
| $L$ | `T_mem = L + 1` | Capped at `MAX_MEM_LEN = 20000` |
| $c_k$ | shared array, `c[0]=1`, `c[k] = c[k-1](1-(α+1)/k)` | |
| $W$, $W_{ij}$ from $j$ to $i$ | `spires_read_weights`, row-major `W[i*N+j]` | Rescaled at construction so that $\rho(W)$ = `spectral_radius` |
| $W^{\mathrm{in}}$ | `input_strength × W_in` | Raw `W_in` via `spires_read_input_weights` (A2, not yet implemented) |
| $s_n$ | `spires_read_spike_state` after `spires_step` | Failed neurons read 0 |
| $V_n$ (post-reset) | `spires_read_reservoir_state` | Failed neurons read 0 |
| $V^f_n$ | not available for spiking neurons | Not needed for H1–H4 (Section 5.6) |
| $I_n$ | not available | A1 |
| $g = \rho(W\,\mathrm{diag}(\gamma))$ | not a config parameter | From measured γ (OP2) |

### 3.3 Pitfalls

1. **`spectral_radius` is not g.** SPIRES sets $\rho(W)$; the effective gain is $g = \rho(W\,\mathrm{diag}(\gamma))$.
2. **Truncation moves the stability boundary.** A real eigenvalue $\lambda_W$ of $W\,\mathrm{diag}(\gamma)$ destabilizes at $\lambda_W G_{\mathrm{DC}} = 1$, not at $\lambda_W\tau_m = 1$. At small α the difference is large (Section 5.1).
3. **Don't use `spires_train_ridge`.** It resets the reservoir first and has no washout. Record states and train readouts in the harness.
4. **`spires_reservoir_reset` resets neurons only.** Weights and injected faults persist. This is what makes the incremental fault protocol (Section 5.4) work.
5. **`CLAMP_LOW` is F-all.** It zeroes row and column *j*, sets $V_j = 0$ and marks *j* failed. A failed neuron is not updated, and its spike and state read as 0, so its readout weight has no effect.
6. **The fault system snapshots $W$ when it is created.** Create it after the reservoir is built. `spires_restore_reservoir` restores only the failed neurons' rows and columns from that snapshot, so any other change to $W$ is not undone (`SPIRES_BUGS.md`, B6). The harness never restores (pitfall 11).
7. **`spires_step(r, NULL)` crashes**, although `spires.h` documents NULL as zero input: `step_reservoir` passes the pointer to `cblas_dgemv`. Pass a zero vector until this is fixed (reported 2026-12-14).
8. **Stepping is deterministic.** Run each simulation single-threaded (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`) and parallelize across processes (22 cores, 15 GB RAM).
9. **Weight distributions.** Each nonzero weight of $W$ and $W_{\mathrm{in}}$ has magnitude uniform on $[0,1)$ and is positive with probability `ei_ratio`.
10. **Cost.** Each neuron update costs O(min(n, L)) for the history sum, n being the steps since the last reset. Total cost ∝ N × min(n, L) per step.
11. **Construction is deterministic; every run uses a fresh reservoir.** A reservoir built from the same (config, seed) has bitwise-identical $W$, $W_{\mathrm{in}}$ and initial state (checked by H1). So every run builds its reservoir from (calibrated config file, seed) and destroys it at the end, and the harness **never calls `spires_restore_reservoir` or `spires_restore_neuron`**. Each run hashes $W$ and $W_{\mathrm{in}}$ right after construction into its JSON; runs that should share a reservoir (MS1 and MX4 of the same task, α and seed) must have equal hashes, or the later run aborts. Definition of a run per experiment: `spires_additions_A1_A2_A5.md`, "Harness rule".

## 4. SPIRES additions

| ID | Addition | Needed by | Priority |
|---|---|---|---|
| A1 | **Input-current log.** Per-reservoir array `last_input[N]`; `step_reservoir` stores `total_input` (recurrent + external, before the bias) for each updated neuron and NaN for failed ones. `spires_read_input_currents(r, buf)` | OP2 (γ by replay; $\bar I$), MX1 (measured mean shift) | must |
| A2 | **Input-weight reader.** `spires_read_input_weights(r, buf)`: N × `num_inputs`, row-major, unscaled (the caller applies `input_strength`, so it can match SPIRES's rounding) | T4, OP2 (mean-input identity) | must |
| A5 | **Recurrent weight scaling.** `spires_scale_recurrent_weights(r, c)`, c > 0, refused with plasticity: multiplies every stored recurrent weight by c. On a faulted reservoir this scales exactly $W_{\mathcal{U}\mathcal{U}}$, because failed rows and columns are zero. A scaled reservoir can no longer be restored (both restore calls return an error); it is destroyed, and the next run builds a fresh one (pitfall 11). Small design chosen 2026-12-15 | MX4 (H3) | must |
| A6 | **Edge-removal fault.** Zero one chosen or random $W_{ij}$, with restore | RB2 | could |

Dropped from the previous version: A3 (F-out, F-in, partial scaling, transient mask) and A4 (state fork). Faults are present before each run (Section 5.4), so there is no fault time to fork at, and the direct/propagated channel split can be computed from F-all runs alone (theory Section 2; previous plan Section 5.8).

Each addition gets a test: H0 for all, plus the checks under OP2 (A1, A2), MX4 (A5) and RB2 (A6). Full specifications and unit tests for A1, A2 and A5: `spires_additions_A1_A2_A5.md` (2026-12-15).

## 5. Experimental design

### 5.1 Reservoir configuration (proposed)

- N = 400, decision **D3** (the proposal's precision target, 5 points of fault fraction, is 20 of 400 neurons). `SPIRES_CONN_RANDOM`, `connectivity = 0.1`.
- `FLIF_GL` neurons, α ∈ {0.1, 0.2, …, 1.0}. At α = 1 the GL update is exactly the forward-Euler LIF ($c_1 = -1$, $c_k = 0$ for k ≥ 2), so the integer-order baseline runs through the same code as every other order.
- `dt = 1`, $\tau_m = 10$, $V_{\mathrm{th}} = 1$, $V_{\mathrm{reset}} = V_{\mathrm{rest}} = 0$, $t_{\mathrm{ref}} = 0$. **Keep $V_{\mathrm{rest}} = 0$ in every run** (decided 2026-12-15, with T4). Only then do three things agree on how the run starts: SPIRES (history summed over the steps since reset; $x_0 = V_{\mathrm{rest}}$ used only in the leak), the FPGA (history RAM cleared to 0, always L MACs, leak folded into $c_1$), and `eq:linfor` read with zero pre-history. A resting offset is expressed through the bias instead: $V_{\mathrm{rest}}$ enters the update only as $V_{\mathrm{rest}}/\tau_m$, the same as bias. The bias $b$, `input_strength` and `spectral_radius` are set per (task, α) by calibration (Section 5.2).
- History length: **decision D2**. Proposed L = 1024 (`T_mem = 1025`). The truncation leak $\varepsilon_L$ and DC gain $G_{\mathrm{DC}} = (1/\tau_m + \varepsilon_L)^{-1}$ vary strongly with α at any practical L:

  | α | 0.1 | 0.2 | 0.3 | 0.4 | 0.5 | 0.6 | 0.7 | 0.8 | 0.9 | 1.0 |
  |---|---|---|---|---|---|---|---|---|---|---|
  | $\varepsilon_L$, L = 256 | 0.537 | 0.283 | 0.146 | 0.073 | 0.035 | 0.016 | 0.007 | 0.003 | 0.001 | 0 |
  | $G_{\mathrm{DC}}$, L = 256 | 1.57 | 2.61 | 4.07 | 5.78 | 7.39 | 8.61 | 9.36 | 9.75 | 9.93 | 10.00 |
  | $\varepsilon_L$, L = 1024 | 0.468 | 0.215 | 0.096 | 0.042 | 0.018 | 0.007 | 0.003 | 0.001 | 0.000 | 0 |
  | $G_{\mathrm{DC}}$, L = 1024 | 1.76 | 3.18 | 5.09 | 7.04 | 8.50 | 9.34 | 9.75 | 9.92 | 9.98 | 10.00 |

  At α = 0.1 the truncated neuron is six times leakier at DC than at α = 1. Without calibration, low orders would sit far from threshold and far from instability, and H1 would compare operating points, not memory kernels. This is why Section 5.2 matters.
- `ei_mode = SPIRES_EI_PER_SYNAPSE`, `ei_ratio = 0.5` (zero-mean weights, which `eq:geff` assumes). `SPIRES_SYNAPSE_SIMPLE`, sparse backend, no plasticity.

### 5.2 Calibration across α (OP1)

**Decision D1: matched operating point (option b). Decided by the user on 2026-12-15.**

Changing α changes three things at once: the DC gain $G_{\mathrm{DC}}$ (Section 5.1), the effective recurrent gain $g$ (through each neuron's γ), and the memory kernel. Only the last is the object of study. Option (b) holds the first two fixed, so H1 asks: *at the same activity and the same distance to instability, is a fractional memory kernel less fault-tolerant?* It also makes H2 a sharp test, because with the operating point matched, differences in $M(\alpha)$ come only from $\varepsilon_L$ and the spread of γ.

**Target.** Per (task, α):
- $b$ and `input_strength` set so that ≥ 70% of neurons are active at 0.02–0.15 spikes per step;
- `spectral_radius` set so that $g\,G_{\mathrm{DC}}$ is within 5% of a common target (proposed 0.8).

The regime is defined by $g\,G_{\mathrm{DC}}$ rather than $g\tau_m$ (pitfall 2); at α = 1 they coincide. This settles the open question from the theory review for this plan; the theory document's own wording is the user's call.

**Procedure (OP1).**
1. Start from the DC-normalized configuration: the α = 1 values of $b$, `input_strength` and `spectral_radius`, each multiplied by $G_{\mathrm{DC}}(1)/G_{\mathrm{DC}}(\alpha)$, computed exactly from α and L. Because $\bar V = G_{\mathrm{DC}}(V_{\mathrm{rest}}/\tau_m + \bar I + b)$, this gives every order the same mean potential for the same mean drive, and approximately the same $g\,G_{\mathrm{DC}}$. It is only a starting point.
2. Golden run on one seed, then measure rates and γ by replay (OP2).
3. Adjust $b$ and `input_strength` for activity, and `spectral_radius` for $g\,G_{\mathrm{DC}}$. Repeat from step 2 until both are on target (expected 1–3 rounds).
4. Check on 10 seeds: the median $g\,G_{\mathrm{DC}}$ must be within 5% of target, and the activity in band.

All seeds use the calibrated parameters; only the random weights differ. Save each configuration in `experiments/`, with the achieved activity and $g\,G_{\mathrm{DC}}$.

**Cart-pole.** The input depends on the policy, which depends on the readout, which is trained after calibration. Calibrate on recorded trajectories of the expert controller (D9), played back open-loop.

**Calibration is frozen.** It is done once per (task, α) on the fault-free reservoir, and nothing is retuned at any f > 0: every fault level uses the f = 0 configuration and the f = 0 readout. Re-matching $g\,G_{\mathrm{DC}}$ after faults would apply the H3 intervention to every run and remove H3's control arm (MX4).

**Options not chosen** (for the thesis's justification of D1):
- (a) Fixed SPIRES parameters across α (`spectral_radius` 0.9, summer bias fit $b(\alpha) = 0.057 + 0.986\,e^{-7.083\alpha}$). $g\,G_{\mathrm{DC}}$ would differ several-fold across α, so H1 would compare distances to instability. H2 would become nearly circular: $M(\alpha)$ and $f_{50}$ would both track that distance. The summer bias fit also comes from another configuration (Δt = 0.1, $\tau_m = 20$, L ≈ 100) and does not transfer. Kept as robustness variant RB3.
- (c) Best $P(0)$ per α. Tuning for $P(0)$ pushes reservoirs toward instability, which also lowers $f_{50}$, so it could manufacture H4's anti-correlation. The most expensive option.
- (d) DC-normalized scaling alone. Exact only for the mean drive. Input fluctuations pass through each kernel differently, so rates and γ do not match exactly. Used as the starting point of (b).
- (e) Matched activity only. Leaves the distance to instability uncontrolled.

**Robustness (RB3, Mackey-Glass).** Two other targets, $g\,G_{\mathrm{DC}}$ = 0.6 and 0.95 (replacing the proposal's "spectral radius 0.8 and 1.0"), and option (a). If the H1 verdict keeps its sign under (a), it does not depend on the normalization. If the sign flips, that is a finding: the tolerance differences then come from the operating point, not the memory kernel.

### 5.3 Tasks

Each task has an input encoding, a readout trained once on the fault-free reservoir and then frozen, and an evaluation. The metrics document defines $P$, the floors and the gate. Open choices are decisions D4–D8.

**Mackey-Glass (cheapest; first).**
- Series: $\tau_{\mathrm{MG}} = 17$, $a = 0.2$, $b = 0.1$, exponent 10, integrated with RK4. Reuse the generator of `summer-GRA-research/code/faulty_mackey_glass_prediction/faulty_mackey_glass_experiment.c`, after fixing its delay interpolation if needed (it approximates the midpoint delay by a buffer offset); check it against a reference series in TK1.
- One input channel; target $x_{n+h}$. Horizon, sampling step and train/test lengths: **D4** (proposed: h = 1 sample, sampling step 1, washout ≥ max(5L, 5000) steps, 10 000 training and 5 000 test steps).
- Readout: ridge regression on post-reset $V$ with a bias column; λ chosen once per α on the fault-free validation split, then fixed.

**N-MNIST.**
- Input: 34 × 34 × 2 polarity channels = 2312 inputs, events binned in time. Bin width and spatial downsampling: **D5** (proposed: 5 ms bins, about 60 steps per sample; 2 × 2 spatial pooling to 578 inputs to keep the input product cheaper than the neuron update).
- The reservoir is reset (`spires_reservoir_reset`) at the start of every sample. Faults persist across resets (pitfall 4). With about 60 steps per sample, the history never exceeds 60 terms, so L hardly affects the cost here.
- Readout features and aggregation: **D6** (proposed: per-neuron spike counts in 4 time windows per sample, 1600 features, ridge regression to one-hot classes).
- Data: a fixed training subset and a fixed test subset, the same for every α, f and seed (proposal risk mitigation). Sizes from the pilot (Section 5.7); proposed starting point 10 000 training and 2 000 test samples, stratified by class.

**Cart-pole.**
- Dynamics: CartPole-v1. **D7**: run Gymnasium from Python through a `ctypes` wrapper of `libspires`, or port the CartPole-v1 equations to C (about 40 lines) and validate the port against Gymnasium. Recommended: the C port, validated in TK3 to 10⁻¹² over 10 000 random-action steps, so the whole pipeline is one C program; the thesis can then say the dynamics are identical to Gymnasium's.
- Observation encoding and control step: **D8** (proposed: 4 observations, each split into positive and negative parts, 8 inputs; 5 reservoir steps per environment step with the observation held).
- Readout training: **D9** (the metrics document's open item). With a frozen readout trained per (α, seed), only supervised training is affordable. Proposed: behavior cloning of a linear expert controller (LQR on the linearized cart-pole) with 3 rounds of DAgger, ridge regression to the expert's action, action = sign of the readout. Reinforcement learning of the readout (as in the summer spires-rl work) would cost orders of magnitude more over 4000 readouts.
- Evaluation: 100 episodes with fixed environment seeds, the same for every α, f and reservoir seed; the reservoir is reset at the start of each episode and run for a washout with the first observation held (proposed 50 steps).
- Floor: a uniform random policy on the same 100 episode seeds (measured in GT1; about 22).

### 5.4 Fault protocol

- **Nested sets.** For each seed s, one random permutation $\pi_s$ of the N neurons, drawn from the fault seed. The dropped set at fraction f is the first $\mathrm{round}(fN)$ neurons of $\pi_s$. The same $\pi_s$ is used for every α and task, so comparisons are paired (metrics document, Section 2).
- **Faults present before the run** (an open decision in the metrics document; proposed and assumed here). There is no recovery transient: the washout already runs on the faulted reservoir.
- **Procedure per (task, α, seed).**
  1. Build a fresh reservoir from (calibrated config, seed) and record its hash (pitfall 11). Create the fault system immediately (pitfall 6).
  2. Fault-free run: washout, record training states, train and freeze the readout, evaluate $P(0)$.
  3. For f = 0.05, 0.10, …, 0.40: fault the next neurons of $\pi_s$ with `spires_fault_neuron`, reset the neurons, washout, evaluate $P(f)$ with the frozen readout and the frozen calibration (Section 5.2). Because the sets are nested, each level only adds faults, so nothing is ever restored.
  4. Save the readout to disk per (task, α, seed) for the later runs that reuse it (MX4), then destroy the reservoir.
- Faulting by `spires_fault_neuron` chosen-index calls, never `spires_generate_fault`, whose victim choice would not follow $\pi_s$.
- FP1 checks the protocol.

### 5.5 Seeds and random streams

Each seed s fixes four independent streams, derived from s with distinct salts: reservoir weights (`cfg.seed`), task data (input noise, Mackey-Glass start, training/test subset order), fault permutation $\pi_s$, and nothing else. Cart-pole episode seeds and the N-MNIST subsets are fixed globally, not per seed. Record all of them in each run's metadata.

### 5.6 What the mechanism metrics need

**Golden operating point (OP2), per (task, α), on a subset of seeds** (proposed 50; **D10**). $M(\alpha)$ is a seed average used only to rank orders, so it does not need 400 seeds.
- From a fault-free run with A1 logging: rates $r_j$, mean input $\bar I_j$, input standard deviation $\sigma_{I,j}$, and the mean free potential, $\bar V_j = G_{\mathrm{DC}}(V_{\mathrm{rest}}/\tau_m + \bar I_j + b)$. That identity is exact for time averages (the free potential is affine in the input), so no shadow neurons are needed.
- γ by offline replay: replay each neuron alone, built with SPIRES's internal `init_neuron`/`update_neuron` and the same parameters, on its logged input shifted by ±h, ±h/2 and ±2h, with h = 0.2 σ_I. γ is the central-difference rate slope divided by $G_{\mathrm{DC}}$ (`eq:fI`). Accept when the three step sizes agree within 10%; otherwise flag the neuron.
- Then $A = -\mathrm{Id}/\tau_m + W\,\mathrm{diag}(\gamma)$, $g_0 = \rho(W\,\mathrm{diag}(\gamma))$, and the predicted shift $\delta^*_L(\mathcal{S})$ and output-level score $M(\alpha)$ of the metrics document. These are linear algebra on measured quantities; no linear-reservoir simulation is needed.

**Measured mean shift (MX1).** With A1 logging in a faulted run: $\hat\delta_{\mathcal{U}} = G_{\mathrm{DC}}\,(\bar I'_{\mathcal{U}} - \bar I_{\mathcal{U}})$, the change in survivors' mean free potential, again exact for time averages. The golden run is the f = 0 run of the same seed.

**Which state the readout uses** is decision **D11** (metrics document): post-reset $V$ (what SPIRES and the FPGA read), spike counts, or $V^f$. Whatever the readout uses, $M(\alpha)$ must be computed for that state; for post-reset $V$, apply the mean correction of theory Section 9.

**Stationarity.** The linearization assumes a stationary operating point. Mackey-Glass and cart-pole under a fixed policy are close to that; N-MNIST is not (each sample is about 60 steps, reset each time). For N-MNIST, $r$, $\bar I$ and γ are averages over the test-sample ensemble, and H2's prediction is expected to be weakest there. Report H2a per task; a large $\epsilon_\delta$ on N-MNIST is a finding, not a pipeline failure.

### 5.7 Runtime budget and the pilot

Cost per reservoir step is $N \cdot \min(n, L) \cdot t_{\mathrm{MAC}}$ plus the input product. **Measured by H1 (2026-12-15, `RESULTS.md`):**
- $t_{\mathrm{MAC}} \approx$ 1.4 ns, which is 0.575 ms per step at N = 400, L = 1024 (0.150 ms at L = 256, 0.047 ms at L = 64).
- The 578-input product adds about 0.03 ms.
- N-MNIST-shaped runs (history ≤ 60) take 0.060 ms per step.

**The machine is not 22 cores.** 22 concurrent single-threaded copies deliver a total of 13 670 steps/s at L = 1024, which is **7.9 single-core equivalents**. The CPU has 6 performance cores with 2 threads each, 8 efficiency cores and 2 low-power ones. At L = 1024 each reservoir's history is 3.3 MB, so 22 copies stream about 45 GB/s, close to the memory bandwidth. The wall times below use 7.9 equivalents. For N-MNIST that load factor is assumed, not measured.

| Task | Steps per (α, seed): train + 9 evaluations | × 10 α × 400 seeds | Wall time, measured rates |
|---|---|---|---|
| Mackey-Glass, L = 1024 | ≈ 1.2×10⁴ + 9 × 1×10⁴ ≈ 1×10⁵ | 4×10⁸ | ≈ 8 h |
| N-MNIST (10k train, 2k test, 60 steps; history ≤ 60) | 6×10⁵ + 9 × 1.2×10⁵ ≈ 1.7×10⁶ | 7×10⁹ | ≈ 15 h |
| Cart-pole (100 episodes, ≤ 500 env steps × 5), L = 1024 | training (DAgger) ≈ 10⁶ + 9 × 2.5×10⁵ ≈ 3×10⁶ | 1.3×10¹⁰ | **≈ 260 h (11 days): not feasible** |
| Cart-pole at L = 256 | same | same | ≈ 70 h |
| Cart-pole at L = 64 | same | same | ≈ 22 h |

The H3 runs (3 fault levels) and OP2 (≈ 7× a golden run, 50 seeds) add about 50%. The γ re-measurements of MX3 and MX4 are a separate item: 10 seeds × 3 fault levels × 2 states (faulted, rescaled) × 10 α × 3 tasks = 1,800 OP2 runs, about 450 single-core hours, which is **about 57 h** at 7.9 equivalents. If the pilot shows that is too much, cut to 5 seeds or to f = 0.2 only.

**Cart-pole must be reduced (decision D15).** At L = 1024 the main sweep alone exceeds the time to the Feb 21 milestone. The options can be combined:
- (a) fewer seeds for cart-pole, the number set by the pilot's $f_{50}$ spread;
- (b) cheaper readout training: fewer DAgger rounds or shorter rollouts. Training is 10⁶ of the 3×10⁶ steps per (α, seed);
- (c) a shorter L for cart-pole only, reported as a deviation. Because $\varepsilon_L$ depends on L, this changes the reservoir that is compared across tasks;
- (d) speeding up the GL history sum in SPIRES. It indexes the ring buffer with a modulo per term; two contiguous loops would vectorize. That would help a single process several-fold, but less at full load, where memory bandwidth limits.
- (e) **running the sweeps on ORCA**, PSU's Slurm cluster, which the user has access to (2026-12-15, https://orca.pdx.edu/). It has 25 nodes, each with an AMD EPYC 9534 (64 cores) and 576 GB RAM. All nodes have GPUs, which these runs don't use. Partitions: `short` 4 h, `normal` 7 days, `long` 20 days. Slurm job arrays are supported. A job gets one core unless it asks for more. Per-user limits are not published.
  - **Rough expectation, to be measured.** The EPYC 9534's 256 MB L3 holds 64 L = 1024 histories (3.3 MB each), so a node should scale far better than the laptop: order 10⁵ steps/s per node, versus 1.4×10⁴ here. On that basis cart-pole at L = 1024 would be about 1.5 node-days, and Mackey-Glass about an hour on one node.
  - **Prerequisites:** check that OpenBLAS and LAPACKE are available (module or Spack; the site doesn't list them), build SPIRES there, and run `run_h1.sh` as a Slurm job on one full node.

**Platform rule (with pitfall 11).** Bitwise determinism holds on one machine and build, not across machines: different CPUs and BLAS kernels round the spectral-radius computation differently, so the same (config, seed) can give $W$ differing in the last bits. So:
- every run of one experiment phase (pilot, MS1 with its MX4 and OP2 runs, and so on) uses the same platform and SPIRES build;
- the run JSON records host, CPU model and library versions;
- the $W$ hash check of pitfall 11 catches a violation;
- H1 is re-run on ORCA before any ORCA results are used.

**Pilot (PL1, must, before the main sweep).** 50 seeds per task at α ∈ {0.3, 0.6, 1.0}. From it:
- the measured cost per run;
- the spread of $f_{50}$, which sets the seed count needed for a CI half-width ≤ 0.05 (metrics document). Use 400 seeds where affordable and the pilot's minimum elsewhere, and state the number;
- whether $\bar S(f)$ crosses 0.5 below f = 0.40 (otherwise extend the grid, D13).

If cart-pole is too slow, the options, in order: fewer episodes for training-time evaluation, a shorter L for cart-pole only (reported as a deviation), fewer seeds.

### 5.8 Time resolution

SPIRES runs at `dt = 1` always; for FLIF_GL with SIMPLE synapses, `dt = h` is the same model as `dt = 1` with $\tau_m/h^\alpha$, bias, input strength and spectral radius × $h^\alpha$, `T_mem` and $t_{\mathrm{ref}}$ ÷ h, and each input held 1/h steps (checked 2026-11-09 to 7×10⁻¹⁶). Do not use SPIRES's `dt < 1`: the spike reader sees only the last micro-step, the refractory clock drifts, and the buffer cap shrinks. The discretization error of the step-1 update against the continuous equation is at most 1.9% (α = 1, $\tau_m = 10$); see Appendix A of the previous version for the table.

RS1 (should) checks that the H1 verdict on Mackey-Glass does not depend on the step: 100 seeds at α ∈ {0.5, 0.8, 1.0} with h = 1/2, recalibrated; pass if the $f_{50}$ ranking of the three orders and the sign of each $\Delta(\alpha)$ are unchanged.

## 6. Test catalogue

### Phase 0: harness and SPIRES validation (all must)

- **H0 (additions are opt-in).** For each SPIRES change: same config and seed before and after; $W$, $W_{\mathrm{in}}$ and 1000 steps of spikes and $V$ bitwise identical, for FLIF_GL at α ∈ {0.3, 1.0}, with a fault and restore.
- **H1 (determinism and throughput).** Construction: two reservoirs built from the same config and seed have bitwise-identical $W$, $W_{\mathrm{in}}$ and initial $V$, for every neuron type used, both synapse backends and α ∈ {0.1, 0.5, 1.0}, at `OMP_NUM_THREADS` 1 and 4. This is what pitfall 11 (a fresh reservoir per run) rests on. Stepping: same config, seed and input twice give bitwise-identical $s$, $V$ and $I$ over 10⁴ steps, at `OMP_NUM_THREADS` 1 and 4. Record steps per second at N = 400 for L ∈ {64, 256, 1024} and for 1, 8 and 578 inputs; this feeds Section 5.7.
- **H3 (replay identity).** A replay copy with zero shift, fed the logged $I_{j,n}$ (A1), reproduces $s_{j,n}$ bitwise for every *j* and *n*. This validates the γ measurement.
- **H5 (single-neuron reference).** A standalone FLIF_GL neuron driven by $I_n = \mu + \sigma\xi_n$ matches `linearization_supplement_sim` (α = 0.5, L = 64, μ = 0.22, σ = 0.1: rate 0.0936, γ = 0.175; Appendix A). Bitwise if the generator is reused, otherwise within 3%.
- **H6 (scalar step response).** A linear neuron with constant input 1 settles at $G_{\mathrm{DC}}$ and reproduces $T_{1\%}$ of Appendix A exactly. (Done as T3 on 2026-12-01; keep as a file.)
- **T4 (linear reservoir vs numpy `eq:linfor`).** Needs A2. Random gains and offsets, i.i.d. input; max relative difference ≤ 10⁻¹⁰ over 10⁴ steps. **Passed 2026-12-15** (≤ 5.3e-15, including N = 400, L = 1024 and a faulted case; `RESULTS.md`).
- **TK1 (Mackey-Glass pipeline).** The series matches a reference integration (`scipy` DDE solver or a fine-step RK4) to 10⁻⁶; the constant prediction $\bar y$ gives NRMSE exactly 1; ridge readout on a fault-free α = 1 reservoir beats NRMSE 0.1 (sanity, not the gate).
- **TK2 (N-MNIST pipeline).** Sample and event counts match the dataset's published totals; class shares of the test subset are reported; a fault-free α = 1 reservoir beats 80% (sanity).
- **TK3 (cart-pole pipeline).** C port vs Gymnasium CartPole-v1: identical termination step and states within 10⁻¹² over 10 000 random-action steps from 20 seeds. The expert controller reaches 500 on all 100 evaluation episodes. Random policy return is reported.
- **FP1 (fault protocol).** Nested sets ($\mathcal{S}(f) \subset \mathcal{S}(f')$); the same $\pi_s$ for every α and task; faults persist across reset; failed neurons read 0; the harness's reservoir hash matches between two runs of the same (config, seed), and differs when the seed changes.
- **Kept from steps 4–6:** T5, the step 5 test, T6. Re-run all Phase 0 tests after every SPIRES change.

### Phase 1: the linear model (supports H2a and H3)

These use `FLIF_GL_LINEAR` reservoirs, where the theory is exact, so they test the formulas and the code, not the linearization.

- **LF1 (set mean shift; must).** Linear reservoir at N = 400, gains and offsets from a typical OP2 measurement, α over the grid, L ∈ {256, 1024}. Drop nested sets at f ∈ {0.05, 0.2, 0.4}. Pass: the measured survivor shift matches $\delta^*_L(\mathcal{S})$ (metrics document, superposition form) to 10⁻⁸ relative. Report how much of the α-dependence comes from $\varepsilon_L$.
- **LF6 (gain shrinkage; must).** Random and SPIRES-style matrices, N ∈ {400, 1000}, γ homogeneous and as measured in OP2. Delete random fractions f ∈ {0.1, 0.2, 0.4} and compare $\rho(W_{\mathcal{U}\mathcal{U}}\mathrm{diag}(\gamma_{\mathcal{U}}))$ with $g_0\sqrt{1 - f_{\mathrm{act}}}$, 10 seeds. Pass: within 5% at N = 1000 (metrics document, Section 4.4).
- **LF9 (rescaling restores the gain; must).** After A5, on the matrices of LF6: scaling by $c = g_0 / g(\mathcal{S})$ restores $g$ to $g_0$ to 10⁻¹⁰. A5's own tests cover the refusal to restore and the rebuild.

### Phase 2: operating point (must)

- **OP1 (calibration).** Section 5.2, per (task, α). Output: one config per combination, with the achieved activity and $g\,G_{\mathrm{DC}}$.
- **OP2 (operating point).** Section 5.6, per (task, α), on the D10 seed subset. Checks:
  - mean input $\bar I_j = \sum_k W_{jk} r_k + (W^{\mathrm{in}}\bar u)_j$ to 10⁻⁶ relative after edge terms (needs A2);
  - γ by replay at h, h/2 and 2h agree within 10% for ≥ 80% of active neurons (proposed); report the scatter.
- **OP3 (stationarity).** Mackey-Glass and cart-pole: each neuron's rate in the two halves of the measurement window agree within 3 batch-means standard errors for ≥ 90% of neurons. N-MNIST: report only.

### Phase 3: gate and pre-registration (must; target 2027-01-01)

- **GT1 (fault-free gate).** $\bar P(0)$ for every (task, α) with all seeds of the sweep, floors measured, gate thresholds applied (metrics document, Section 2.4). Orders that fail are reported and excluded from normalized metrics.
- **PR1 (pre-registration).** Compute $M(\alpha)$ per task, the predicted ranking, and fix every D-item of Section 9. Commit (the user does) with a date before MS1 starts. After this, nothing in Sections 5–6 changes without a note in `RESULTS.md`.

### Phase 4: main sweep (must; target 2027-01-31)

- **MS1 (H1 and the data for H2–H4).** Section 5.4 for every task, α and seed, Mackey-Glass first. Outputs per (task, α): $\bar S(f)$ with per-seed curves, $f_{50}$ with its bootstrap CI and censoring flags, $\Delta(\alpha)$, the paired CI of $\Delta$ (reported alongside, per the metrics document remark), and the H1 verdict per task. Log A1 currents in the runs of the D10 seed subset, for MX1.
- **TR1 (H4).** From MS1: Spearman correlation between $U(\alpha)$ and $f_{50}(\alpha)$ over gate-passing orders, bootstrap CI, scatter plot with the Pareto front.

### Phase 5: mechanisms (target 2027-02-21)

- **MX1 (H2a, mean-shift accuracy; must).** From the logged runs: $\epsilon_\delta$ per (task, α, f). Pass: ≤ 0.10 at every α (metrics document). If it fails, also rank α by the measured output-level shift $\hat M(\alpha)$ and report Kendall's τ of that ranking against $f_{50}$; this separates "the mean-shift mechanism is wrong" from "the linear prediction of it is inaccurate" (proposal risk 1).
- **MX2 (H2, ranking; must).** Kendall $\tau_b$ between $-M(\alpha)$ (pre-registered) and $f_{50}(\alpha)$, with the naive baseline and the difference, per task.
- **MX3 (gain shrinkage in the spiking reservoir; must).** $g(\mathcal{S})$ with golden γ at f ∈ {0.1, 0.2, 0.4}, against $g_0\sqrt{1 - f_{\mathrm{act}}}$; pass within 10%. Also re-measure γ on the damaged reservoir (OP2 at f > 0, 10 seeds per (task, α, f)) and report how far the operating point moves. This is the input to MX4's decomposition, so it is must, not should.
- **MX4 (H3, gain restoration; must).** For f ∈ {0.1, 0.2, 0.4}, each as its own run (pitfall 11): build a fresh reservoir from the (config, seed) of the MS1 run and check its hash against MS1's, fault $\mathcal{S}_s(f)$, scale by $c$ (A5) computed from the measured spectrum with golden γ, reset, washout, evaluate with the readout MS1 saved and the frozen calibration, destroy. $R(f)$ with bootstrap CI and the H3 verdict. Also run the proposal's literal rescaling $c = 1/\sqrt{1-f}$ and report both. Whether to iterate $c$ until the re-measured $g$ matches $g_0$: **D12**.
  - **Gain after rescaling.** On the same 10 seeds as MX3, re-measure γ on the rescaled reservoir (OP2, in its own fresh-reservoir run) and report $g\,G_{\mathrm{DC}}$ at three points: intact, faulted, and faulted and rescaled. The fraction of the gain loss that the rescale restored is $(g_{\mathrm{resc}} - g_{\mathrm{fault}})/(g_0 - g_{\mathrm{fault}})$.
  - **Two channels.** Dropout lowers the effective gain in two ways: fewer neurons ($\rho(W_{\mathcal{U}\mathcal{U}})$ shrinks by about $\sqrt{1-f}$; the rescale targets this), and the mean shift, which moves the survivors' $\bar V$ and so their γ (the rescale does not undo this: survivors' mean recurrent input recovers only to about $\sqrt{1-f}$ of its intact value). Report $\rho(W_{\mathcal{U}\mathcal{U}}\,\mathrm{diag}(\gamma^{\mathrm{golden}}_{\mathcal{U}}))$ against $\rho(W_{\mathcal{U}\mathcal{U}}\,\mathrm{diag}(\gamma^{\mathrm{faulted}}_{\mathcal{U}}))$ to separate them. If $R(f) < 0.5$ while the rescale restored most of the gain, H3 is refuted as stated. If $R(f) < 0.5$ because the γ channel kept $g$ low, report that the shrinkage is real but the 1/√(1−f) rescale does not undo it, which links H3 to H2.

### Phase 6: robustness (could; target 2027-03-07)

Mackey-Glass only, 100 seeds, all α. Each repeats GT1 and MS1 and reports whether the H1 verdict's sign is unchanged.
- **RB1 (topology).** `SPIRES_CONN_SCALE_FREE` and `SPIRES_CONN_SMALL_WORLD`. `eq:geff` is only approximate here, so MX3 is reported, not judged.
- **RB2 (edge removal).** Random edges removed at fault fractions matched by number of removed weights (needs A6).
- **RB3 (operating point).** Calibration targets $g\,G_{\mathrm{DC}}$ = 0.6 and 0.95, and the fixed-parameter configuration of option D1(a) (Section 5.2). Report whether the H1 verdict's sign survives each.
- **RS1 (time resolution).** Section 5.8.

### Hardware handoff (not a simulation test)

The Mar 14 comparison (Spearman ρ ≥ 0.8 between hardware and simulation α rankings on Mackey-Glass) needs a simulation at the hardware's N and L (**D14**). The FPGA is tentatively N = 100, L = 1024 (user, 2026-12-15). The hardware-matched sweep, the value-range report, the quantized-weight check, the fixed-point software model and the handoff to the FPGA track are planned in a separate session and are out of scope for this plan. The only link is that this plan's calibration procedure (Section 5.2) and fault protocol (Section 5.4) are the ones that sweep reuses.

## 7. Code, data and reporting

Layout (`ms_research/simulations/dropout_verification/`; location approved 2026-11-06):

```
README.md        build and run instructions
Makefile
tests/spires/    SPIRES-level tests (T5, T6, step 5, A1, A2, A5, H1, T4, alloc exist; H0 and H3 are inside them; add FP1 with the harness)
harness/         C: run protocol, A1 logging, replay, fault protocol
tasks/           mackey_glass/, nmnist/, cartpole/ (input encoding, readout training, evaluation)
analysis/        Python: S(f), f50, bootstrap, rankings, M(alpha) (numerics only)
figures/         pgfplots .tex sources and their .dat files
experiments/     one config per (task, alpha) and per robustness variant
results/         raw outputs (gitignored)
RESULTS.md       one entry per test ID
```

**Tooling.** System Python lacks numpy; use a virtual environment in the simulation folder (numpy, scipy; plus gymnasium only for TK3). `gcc`, `make`, `latexmk`, `mutool` are available.

**Data.** Per run: performance at each f, seeds, config, git commit and dirty flag of SPIRES and `ms_research`, compiler flags, wall time (JSON). Raw states only for the OP2/MX1 subset, and only as time averages. N-MNIST event data is read-only input; never copy it into `results/`.

**Figures** (pgfplots, not matplotlib; the user's preference). One script regenerates every `.dat` file with fixed seeds. Axis style as in `neuron_dropout_FOR.tex`: `width=0.92\textwidth, height=7cm`, small tick and label fonts, `axis line style={gray!60}`, `grid=major`, `grid style={gray!15}`, `compat=1.18`; legend `font=\small, draw=none, fill=white, fill opacity=0.85, text opacity=1`; colors `blue!75!black` (measured), `gray` (comparison), `red!75!black` dashed (theory). Working figures are standalone `.tex` files in `figures/`; figures for the user's documents are proposed, never inserted. Keep plots to a few thousand points. Render with `mutool draw -r 80` and look before reporting.

The proposal's result figures and tables, and the tests that produce them:

| Figure or table (proposal) | From |
|---|---|
| $S(f)$ curves for each α, one panel per task | MS1 |
| $f_{50}$ vs α with 95% CIs, one panel per task | MS1 |
| Kendall's τ, linear-model vs naive ranking, per task | MX2 |
| Fraction of lost skill recovered by rescaling, per α and f | MX4 |
| Spearman's correlation between $P(0)$ and $f_{50}$, per task | TR1 |

**`RESULTS.md`.** One entry per test ID: date, configuration IDs, outcome (pass, fail, inconclusive, characterization), key numbers, links, and any discrepancy with the theory or the metrics document.

## 8. Known issues that affect interpretation

1. **The gain depends on frequency** (theory Section 1.2). γ is the DC gain; the mean shift is a DC quantity, so H2 is the hypothesis least affected. N-MNIST's short samples are mostly not DC (Section 5.6).
2. **`eq:geff` assumes fixed gains and uniform random connectivity.** MX3 measures both effects; RB1 leaves the second.
3. **Active neurons with $\bar V$ below threshold** (fluctuation-driven firing) are not covered by theory Section 6.1. They still have γ > 0 and enter $M(\alpha)$ normally.
4. **The α normalization** (bias or input scaling) sets each order's distance to threshold and to instability. D1 (decided: matched operating point) controls both, so H1's verdict is about the memory kernel at a fixed operating point. RB3 reports how much it depends on that choice.
5. **Small α.** At α = 0.1, $\tau_m^{1/\alpha} = 10^{10}$ steps, so the neuron's own relaxation is governed entirely by the truncation leak $\varepsilon_L$ (Section 5.1). Results at α ≤ 0.2 depend on L more than on α; say so when reporting them.
6. **The proposal's evaluation table, row 2,** describes Kendall's τ "between measured mean shift and approximated mean shift". The hypothesis, the Heilmeier experiment E2 and the metrics document compare the predicted ranking with the measured $f_{50}$ ranking. This plan follows the latter (MX2) and tests prediction accuracy separately (MX1, H2a).

## 9. Decisions needed before PR1

From this plan:

Decided:

| ID | Decision | Outcome |
|---|---|---|
| D1 | Calibration across α | (b) matched operating point (user, 2026-12-15); Section 5.2 |

Still open within D1:

| ID | Decision | Proposed |
|---|---|---|
| D1a | $g\,G_{\mathrm{DC}}$ target | 0.8 (RB3 adds 0.6 and 0.95) |
| D1b | Calibrate per task or once for all tasks | per task (the operating point depends on the input statistics; N-MNIST's bursty input would sit far off a shared target) |
| D1c | How to run the option (a) variant in RB3 | at this plan's baseline (dt = 1, L, $\tau_m$), with `spectral_radius` 0.9 and $b$ chosen per α for activity only; the summer bias fit does not transfer |

Open:

| ID | Decision | Proposed |
|---|---|---|
| D2 | History length L | 1024 (cart-pole may need less; Section 5.7) |
| D3 | N | 400 |
| D7 | Cart-pole dynamics | C port validated against Gymnasium |
| D9 | Cart-pole readout training | behavior cloning of an LQR expert, 3 DAgger rounds |
| D10 | Seeds for OP2, $M(\alpha)$ and MX1 | 50 |
| D13 | Fault grid if $\bar S$ stays below 0.5 at f = 0.40 | extend to 0.60 for that task, before PR1 |
| D15 | How to make cart-pole affordable (Section 5.7: ≈ 260 h at L = 1024 on the laptop) | run the sweeps on ORCA if H1 there confirms the scaling; otherwise fewer seeds from the pilot plus cheaper DAgger; shorter L only as a last resort |
| D14 | Simulation size for the hardware comparison | tentatively N = 100, L = 1024 (user, 2026-12-15); handled in a separate session |

From the metrics document (`\decide{}` items, with this plan's proposals):

| ID | Decision | Proposed |
|---|---|---|
| D4 | Mackey-Glass horizon, sampling, lengths | Section 5.3 |
| D5 | N-MNIST binning and downsampling | 5 ms bins, 2 × 2 pooling |
| D6 | N-MNIST readout aggregation | spike counts in 4 windows |
| D8 | Cart-pole encoding | 8 rectified inputs, 5 steps per action |
| D11 | Readout state | post-reset $V$ for Mackey-Glass and cart-pole; spike counts for N-MNIST |
| D12 | One-shot or iterated rescaling factor | one-shot (golden γ), with the re-measured $g$ reported |
| — | When the fault occurs | before the run (Section 5.4) |
| — | Gate thresholds for Mackey-Glass and N-MNIST | NRMSE ≤ 0.1; accuracy ≥ 0.90 — check against TK1/TK2 sanity numbers first |
| — | Non-overlap or paired CI as the H1 rule | keep non-overlap (pre-stated); report the paired CI |
| — | $f_{\mathrm{ref}}$ for $M(\alpha)$ | average over the grid, weighted equally |
| — | $R(f)$ cutoff | 0.1 |

Also still open from before: who writes the theory's extension to sets of faults (the superposition form is already in the metrics document) and whether the theory document adopts $g\,G_{\mathrm{DC}}$ for its regimes.

## 10. Order of work

1. **SPIRES:** A1, A2, A5 (the user writes; agent specifies and tests), then H0, H1 (with throughput), H3, T4, LF9.
2. **In parallel:** TK1–TK3 and FP1 in the harness; H5, H6 as files; LF1, LF6.
3. Decide D1a–D1c and D2–D14 (Section 9; D1 itself is decided).
4. OP1 → OP2 → OP3 per (task, α), Mackey-Glass first.
5. PL1 pilot; set seed counts and the fault grid.
6. GT1 and PR1 (pre-registration). Target 2027-01-01.
7. MS1 (Mackey-Glass, then cart-pole, then N-MNIST) and TR1. Target 2027-01-31; hand the Mackey-Glass α extremes to the FPGA track.
8. MX1–MX4 and the derivation audit. Target 2027-02-21.
9. Phase 6 and Appendix C, if time allows.

## Appendix A. Reference numbers

**Single neuron** (`linearization_supplement_sim`; α = 0.5, L = 64, $\tau_m = 10$, $V_{\mathrm{th}} = 1$, $V_{\mathrm{reset}} = V_{\mathrm{rest}} = b = 0$, no refractory period, input $\mu + \sigma\xi_n$ with σ = 0.1):

| Quantity | Value |
|---|---|
| $\varepsilon_L$ | 0.0704 |
| $G_{\mathrm{DC}}$ | 5.869 |
| rheobase $V_{\mathrm{th}}/G_{\mathrm{DC}}$ | 0.1704 |
| rate at μ = 0.22 | 0.0936 |
| $f'$ at μ = 0.22 (h = 0.02) | 1.027 |
| γ | 0.175 |
| step-by-step regression slope | 0.84 |
| 1000-step windowed regression slope | 0.1765 |
| γ at α = 1, μ = 0.12 | about 0.098 |

**Scalar step response** (H6): $x_n = (-x_{n-1}/\tau_m + 1) - \sum_{k=1}^{L}c_k x_{n-k}$, zero history; $T_{1\%}$ is the smallest m after which $\lvert x - x_\infty\rvert \le 0.01\lvert x_\infty\rvert$ holds for good.

| $\tau_m$ | L | α | $\varepsilon_L$ | $G_{\mathrm{DC}}$ | $T_{1\%}$ |
|---|---|---|---|---|---|
| 10 | 64 | 0.3 | 0.2209 | 3.117 | 131 |
| 10 | 64 | 0.5 | 0.0704 | 5.869 | 159 |
| 10 | 64 | 0.7 | 0.0182 | 8.463 | 133 |
| 10 | 64 | 1.0 | 0 | 10.000 | 44 |
| 10 | 1024 | 0.5 | 0.0176 | 8.501 | 1268 |
| 100 | 64 | 0.9 | 0.0025 | 80.079 | 538 |

## Appendix B. Formulas

- **GL coefficients:** $c_0 = 1$, $c_k = c_{k-1}(1 - (\alpha+1)/k)$; $\varepsilon_L = \sum_{k=0}^L c_k$; $G_{\mathrm{DC}} = (1/\tau_m + \varepsilon_L/\Delta t^\alpha)^{-1}$.
- **Linear FOR** (`eq:linfor`): $x_n = \Delta t^\alpha(A x_{n-1} + B u_n + \beta) - \sum_{k=1}^L c_k x_{n-k}$, with $A = -\mathrm{Id}/\tau_m + W\mathrm{diag}(\gamma)$ and $\beta = (V_{\mathrm{rest}}/\tau_m + b)\mathbf 1 + W(r - \mathrm{diag}(\gamma)\bar V)$. In SPIRES: `FLIF_GL_LINEAR` with gain = γ, offset = $r - \gamma\bar V$.
- **Mean shift for a dropped set** (metrics document): $\delta^*_L(\mathcal{S}) = (A_{\mathcal{U}\mathcal{U}} - \varepsilon_L/\Delta t^\alpha\,\mathrm{Id})^{-1} W_{\mathcal{U}\mathcal{S}}\, r_{\mathcal{S}}$.
- **Mean free potential** (exact for time averages): $\bar V_j = G_{\mathrm{DC}}(V_{\mathrm{rest}}/\tau_m + \bar I_j + b)$, so a shift in mean input maps to a shift in mean free potential by $G_{\mathrm{DC}}$.
- **Effective gain:** $g = \rho(W\mathrm{diag}(\gamma))$; after deletion $\approx g_0\sqrt{1 - f_{\mathrm{act}}}$ (`eq:geff`).
- **Fault recursion for one neuron** (verified by T6): $\delta_n = \Delta t^\alpha(A'\delta_{n-1} - q_j\varphi_{n-1}) - \sum_{k=1}^{L}c_k\delta_{n-k}$.

## Appendix C. Tests from the previous version not tied to a hypothesis

These verify theory claims that H1–H4 do not use. Each is **could**: run one only to move a claim from "conjecture" to "numerically verified" in the derivation audit. Full specifications are in the previous version (commit `97c3850`, Section 6).

| ID | Claim | Note |
|---|---|---|
| LF2, SF3 | P1: permanent fault relaxes as $t^{-\alpha}$ | No recovery transient under the fault-before-run protocol |
| LF3, SF5 | P2: transient fault decays as $t^{-1-\alpha}$ | Transient faults are out of scope |
| LF4, SF4 | P3: recovery-time cap `eq:Tcap` | Same reason as P1 |
| LF5, IV1 | P5: one unit of memory capacity lost per neuron | Derived for a retrained readout |
| IV2 | P6: vulnerability scores rank damage | Could reuse MS1's nested sets |
| LF7, LF8 | Bauer–Fike; discrete-time stability region | |
| OP4–OP6 | Fluctuation-driven firing; linear FOR vs $V^f$; gain vs frequency | |
| SF1, SF6–SF8, IV3 | Dose-response; divergence; channels; deafened neuron; output-error power | The channel split is computable from MS1 data |
| SP1–SP3, CD2 | Threshold crossings, cascades, MC under cumulative dropout | |
| H2, H4, H7, H8 | Lockstep identity; reset identity; fork; fault variants | H2 is covered by T6; H7/H8 need the dropped A3/A4 |
| IV4, CD3 | Information transfer, AIS | Blocked (estimator unknown) |

Renamed or absorbed: SF2 → MX1 (generalized to sets), CD1 → MX3, LF1 generalized to sets, old OP1 regimes R1–R3 → one matched operating point plus RB3.
