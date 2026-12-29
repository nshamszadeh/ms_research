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
- History length: **decision D2, decided by the user on 2026-12-22: L = 1024** (`T_mem = 1025`). It matches the FPGA design's history buffer (Lmax = 1024, `fpga_design_log/resource_budget.pdf`) and the tentative hardware size (D14), so the hardware-matched simulation differs from this study in N only. The truncation leak $\varepsilon_L$ and DC gain $G_{\mathrm{DC}} = (1/\tau_m + \varepsilon_L)^{-1}$ vary strongly with α at any practical L:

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

Changing α changes three things at once: the DC gain $G_{\mathrm{DC}}$ (Section 5.1), the effective recurrent gain $g$ (through each neuron's γ), and the memory kernel. Only the last is the object of study. Option (b) holds the first two fixed, so H1 asks: *at the same activity and the same distance to instability, is a fractional memory kernel less fault-tolerant?* It also makes H2 a sharp test. With $g_0 G_{\mathrm{DC}}$ matched, the truncation leak $\varepsilon_L$ cancels exactly from the predicted state-level shift $\delta^*_L(\mathcal{S})$. In LF1, a linear reservoir given the same operating point at every α had the same $\delta^*$ at every α and at both L, to 7 printed digits (`RESULTS.md`, LF1). So differences in $M(\alpha)$ come from the measured operating point, meaning the rates and the spread of γ, which calibration does not equalize, and from the readout. They do not come from $\varepsilon_L$ directly.

**Target: method D, matching the α = 1 task optimum. Decided by the user on 2026-12-22; this settles DEBT TD20 and D1a.** Per task:
- **Reference.** At α = 1, `bias`, `input_strength` and `spectral_radius` are set to the values with the lowest fault-free validation error on the task.
- **Matching.** At every other α, the same three knobs are set so that three statistics match the reference within the reference's own seed-to-seed spread:
  - the mean firing rate $\bar r$;
  - the silent fraction $s$;
  - the loop gain $G = g_0 G_{\mathrm{DC}}$.

The reference's $G$ is the common gain target, replacing the proposed 0.8. The full definition is under "Method D", the step-by-step implementation under "Implementing method D", and the candidates that were considered (A–C) under "How the operating point was chosen".

The regime is defined by $g\,G_{\mathrm{DC}}$ rather than $g\tau_m$ (pitfall 2); at α = 1 they coincide. This settles the open question from the theory review for this plan; the theory document's own wording is the user's call.

#### Terms used in this section

Test IDs: **OP1** is this calibration. **OP2** is the operating-point measurement of Section 5.6 (rates, γ, $\bar V$, $g_0$). **OP3** is the stationarity check of Section 6, Phase 2.

| Term | Meaning here |
|---|---|
| Rate $r_j$ | Neuron *j*'s spikes per step, over the measurement window after the washout (10 000 steps in the probes, so the smallest nonzero rate is 0.0001). With $\tau_m$ = 10 steps, 0.02–0.15 spikes per step is 0.2–1.5 spikes per membrane time constant |
| Silent / active | Silent: no spike in the window. Active: at least one spike |
| Silent by default | Silent with the recurrence switched off (`spectral_radius` = 0), with the same input and bias. A neuron that fires without recurrence but is silenced by it is silent but *not* silent by default |
| $G_{\mathrm{DC}}$ | The neuron's DC gain: its steady free potential per unit constant input, $(1/\tau_m + \varepsilon_L)^{-1}$ (Section 5.1) |
| $\bar V_j$ | Mean free potential, $G_{\mathrm{DC}}(V_{\mathrm{rest}}/\tau_m + \bar I_j + b)$ (Section 5.6). It is in threshold units, because $V_{\mathrm{th}} = 1$ |
| Mean-driven / fluctuation-driven | Mean-driven: an active neuron with $\bar V_j \ge V_{\mathrm{th}}$, which would fire even with a constant input. Fluctuation-driven: an active neuron with $\bar V_j < V_{\mathrm{th}}$, which fires only when the input fluctuates above its mean. Because $\bar V_j$ already includes $G_{\mathrm{DC}}(\alpha)$, the test means the same thing at every order |
| γ, flag | $\gamma_j$ is the neuron's linear-response gain: the slope of its rate against its input, divided by $G_{\mathrm{DC}}$ (Section 5.6). It is estimated at three step sizes (h/2, h, 2h). Flag 0 means the three agree within 10%; flag 1 means they disagree; flag 2 means a zero slope (DEBT TD9) |
| $g_0\,G_{\mathrm{DC}}$ | The loop gain: the effective recurrent gain $g_0 = \rho(W\,\mathrm{diag}(\gamma))$ times $G_{\mathrm{DC}}$. At 1 the linearized reservoir becomes unstable, so it measures the distance to instability (pitfall 2) |
| ISI, CV, LV | ISI: interspike interval, the time between consecutive spikes of one neuron. CV: coefficient of variation of the ISIs, their standard deviation divided by their mean; 1 for a Poisson process, 0 for perfectly regular firing. LV: local variation (Shinomoto et al. 2003), which compares each ISI only with the next one. It is also 1 for a Poisson process, but a slow drift in the rate barely changes it, whereas the drift inflates the CV |
| Pairwise correlation | The Pearson correlation of two neurons' spike counts in bins of 1, 2, 5 or 10 steps, averaged over pairs (Kumar et al. 2008, §2.6) |
| Residual correlation | The same correlation, but of each neuron's deviation from its own input-driven, time-varying mean activity (Renart et al. 2010). It removes the part of the correlation that comes from all neurons receiving the same input signal |
| AI state | Asynchronous irregular state (Brunel 2000): constant population activity (stationary), neurons firing irregularly (CV near 1) and nearly independently (low correlation) |
| IQR | Interquartile range: the 75th percentile minus the 25th percentile |
| Lognormal | A distribution whose logarithm is normal. For ln(rate) normal with variance σ², the IQR of ln(rate) is 2 × 0.6745 × σ |
| Stationary | Passes OP3: each neuron's rate in the two halves of the window agrees within 3 batch-means standard errors, for ≥ 90% of neurons |
| NRMSE | Normalized root-mean-square error of the Mackey-Glass prediction: the RMS error divided by the target's standard deviation. 1 for always predicting the mean (metrics document; TK1) |
| Validation error | The NRMSE on the last 20% of the training window, with the readout fitted on the first 80%. `mg_run` with `lambda = auto` reports it for each λ of its grid (`readout.validation`). It never uses the test segment, which gives $P(0)$ |
| Calibration seeds | Seeds used only for calibration, not for the sweeps. Proposed 10001–10010 (DEBT TD21(b)); the search seed is 10001 |
| Reference | The α = 1 configuration chosen in Stage 1 of the implementation, and its measured statistics on the calibration seeds |
| Mean rate $\bar r$, silent fraction $s$ | Over all N neurons, silent ones included, in the training window: `activity_train.mean_rate` and `activity_train.frac_silent` in the `mg_run` JSON |
| Criticality, edge of chaos | The boundary between dynamics in which activity dies out (subcritical, stable) and dynamics in which it grows or becomes chaotic. In a spiking network the distance to it can be measured by the branching ratio *m*, the average number of spikes that one spike causes in the next time bin (Cramer et al. 2020, Eq. 17); *m* = 1 is critical |

#### How the operating point was chosen (DEBT TD20; decided 2026-12-22)

This subsection records the candidates and the evidence, for the thesis's justification. The decision is method D.

**Why the original rule was replaced.** The probes of 2026-12-18 (`RESULTS.md`, "OP1 feasibility probe" and the α = 0.3 follow-up) found that the original rule caps the loop gain well below 0.8. With the rule met, the highest $g_0 G_{\mathrm{DC}}$ was 0.530, 0.550 and 0.571 at α = 1 (seeds 1–3, at `spectral_radius` 1.0, `input_strength` 1.0, `bias` 0.08), and 0.442, 0.444 and 0.447 at α = 0.3. Raising `spectral_radius` spreads the rates both ways: at 0.79, 16% of neurons are silent and 32% fire above 0.15. The user then asked for an activity rule "we can justify by previous work and literature, i.e. citation, rather than an arbitrary choice" (2026-12-18), and asked how silent neurons should count.

**What the literature gives.** Read in full (DEBT TD20 has the quotes and pages): Brunel 2000, Kumar et al. 2008, Renart et al. 2010, Rajan et al. 2010, Roxin et al. 2011, Teka et al. 2014, Maass et al. 2002, Maass & Markram 2004, Maass et al. 2007, Cucchi et al. 2022, Freddi et al. 2025, Wang & Wang 2026 and Cramer et al. 2020. **None gives a firing-rate band, a fraction of neurons that must be active, or a numeric CV or correlation cutoff for a spiking reservoir.** They do support these parts of a rule:

| Part | What the source says | Source |
|---|---|---|
| Stationarity | The AI state has "stationary global activity but strongly irregular individual firing at low rates" | Brunel 2000, p. 184 |
| Irregularity | "In the whole low-activity region, the CV is close to or higher than one" | Brunel 2000, p. 188; Kumar et al. 2008, §2.6 (CV², with 1 for Poisson) |
| Asynchrony under a time-varying input | Asynchrony holds "if r is computed with respect to the time-varying instantaneous average activity of each cell" | Renart et al. 2010, ms p. 3 |
| Rate distribution | "a broad, skewed distribution of firing rates is a generic, and robust, feature of spiking networks operating in the fluctuation-driven regimen"; reference variance of ln(rate) 1.04, from Hromádka et al. 2008 | Roxin et al. 2011, pp. 16217, 16221 |
| Silent neurons counted apart | About 10% of the neurons recorded by O'Connor et al. 2010 are silent; Roxin's fit leaves them out as "a delta function component at zero rate" | Roxin et al. 2011, p. 16224 |
| Subthreshold mean drive | Reservoir neurons whose background current is below threshold, so they fire only when driven | Maass et al. 2002, p. 2557; Maass et al. 2007, Methods (PDF p. 16); Cramer et al. 2020, Methods p. 8 ("silent in the absence of input") |
| Fractional order changes the firing statistics | At small α the threshold for spiking rises, the ISIs vary from intrinsic adaptation, and spike reliability rises | Teka et al. 2014, pp. 3, 7, 10 |
| Criticality is not a target in itself | The edge of chaos "is not generally correct—it depends on the task"; the AI state is on the subcritical side; "For every single task complexity, a different distance to criticality is optimal" | Cucchi et al. 2022, PDF p. 22; Cramer et al. 2020, pp. 3–4 |

The theory document shares the network-level part of this regime but not the neuron-level part. Its closed forms "assume small perturbations around a stationary asynchronous state" (`neuron_dropout_FOR.tex`, Limitations): a condition on the network, which the AI-state sources (Brunel 2000; Renart et al. 2010) also describe. For single neurons it assumes the opposite of the fluctuation-driven sources: "For an active neuron, the mean free potential $\bar V_i$ lies above $V_{\mathrm{th}}$" (Threshold crossings), and its linearization rests on the noise-averaged f–I curve, which is "nearly straight above the rheobase" while "below the rheobase the rate tails off toward zero and the tangent fails" (Linearization, figure caption). Read with Threshold crossings, which measures a near-silent neuron's distance "from $\bar I_i$ to the rheobase", its failure "for neurons near threshold" (Limitations) concerns neurons whose mean input lies near the rheobase. So the rate-distribution and subthreshold-drive sources (Roxin et al. 2011; Maass et al. 2002; Cramer et al. 2020) describe the regime the theory handles worst (§8 item 3), not the one it assumes. Corrected 2026-12-29; until then this sentence said the theory "assumes the same regime".

**Two measured facts behind the rate edges** (all 13 200 neurons of the 33 saved OP2 runs pooled; `RESULTS.md`, "Candidate activity rules scored on the probe points"):
- **Lower edge, 0.02 spikes per step: below it γ can't be measured reliably.** The three step sizes agree (flag 0) for 55% of neurons at 0.01–0.02, 76% at 0.02–0.05 and ≥ 94% above 0.05. A neuron whose γ is unreliable makes $g_0$, and so the matching target, unreliable.
- **Upper edge, about 0.10 spikes per step: above it neurons are mean-driven (measured; no longer a reason for an edge, 2026-12-29).** Pooled over neurons by their own rate, the share with $\bar V_j \ge V_{\mathrm{th}}$ is 3% at 0.02–0.05, 69% at 0.05–0.10 and 99% at 0.10–0.15. Mean-driven neurons are outside the fluctuation-driven regime that the rate-distribution and AI-state sources describe (Roxin et al. 2011, p. 16222: high-rate neurons "sample the f–I curve outside of the fluctuation-driven regimen"), which made about 0.10 the upper edge. But mean-driven firing is the regime the theory assumes (above), so it is not a reason to exclude high rates, and no other measured or cited upper edge is known. The share is per neuron: a configuration's mean-driven fraction depends on how its rates are spread. Mackey-Glass's Stage 1 best trial, at 0.30–0.33 spikes per step, has 0.49–0.52 of all neurons mean-driven (`RESULTS.md`, "TD22, Mackey-Glass's side").

**How silent neurons count.** Every candidate below counts all silent neurons, the strict choice. Recurrence makes most of them (DEBT TD20): at α = 1, seed 1, `input_strength` 0.6, there are 2 silent neurons at `spectral_radius` 0.5, 17 at 1.0 and 58 at 1.5, and each set contains the previous one. So leaving silent neurons out of the denominator would let a higher gain pass simply by silencing neurons. The citable alternative is to exclude only neurons that are **silent by default**: the sources above build reservoirs whose neurons don't fire without drive, and Roxin counts silent cells separately rather than ignoring them. That needs `spectral_radius` = 0 runs, which have not been made.

**Candidates.** A–C describe an acceptable region and were not chosen. D, chosen, picks one reference point. Each is judged per seed: a point passes only if every part holds on that seed.

**A. The original band, with its edges re-justified.**
- Rule: ≥ 70% of all N neurons (silent ones included) have $0.02 \le r_j \le 0.15$.
- Basis: the lower edge from γ measurability and the theory's near-threshold limit; the upper edge from the onset of mean-driven firing, which would argue for 0.10 rather than 0.15 (not scored at 0.10). Since 2026-12-29 the upper edge has no basis: mean-driven firing is the regime the theory assumes (see "What the literature gives").
- Weakness: **the 70% has no basis**, in the literature or in the measurements.

**B. Rate distribution (Roxin et al. 2011).**
- Rule: (1) silent ≤ 10% of all N neurons; (2) the IQR of ln($r_j$) over the active neurons ≤ 1.376; (3) stationary (OP3).
- Basis:
  - (1) The share of silent cells in O'Connor et al. 2010, which Roxin treats as a separate component (p. 16224).
  - (2) A broad, skewed rate distribution marks the fluctuation-driven regime (p. 16217). The cutoff 1.376 = 2 × 0.6745 × √1.04 is the IQR of a lognormal with Roxin's reference variance of ln(rate), 1.04 (p. 16221). The IQR is used instead of the variance because neurons firing once or twice in the window give very negative log rates and would dominate a variance.
  - (3) Brunel 2000, p. 184, and the theory's "stationary asynchronous state".
- Weakness: both numbers are statistics of cortex, not derived for a reservoir. The log rates here are skewed the other way from Roxin's (a long tail of near-silent neurons; skewness −1.5 to −4.1), so the lognormal is a reference scale, not a fit.

**C. Measurement-based.**
- Rule: (1) $g_0 G_{\mathrm{DC}}$ changes by ≤ 5% across the ways of handling uncertain γ estimates; (2) silent ≤ 10%; (3) stationary (OP3).
- The "ways" in (1) are the five values that OP2 already stores (`td9_variants`):
  - the default γ;
  - the median of the three step sizes;
  - the 2h slope alone;
  - flagged neurons' γ set to 0;
  - silent neurons' γ set to 0.
- The spread is (maximum − minimum) / default.
- Basis: §5.2 matches $g_0 G_{\mathrm{DC}}$ across α within 5%. If an arbitrary estimation choice moves the gain by more than that, the point can't be matched meaningfully. Parts (2) and (3) as in B.
- Weakness: it depends on how TD9 (the γ acceptance rule) is settled, and it is noisy near its cutoff: the same point gave 1.5%, 6.0% and 4.1% on seeds 1–3.

**D. Match the α = 1 task optimum (proposed by the user and chosen, 2026-12-22).** Choose the α = 1 reference by fault-free validation error. Then match every order to the reference's mean rate, silent fraction and loop gain, within the reference's own seed spread. Defined in full under "Method D" below.

**Parts not yet measurable (could be added to any candidate).**
- **Irregularity by LV**, per neuron. The CV can't be used as is. The shared, slowly varying input inflates it, and so does the intrinsic adaptation of low orders (Teka et al. 2014, p. 3). At α = 1 the mean CV is 0.47–0.89 at `input_strength` ≤ 1.0, below Brunel's "close to or higher than one". So a CV cutoff from Brunel would reject most points that meet A. Needs a change to `harness/regime.c`, with known-answer tests.
- **Asynchrony by residual correlation** (Renart et al. 2010). The raw correlation mostly reflects the shared input. At 10-step bins it is 0.21–0.25 at α = 0.3, against 0.006–0.20 at α = 1, as expected if reliability rises as α falls (Teka et al. 2014, p. 7). Needs repeated presentations of the same input from different initial states: a code change and new runs.
- **Silent by default**, as above.
- **Distance to criticality by the branching ratio** (Cramer et al. 2020, Eq. 17). This would be a cross-check of $g_0 G_{\mathrm{DC}}$, not a rule part. The shared input enters the fit and would need care.

**Scores on the saved probe points** (no new runs; `analysis/score_activity_rules.py`; highest $g_0 G_{\mathrm{DC}}$ that meets the rule; every miss is listed in `RESULTS.md`):

| Rule | α = 1, seed 1 | seed 2 | seed 3 | α = 0.3, seeds 1 / 2 / 3 |
|---|---|---|---|---|
| A | 0.530 | 0.554 | 0.571 | 0.442 / 0.444 / 0.447 |
| B | 0.530 | 0.554 | 0.571 | 0.442 / 0.444 / 0.447 |
| C | 0.588 (point not run on seeds 2–3) | 0.550 | 0.571 | 0.442 / 0.444 / 0.447 |

- At α = 1, B accepts nearly the same points as A (one more), but every number in it has a source.
- **The α = 0.3 limit is the same under A, B and C for a data reason.** OP2 exists at α = 0.3 only for the six points that met A. α = 0.3 activity runs at higher `spectral_radius` have ≤ 10% silent neurons, so B or C might accept them at a higher gain. That is untested.
- Both high-gain points (0.754 and 0.789, α = 1) fail every rule on two parts each, so no candidate reaches the proposed 0.8.
- D can't be scored from the saved data, because its reference point has not been found.

**Comparison.**

| | A: band | B: rate distribution | C: measurement | D: α = 1 task optimum |
|---|---|---|---|---|
| What it fixes | An acceptable region | An acceptable region | An acceptable region | One reference point, which also sets the D1a target |
| Basis of its numbers | Edges measured and cited; **70% none** | All cited (cortical data, via Roxin) | The plan's own 5% matching tolerance | Reference from task performance; tolerance from the reference's seed spread |
| Settles D1a | No | No | No | Yes |
| Ties to the theory's regime | Lower edge (γ measurability); the upper edge excludes the mean-driven neurons the theory assumes | The fluctuation-driven regime, which the theory handles worst (§8 item 3) | Gain measurability | None set in advance; at Mackey-Glass's Stage 1 best, about half the neurons are mean-driven |
| Fair across α | Same rule at every α | Same rule at every α | Same rule at every α | Favors α = 1, which alone is at its optimum |
| Ready to use | Yes; scored | Yes; scored | Yes; scored, but noisy and depends on TD9 | No: needs D4, TD5, TD6, a wider search and a feasibility check |
| Extra cost | None | None | None | About 45 CPU-minutes per seed at α = 1, plus matching runs; cart-pole much more |

**Why D (user's decision, 2026-12-22; ranking D, B, C, A).**
- D is the only candidate that also sets the gain target (D1a), and its target comes from the task, as Cramer et al. 2020 and Cucchi et al. 2022 argue it should.
- Its tolerance is measured, not chosen.
- It matches activity to a reference condition, as Maass et al. 2002 did.
- B's numbers are cortical, and B leaves D1a open. C has no regime content and is noisy. A's 70% has no basis.
- B and C stay in use as *reported* measures (below), and B is part of fallback F3b.

#### Method D

**Definition.** Per task:
1. **Reference (α = 1).** The `bias`, `input_strength` and `spectral_radius` with the lowest fault-free **validation** error, pooled over the search seeds (Stage 1 below). The test segment is never used for this choice, because it gives $P(0)$, which H1 and H4 use.
2. **Matched statistics.** For each calibration seed, from the training window:

   | Statistic | Why this one |
   |---|---|
   | Mean rate $\bar r$ over all N neurons | Maass et al. 2002 matched "the average liquid activity" between the conditions compared (p. 2545). Mastin et al. 2026 state that α changes excitability, so comparisons across α need bias or input normalization (pp. 2–3) |
   | Silent fraction $s$ over all N neurons | Equal mean rates don't give equal distributions. Among the best α = 0.3 probe points, those with mean rates of 0.14–0.20 have 11–26% silent neurons, against 5–8% at α = 1. Roxin et al. 2011 count silent cells as a separate component of the rate distribution (p. 16224) |
   | Loop gain $G = g_0 G_{\mathrm{DC}}$ | The distance to instability, which D1 holds fixed (pitfall 2). Computed with the TD9 γ rule in force; all variants are stored (fallback F4) |

   Three knobs can meet at most three targets, so no further statistic is matched.
3. **Tolerance.** For each statistic *k*, the band is $\mu_k \pm h_k$:
   - $\mu_k$ and $\sigma_k$ are the mean and standard deviation of statistic *k* over the reference's 10 calibration seeds.
   - $h_k = 3\sigma_k$, but no narrower than a floor:
     - for G, 5% of $\mu_G$, the matching tolerance D1 already uses;
     - for $\bar r$, 2% of $\mu_{\bar r}$;
     - for *s*, 0.005, i.e. 2 of 400 neurons.
   - **Why 3σ:** the check is judged per seed, over 3 statistics × 10 seeds = 30 values. At 2σ even the reference's own seeds would all pass only about 25% of the time (0.954³⁰). At 3σ they would about 92% of the time (0.997³⁰). The floors only matter if a spread is tiny. The 3σ and the floors are **proposed**: confirm them with the user before they are reported as pass criteria (§0).
   - **Mean-level condition (a switch).** The per-seed bands do not stop an order's 10-seed mean from sitting well off $\mu_k$: at α = 1 the loop-gain band may be about ±11% (saved probes, 3 seeds). With the switch on, an order must also have each statistic's 10-seed mean within that statistic's floor of $\mu_k$ (5% of $\mu_G$, 2% of $\mu_{\bar r}$, 0.005 for *s*), and Stage 3 aims at that too. Both verdicts, with and without the condition, are reported for every order, and the setting used is recorded in each configuration's header. Which verdict is the pass criterion: **open**, to be fixed before Stage 3 is judged (decision D1d).
4. **Stationarity required:** the reference and every matched order pass OP3 (Brunel 2000, p. 184; the theory's "stationary asynchronous state").
5. **Reported, not required, for the reference and every matched order:**
   - B's measures: silent fraction and IQR of ln(rate);
   - C's gain spread;
   - the mean-driven fraction (neurons with $\bar V_j \ge V_{\mathrm{th}}$);
   - the regime block (CV and pairwise correlation);
   - OP2's acceptance (TD9);
   - validation NRMSE and test NRMSE, which is $P(0)$.

   These show which regime each configuration is in, and so how far H2 and H3's linear predictions can be trusted.

**Justification, with the risks it carries.**
- **The target comes from the task, not from a principle.** "For every single task complexity, a different distance to criticality is optimal" (Cramer et al. 2020, p. 4). The edge of chaos "is not generally correct—it depends on the task" (Cucchi et al. 2022, PDF p. 22).
- **Matching a reference has precedent:** Maass et al. 2002 rescaled one condition "so that the average liquid activity is approximately the same" as the other (p. 2545). Published fractional sweeps either tune each order separately (Olivares & Santamaria 2026 evolve the bias and weights per α, with ranges "chosen to improve EA success", p. 3) or don't report the normalization (Mastin et al. 2026). D is stated and repeatable.
- **It avoids option (c)'s problem.** Only α = 1 is tuned for performance, and every order shares the reference's G. So per-order tuning toward instability can't manufacture H4's anti-correlation.
- **Risk: fractional orders sit at a point matched to α = 1, not their own optimum.** Their $P(0)$ may be lower, which affects the gate and how H1 is read. H1 asks about the integer-order reservoir as it would normally be tuned. Stage 5 (OP1c) measures how large the effect is.
- **Risk: the reference may be strongly driven, at a high rate.** Mackey-Glass's Stage 1 best trial (not yet the reference; Stage 1 stopped at F1) fires at 0.30–0.33 spikes per step, with 0.49–0.52 of all neurons mean-driven (`RESULTS.md`, "TD22, Mackey-Glass's side"). Mean-driven firing is the regime the theory's linearization assumes (`neuron_dropout_FOR.tex`, Threshold crossings), so it is not in itself a conflict. The risks are these:
  - (i) γ is a zero-frequency gain and understates the response to fast fluctuations (Linearization), which strong, fast input stresses; H2a measures the consequence.
  - (ii) G is harder to pin down: at that trial its spread across the γ-handling choices is 4.3–7.4%, against the 5% matching tolerance (DEBT TD9).
  - (iii) Neurons near the rheobase, where the theory fails, are shown by the reported mean-driven and silent fractions.

  Gate G2 lets the user decide (F6).

**Evidence before Stage 1** (saved probes, fault-free test NRMSE at horizon 6, λ = 0.01; seed 1; not usable as the reference, because selection must use validation error):
- The best of 158 α = 1 points has NRMSE 0.214, at `spectral_radius` 1.5, `input_strength` 2.5, `bias` 0.11. Both of the first two are the largest values tried, so the optimum lies outside that grid.
- At that point: mean rate 0.157, 5.8% silent. G was not measured; the nearest OP2 point, (1.5, 2.5, −0.02), has 0.474.
- The best α = 0.3 point (DC-normalized grid) reaches only NRMSE 0.41.

#### Implementing method D

Written for the agent that implements it. Follow §1.2 and these rules:
- **Ask the user before each stage's runs,** quoting the cost in CPU-minutes. Run single-threaded (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`). Each job uses one full ORCA node (64 cores) and runs up to 60 single-threaded runs at a time. **All of OP1, Stages 1–5, runs on ORCA** with one SPIRES build (platform rule, §5.7): Stage 1 fixes the reference that Stages 2–4 measure and match. Before Stage 1: OpenBLAS and LAPACKE available, SPIRES and the harness built there, and H1 passing there (`run_h1.sh` on one full node). The 50-seed OP2 runs for PR1 run on the MS1 platform. The user submits every Slurm job.
- **Judge per seed** and list every miss. Never rescue a failing seed with a mean.
- **Don't change** a target, tolerance, cap or grid rule written here without the user's approval. Record any deviation in the config header and in `RESULTS.md`.
- **Every run builds a fresh reservoir** from (config, seed) (pitfall 11).

**Code.**

| Item | What it is |
|---|---|
| `analysis/op1_calibrate.py` (new) | The driver: Stages 1–4 (Stage 1's search through `op1_search.py`), resumable like `analysis/op1_probe.py`. Reuse that script's `gdc`, config writer and parallel runner |
| `analysis/op1_search.py` (new) | Stages 1 and 5: the Optuna search (Stage 1). Optuna and its version are checked on ORCA and recorded in every output |
| `mg_run` with `lambda = auto` | Validation error: the minimum over λ of `readout.validation` |
| `mg_run` | Activity: `activity_train.mean_rate`, `activity_train.frac_silent` |
| `mg_op2` | G (`op2.g0_GDC`), `op2.td9_variants`, `op3.pass`, `regime` |
| `tasks/mackey_glass/mg_pick_lambda.py` | The fixed λ per configuration |
| `analysis/score_activity_rules.py` | B's and C's measures |
| Outputs | Run JSONs in `results/op1/mackey_glass/`; calibrated configs in `experiments/mackey_glass/alpha_<α>.cfg`; a summary JSON; a `RESULTS.md` entry |

**Known-answer tests before any run.** Test, on synthetic JSONs with known answers:
- the driver's objective extraction (minimum validation NRMSE, and the pooling over seeds as `mg_pick_lambda.py` does it);
- the tolerance computation, including the floors;
- the distance d (below);
- the edge, cap and stopping logic;
- the search on a synthetic objective with a known minimum (a quadratic in the log-scaled knobs, inside the ranges): it finds it within a stated tolerance;
- two searches with the same sampler seed on the synthetic objective ask for identical parameters, trial for trial (the synchronous-batch replay, Stage 1);
- the pooled objective equals `mg_pick_lambda.py`'s pooling on synthetic JSONs;
- a run that crashes or returns a non-finite NRMSE is retried once and then recorded as a failed trial, not as a value.

Also check that the driver's $\bar r$ and $s$ from `mg_run` agree with the same quantities from `mg_op2`'s per-neuron rates at one point. Both should use the training window; report it if they don't.

**Stage 0. Prerequisites (gate G0: the user confirms each, or the proposed value stands).**
- **Decided:** horizon 6 and input encoding $\tanh(x - 1)$ (TD5, 2026-12-17); history length L = 1024 (D2, 2026-12-22). Every probe so far used it, and ε_L and $G_{\mathrm{DC}}$ depend on it (§5.1). Training window 20 000 steps (D4, 2026-12-22; the probes used 10 000). The Mackey-Glass gate is set at G2 from α = 1 data only (2026-12-24).
- **Prerequisites:** OP1 on ORCA (user, 2026-12-22), with OpenBLAS and LAPACKE available, SPIRES and the harness built there, and H1 passing there; Optuna and numpy importable in the driver's Python there, versions recorded. **All done 2026-12-24** (RESULTS "ORCA setup and H1 on ORCA"; numpy 2.5.2, scipy 1.18.1, Optuna 4.9.0).
- **Proposed:**
  - washout and test lengths of 5120 and 5000 (D4, TD5);
  - calibration seeds 10001–10010; Stage 1 search seeds 10001–10003; Stage 3 search seed 10001 (TD21(b));
  - γ rule for $g_0$: the current default, slope(h) (TD9; see F4);
  - the round cap of Stage 3 (TD21(c));
  - the mean-level switch's setting for the pass verdict (Method D, item 3);
  - the Stage 1 search settings: ranges, sampler and seed, budget of 960 trials in batches of 20 (240 before 2026-12-28), the 5% edge rule, and the local grid (D1d).
- If a length or L changes after calibration, Stages 1–4 must be repeated.

**Run times quoted in Stages 1–5** were measured on ORCA on 2026-12-24 (RESULTS "ORCA setup and H1 on ORCA"), single-threaded, with the 20 000-step training window, on one node: `mg_run` takes 25 s alone and 30.5 s (median) with 60 running at once; `mg_op2` takes 135 s alone and 149 s with 60 at once; the same at α = 1 and α = 0.3. α = 0.1 and 0.2 are untimed: check the first runs there before quoting a total.

**Stage 1. Find the α = 1 reference** (Mackey-Glass, ORCA, one node). The search uses Optuna (user, 2026-12-22). The driver asks for a whole batch of trials, waits for all of them, and reports their results back in trial order before asking for the next batch. The sequence of trials then depends only on the sampler seed and on the run results, which are bitwise reproducible on one machine and build (H1), so the search replays exactly (checked by a known-answer test).
1. **Search (Optuna).** Each trial is one knob setting, run with `mg_run`, `lambda = auto` and `fault_fracs = 0` on seeds 10001–10003. Objective: the pooled validation error, i.e. the square root of the mean over the three seeds of the squared validation NRMSE, at the λ that minimizes that mean (as `mg_pick_lambda.py` pools).
   - **Ranges**, in α = 1 units (the units of `analysis/op1_probe.py`; at α = 1 they are the config values): `spectral_radius` log-uniform on [0.05, 8]; `input_strength` log-uniform on [0.05, 20]; `bias` uniform on [−0.30, 0.50] (widened at gate G0, 2026-12-28, from [0.1, 5], [0.1, 12] and [−0.15, 0.30], because an overnight job allows it). Why not wider still: before Stage 1, points far beyond these ends were expected to fail the activity targets (saved probes, RESULTS, "OP1 feasibility probe at α = 1", seed 1: the fraction of neurons at 0.02–0.15 spikes per step falls from 0.63–0.93 at `spectral_radius` 0.5–1.0 to 0.24–0.27 at 2.0). Stage 1 showed instead that the lowest validation error lies at the `input_strength` end, at about 0.32 spikes per step (RESULTS, "OP1 Stage 1", 2026-12-28). Under method D, activity is matched to the reference rather than bounded by a band, and the mean-driven argument for an upper edge no longer applies ("Two measured facts", above). The ranges are therefore a budget limit, not an activity limit; a best trial at an end is handled by fallback F1 (decision open, DEBT TD21). The edge rule (step 2) catches a best trial that lands near an end. These contain the whole coarse grid of the earlier draft of this stage and the saved probes' best point.
   - **Sampler:** TPE (tree-structured Parzen estimator), multivariate, with the "constant liar" setting for parallel batches, the first 100 trials random, and sampler seed 20261222 (proposed). Optuna's journal does not save the sampler's random state, so the driver makes a fresh sampler before each batch, seeded 20261222 + the batch index (0–47); with one sampler for the whole search, a resumed search does not replay (RESULTS "ORCA setup and H1 on ORCA").
   - **Budget:** 960 trials in 48 synchronous batches of 20, i.e. 60 runs per batch (240 in 12 batches before gate G0, 2026-12-28). The first batch also evaluates the saved probes' best point (`spectral_radius` 1.5, `input_strength` 2.5, `bias` 0.11) as an enqueued trial; its laptop value is not used. That point was found by *test* NRMSE on seed 1, a sweep seed. It is kept as a starting trial by the user's choice (2026-12-22); here it is scored only on validation error over the search seeds, as one of 240 trials.
   - **Storage:** Optuna's journal file, so an interrupted job resumes from its last complete batch (resuming from a batch cut off partway is untested; the driver discards or reruns that batch). Every trial's parameters, per-seed validation NRMSE and run JSONs are kept.
   - **Cost:** 2 880 `mg_run` runs, about 24 CPU-hours; with the local grid (81 runs) and the tie-break (at most 10 `mg_op2`), about 25 CPU-hours. Wall time is about 30 minutes on one node: 48 batches of 31–36 s, the grid in two waves, and the `mg_op2` batch in about 2.5 minutes. That is well within the `short` partition (4 h).
2. **Edges (F1).** If the best trial lies within 5% of a range's width of either end (in log terms for log-scaled knobs), stop and report (F1).
3. **Map the minimum.** Run a 3 × 3 × 3 grid centred on the best trial, on seeds 10001–10003: `spectral_radius` and `input_strength` × {1/1.2, 1, 1.2}, `bias` ± 0.02. That is 81 runs, one batch. Report how flat the objective is there (F2).
4. **Tie-break (F2).** Candidates: every evaluated point, search trials and grid together, within 5% of the best pooled objective, the 10 best at most.
   - Run `mg_op2` on seed 10001 for each, in one batch.
   - Drop any point that fails OP3, then choose the lowest G. A lower G is further from instability: "For some tasks, a reservoir far on the stable side performs better" (Cucchi et al. 2022, PDF p. 22), and "simple sum tasks … are optimally solved away from criticality" (Cramer et al. 2020, p. 4). It is also closer to the theory's small-perturbation regime.
   - If every candidate fails OP3, stop and report. If the candidates lie in separate regions of the knob space, say so in the report.

**Stage 2. Characterize the reference** (about 27 CPU-minutes and under 3 minutes of wall time on one node: 10 `mg_run` and 10 `mg_op2`, plus a few minutes for WO1).
1. Run `mg_run` (`lambda = auto`) and `mg_op2` at the reference on seeds 10001–10010.
2. Run `mg_pick_lambda.py` on the 10 `mg_run` JSONs to get the fixed λ for α = 1 (F5 if it lands at the grid edge).
3. Compute $\mu_k$, $\sigma_k$ and $h_k$ for $\bar r$, *s* and G (Method D, item 3). Check that every reference seed lies within its own bands, and report any that doesn't.
4. Report:
   - the knobs;
   - the pooled validation NRMSE;
   - the test NRMSE per seed;
   - $\mu$, $\sigma$ and $h$;
   - the measures of Method D, item 5.
5. **Washout check (WO1).** The washout must be at least the reservoir's fading memory, so that "the reservoir is driven solely by the inputs and not influenced by its initial state" (Wringe et al. 2025, §9.2, PDF p. 36). Its length can be measured by "feeding the same input signal into the reservoir with different initial conditions … the time until convergence indicates a suitable duration of the washout period" (Cucchi et al. 2022, §3.6(c), PDF p. 24; also §3.5.3, PDF p. 22). WO1 does this at the reference, on seeds 10001–10003:
   - **Two initial conditions, without restoring state.** Both copies are fresh reservoirs built from the same (config, seed) (pitfall 11). Copy A starts at $V = 0$ on the common input, as every run does. Copy B is first driven for 5120 steps by a different Mackey-Glass segment, from a pre-history drawn from a separate stream, and then receives the same common input. So it enters the common segment from a different, input-driven state.
   - **What must converge.** A spiking reservoir need not converge exactly: unlike the echo-state networks of Cucchi et al. (§2.4.1, Fig. 4, PDF p. 10), spike times from two starts may never re-align. So WO1 compares the quantities the experiment uses. Over consecutive 512-step windows of the common segment (washout plus training window, 25 120 steps), it computes:
     - the mean over neurons of $|r_j^A - r_j^B|$, divided by the mean rate;
     - the same for the mean post-reset $V_j$ (the readout state);
     - the RMS difference of the two copies' readout outputs divided by $\sigma_y$, with that seed's fixed-λ readout from step 2.
   - **Convergence time.** $T_{\mathrm{conv}}$ is the start of the first window after which each measure stays no more than 10% above its plateau; a window below the plateau counts as converged. The two-sided reading (within 10% either side) is recorded beside it but decides nothing (user, gate G0, 2026-12-28). The plateau is the median over the last 5 windows of the common segment. The plateau is reported too: a plateau well below the reference's test NRMSE means the two copies give practically the same predictions.
   - **Pass:** $T_{\mathrm{conv}} \le$ 5120 steps (the washout) on every seed tested, for all three measures (F9 if not). Cost: 6 runs of about 30 000 steps, a few CPU-minutes. The 10% tolerance, the 512-step windows and the 5-window plateau are proposed (D4).

**Gate G2.** The user reviews the reference before any matching (see F6), and **sets the Mackey-Glass fault-free gate here, from α = 1 data only** (user, 2026-12-24; DEBT TD3).
- **What the user is shown:**
  - Stage 1's trials, i.e. the pooled validation NRMSE over the knob space;
  - the reference's validation and test NRMSE per seed (Stage 2);
  - the task's baselines (`RESULTS.md`, "Mackey-Glass baselines at horizon 6"): persistence 0.819, the best memoryless predictor 0.732, a linear readout of the last 4 values 0.198.
- **α = 1 data only.** The gate decides which fractional orders H1 compares, so it is fixed before any fractional order's task error exists. No order α < 1 is run on the task before G2. Any early check at α < 1 (for example, the activity checks at α = 0.1 and 0.2) reports activity only, not NRMSE. Earlier fractional numbers, recorded before this rule: the laptop probes of 2026-12-18 at α = 0.3, on a DC-normalized grid, not matched (best test NRMSE 0.41).
- **What the user states:** the threshold on fault-free NRMSE, and whether it applies to the seed mean $\bar P(0)$ or to every seed. α = 1 must pass it, since the H1 verdict requires that.
- **What the agent records:**
  - the rule, its date, and a list of what was shown, in `RESULTS.md` and in every configuration header;
  - a draft of the metrics document's gate cell, for the user's approval.
- **The gate does not change once Stage 3 has started.**

**Stage 3. Match each order**, in the order α = 0.9, 0.8, …, 0.1. About 80 CPU-minutes and 15 minutes of wall time per order: about 12 CPU-hours for all nine (laptop estimate at the old window; requote from the measured run times before Stage 3). Distance to target: $d = \max_k \lvert x_k - \mu_k\rvert / h_k$; a seed matches when d ≤ 1.
1. **Start point:** the previous order's matched knobs; α = 0.9 starts from the reference. Don't start from DC normalization alone: at α = 0.3 it overshoots `spectral_radius` about threefold (2026-12-18 probe).
2. **Bracket:** a 3 × 3 × 3 grid around the start point, run with `mg_op2` on seed 10001.
   - `spectral_radius` and `input_strength` × {0.7, 1, 1.4};
   - `bias` ± 0.04.

   That is 27 runs at about 72 s: about 32 CPU-minutes. If the lowest d is on an edge of the grid, shift the grid that way; each shift counts as a round.
3. **Refine.** Fit a local linear model of ($\bar r$, *s*, G) in (`bias`, ln `input_strength`, ln `spectral_radius`) by least squares over the evaluated points nearest the best. Solve it for the targets, then evaluate up to 6 candidates in parallel. Repeat until d ≤ 1 on seed 10001, or until the cap of **8 rounds** (proposed; TD21(c)), bracket shifts included. *s* moves in steps of 1/400, so use the least-squares fit, not finite differences.
4. **10-seed check.** Run `mg_op2` on seeds 10001–10010, about 12 CPU-minutes. Pass: every seed has d ≤ 1 and passes OP3. List every miss.
5. **If the check fails,** take one local-model step that moves the 10-seed means onto $\mu$, then check again. At most 2 such retargets; after that, F3.
6. **λ:** run `mg_run` (`lambda = auto`) on the 10 seeds, then `mg_pick_lambda.py`.
7. **Save** `experiments/mackey_glass/alpha_<α>.cfg`. Its header records:
   - method D and the reference's file;
   - $\mu$ and $h$;
   - the achieved values per seed;
   - the rounds used and any fallback;
   - λ.

**Stage 4. Report (gate G4).**
- Write a `RESULTS.md` entry "OP1, method D, Mackey-Glass". Per α:
  - the knobs;
  - $\bar r$, *s* and G per seed, against the bands;
  - validation and test NRMSE;
  - the reported measures;
  - fallbacks used;
  - every miss.
- Repeat WO1 at the lowest order matched (α = 0.1 if it is calibrated, otherwise the lowest that is) and at α = 0.5, seeds 10001–10003. Low orders have the longest-lived power-law memory within the L-step history, and the most leak from truncation (§5.1), so they bracket the range.
- The user approves the configurations before PL1 and PR1.
- Then OP2 on the D10 seeds (§5.6), on the MS1 platform.

**Stage 5 (should). OP1c, each order's own optimum, reported only.** At each α < 1, run Stage 1's steps 1–3 with the same ranges in α = 1 units: each knob is multiplied by $G_{\mathrm{DC}}(1)/G_{\mathrm{DC}}(\alpha)$, as in `analysis/op1_probe.py`. Use sampler seed 20261222 + 10k for α = k/10 (so α = 0.3 uses 20261252), and do not enqueue a starting point. An order whose best trial is at a range edge is reported as such, without extension, unless the user asks. Report each order's own best validation NRMSE next to its matched one. This shows how much the matched point costs the fractional orders (the first risk above). The configurations found here are never used in the sweeps. Cost: about 7 CPU-hours per order (801 `mg_run` runs at the measured ORCA time), about 60 in all, and about 10 minutes of wall time per order on one node; α = 0.1 and 0.2 are untimed. Run it as a Slurm job array, one node per order.

**Fallbacks.**

| ID | Trigger | Action |
|---|---|---|
| F1 | The best Stage 1 trial is within 5% of a range's end | Stop and report the trend toward that end. Widen that range only with the user's approval: a new search whose ranges are widened, with the earlier trials added to it, and the same budget for the new region |
| F2 | The objective is flat near its minimum | Stage 1, steps 3–4 |
| F3a | An order fails Stage 3 (the cap, or the 10-seed check after 2 retargets) | Drop the silent-fraction target and match $\bar r$ and G only. Two targets with three knobs leave a one-parameter family; pick the member whose *s* is closest to $\mu_s$. Label the config "D-partial" and report the achieved *s*. If this also fails, F3b |
| F3b | $\bar r$ or G can't be reached at some α | **Stop and ask the user.** Options to present: (i) exclude that order from H1 as not calibratable, as for a gate failure (most defensible for α ≤ 0.2, §8 item 5); (ii) recalibrate every order with candidate B at a common G, the lowest of each order's highest B-feasible G; (iii) move the reference to the best α = 1 point whose G is reachable at every α |
| F4 | TD9 is settled with a γ rule other than the default | Recompute G for every saved OP2 run from the stored variants, with no rerun. If any seed leaves its band, redo Stage 3, steps 3–4, adjusting `spectral_radius` only |
| F5 | The pooled λ lands at the grid's edge | Widen the λ grid (TD7) and rerun that configuration's λ runs |
| F6 | At G2 the reference fails OP2's acceptance target; or more than half of its active neurons are fluctuation-driven ($\bar V_j < V_{\mathrm{th}}$, the case the theory does not cover, §8 item 3); or its G spread across the γ choices (candidate C's measure) exceeds the 5% matching tolerance on any seed | The user decides: proceed with D, with H2a measuring the consequence, or F3b(ii) |
| F7 | A candidate fails OP3 | It is not a match; the search continues. If there is no stationary match within the cap, F3b |
| F8 | OP2's acceptance target (≥ 80% of active neurons unflagged at 10%) is missed | Report it; don't block, since TD9 is open |
| F9 | WO1 fails: $T_{\mathrm{conv}}$ exceeds the washout on any seed tested | Stop and report every $T_{\mathrm{conv}}$. Options to present: lengthen the washout to the next multiple of L above the largest $T_{\mathrm{conv}}$, which means redoing Stages 1–4, because the training states change; or keep it and record the failure as a limitation. The user decides |

**Other tasks** (D1b: one reference per task), after their pipeline tests pass:
- **N-MNIST (after TK2):** the same stages. Objective: the validation classification error with the D6 features. Rates are averaged over the sample ensemble (§5.6).
- **Cart-pole (after TK3):** calibrated open-loop on recorded expert trajectories (below). Proposed objective: the validation error of the behavior-cloned readout on held-out expert steps (D9). The closed-loop return is checked at the reference only. Quote the cost to the user before Stage 1 (D15).

All seeds use the calibrated parameters; only the random weights differ.

**Cart-pole.** The input depends on the policy, which depends on the readout, which is trained after calibration. Calibrate on recorded trajectories of the expert controller (D9), played back open-loop.

**Calibration is frozen.** It is done once per (task, α) on the fault-free reservoir, and nothing is retuned at any f > 0: every fault level uses the f = 0 configuration and the f = 0 readout. Re-matching $g\,G_{\mathrm{DC}}$ after faults would apply the H3 intervention to every run and remove H3's control arm (MX4).

**Options not chosen** (for the thesis's justification of D1):
- (a) Fixed SPIRES parameters across α (`spectral_radius` 0.9, summer bias fit $b(\alpha) = 0.057 + 0.986\,e^{-7.083\alpha}$). $g\,G_{\mathrm{DC}}$ would differ several-fold across α, so H1 would compare distances to instability. H2 would become nearly circular: $M(\alpha)$ and $f_{50}$ would both track that distance. The summer bias fit also comes from another configuration (Δt = 0.1, $\tau_m = 20$, L ≈ 100) and does not transfer. Kept as robustness variant RB3.
- (c) Best $P(0)$ per α. Tuning for $P(0)$ pushes reservoirs toward instability, which also lowers $f_{50}$, so it could manufacture H4's anti-correlation. The most expensive option.
- (d) DC-normalized scaling alone. Exact only for the mean drive. Input fluctuations pass through each kernel differently, so rates and γ do not match exactly. It was first planned as (b)'s starting point. It overshoots `spectral_radius` about threefold at α = 0.3, so method D starts each order from the previous order's match instead.
- (e) Matched activity only. Leaves the distance to instability uncontrolled.

**Robustness (RB3, Mackey-Glass).** Two other gain targets on either side of the reference, $0.75\,\mu_G$ and $\min(1.25\,\mu_G,\ 0.95)$, proposed 2026-12-22. They replace 0.6 and 0.95, which assumed a common target of 0.8, and the proposal's "spectral radius 0.8 and 1.0". Activity is matched to the reference as in method D. RB3 also runs option (a). If the H1 verdict keeps its sign under (a), it does not depend on the normalization. If the sign flips, that is a finding: the tolerance differences then come from the operating point, not the memory kernel.

**References for this section.** Page numbers are journal pages unless marked "PDF p." or "ms p." (author manuscript). Read in full unless marked otherwise; quotes and pages are in DEBT TD20.
- Brunel, N. (2000). Dynamics of sparsely connected networks of excitatory and inhibitory spiking neurons. *J. Comput. Neurosci.* 8:183–208.
- Cramer, B., Stöckel, D., Kreft, M., Wibral, M., Schemmel, J., Meier, K. & Priesemann, V. (2020). Control of criticality and computation in spiking neuromorphic networks with plasticity. *Nat. Commun.* 11:2853.
- Cucchi, M., Abreu, S., Ciccone, G., Brunner, D. & Kleemann, H. (2022). Hands-on reservoir computing: a tutorial for practical implementation. *Neuromorph. Comput. Eng.* 2:032002.
- Freddi, Cicala, Marzetti & Basti (2025). A mean-field approach to criticality in spiking neural networks for reservoir computing. *Sci. Rep.* 15:34709.
- Hromádka, T., DeWeese, M. R. & Zador, A. M. (2008). Sparse representation of sounds in the unanesthetized auditory cortex. *PLoS Biol.* 6:e16. Cited through Roxin et al. 2011; not read.
- Kumar, A., Schrader, S., Aertsen, A. & Rotter, S. (2008). The high-conductance state of cortical networks. *Neural Comput.* 20:1–43.
- Maass, W. & Markram, H. (2004). On the computational power of circuits of spiking neurons. *J. Comput. Syst. Sci.* 69:593–616.
- Maass, W., Joshi, P. & Sontag, E. D. (2007). Computational aspects of feedback in neural circuits. *PLoS Comput. Biol.* 3:e165.
- Maass, W., Natschläger, T. & Markram, H. (2002). Real-time computing without stable states. *Neural Comput.* 14:2531–2560.
- Mastin, T., Anderson, N., McNeal, S., Tubbin, M. & Teuscher, C. (2026). Fractional-order systems for neuromorphic computing: software and hardware opportunities and challenges. *npj Unconv. Comput.* 3:24.
- Olivares, E. & Santamaria, F. (2026). Fractional-order spiking neural networks for robust control. *Neurocomputing* 704:134878.
- O'Connor, D. H., Peron, S. P., Huber, D. & Svoboda, K. (2010). Neural activity in barrel cortex underlying vibrissa-based object localization in mice. *Neuron* 67:1048–1061. Cited through Roxin et al. 2011; not read.
- Rajan, K., Abbott, L. F. & Sompolinsky, H. (2010). Stimulus-dependent suppression of chaos in recurrent neural networks. *Phys. Rev. E* 82:011903.
- Renart, A., de la Rocha, J., Bartho, P., Hollender, L., Parga, N., Reyes, A. & Harris, K. D. (2010). The asynchronous state in cortical circuits. *Science* 327:587–590.
- Roxin, A., Brunel, N., Hansel, D., Mongillo, G. & van Vreeswijk, C. (2011). On the distribution of firing rates in networks of cortical neurons. *J. Neurosci.* 31:16217–16226.
- Shinomoto, S., Shima, K. & Tanji, J. (2003). Differences in spiking patterns among cortical neurons. *Neural Comput.* 15:2823–2842. Defines LV; not read and not in Zotero.
- Teka, W., Marinov, T. M. & Santamaria, F. (2014). Neuronal spike timing adaptation described with a fractional leaky integrate-and-fire model. *PLoS Comput. Biol.* 10:e1003526.
- Wang & Wang (2026). Critical-like behavior in reservoir computing. *Commun. Theor. Phys.* 78:085602.
- Wringe, C., Trefzer, M. & Stepney, S. (2025). Reservoir computing benchmarks: a tutorial review and critique. *Int. J. Parallel Emergent Distrib. Syst.* 40:313–351. Section numbers and PDF pages are those of arXiv:2405.06561v2.

### 5.3 Tasks

Each task has an input encoding, a readout trained once on the fault-free reservoir and then frozen, and an evaluation. The metrics document defines $P$, the floors and the gate. Open choices are decisions D4–D8.

**Mackey-Glass (cheapest; first).**
- Series: $\tau_{\mathrm{MG}} = 17$, $a = 0.2$, $b = 0.1$, exponent 10. Generated by `tasks/mackey_glass/mg.c`: fixed-step RK4 at step 0.01, with cubic Hermite interpolation for the delayed value at the midpoint. It starts from a constant pre-history drawn per seed from the task stream, $U[0.5, 1.3]$, and discards the first 1000 time units (DEBT TD5, provisional). TK1a checks it against a `scipy` method-of-steps reference: within $1.2\times10^{-10}$ over the first 1000 time units, with self-convergence order 2.93. The series is chaotic, so agreement with any reference holds only over a bounded time (TD13). The summer-project generator (`summer-GRA-research/code/faulty_mackey_glass_prediction/`) was reviewed and not reused: it read the delayed value at the wrong time points and used other parameters (`RESULTS.md`, TK1).
- One input channel, $u_n = \tanh(x_n - 1)$ (Jaeger 2001, §6.1; the standard shift for this benchmark, Wringe et al. 2025, eq. 13), so the input carries no large DC component that would act as a per-neuron bias. Target $x_{n+6}$, untransformed. The 6-step horizon is the usual one for direct prediction of this series [citation to verify]. The reservoir-computing benchmark's 84-step free run (Jaeger 2001, §6.3.1) needs output feedback and is not used. Sampling step 1; washout $\max(5L, 5000)$ steps, 5120 at L = 1024 (at least the reservoir's memory, Wringe et al. §9.2); 20 000 training steps (decided by the user on 2026-12-22, doubled from 10 000: the operating point is measured over the training window, so this doubles the spikes behind each γ estimate and lets OP3 use batches of about L) and 5 000 test steps (**D4**; washout and test lengths still proposed).
- Readout: ridge regression on post-reset $V$ with a bias column (D11). The input is not a readout feature (user, 2026-12-17). It is solved by SVD with a rounding-noise cutoff (TD7). λ is fixed once per calibrated configuration. On each calibration seed, the 80/20 split of the training window gives a validation NRMSE for each λ on the grid $10^{-14}$ to $10^{2}$, in factors of 10. The λ that minimizes the mean squared validation NRMSE over the 10 calibration seeds is then used for every seed and every fault level (`tasks/mackey_glass/mg_pick_lambda.py`; TD6; Section 5.2, Stage 2).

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
| Mackey-Glass, L = 1024 (training window 20 000) | ≈ 2.5×10⁴ + 9 × 1×10⁴ ≈ 1.2×10⁵ | 5×10⁸ | ≈ 9 h |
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
- (e) **running the sweeps on ORCA**, PSU's Slurm cluster, which the user has access to (2026-12-15, https://orca.pdx.edu/). It has 25 nodes, each with an AMD EPYC 9534 (64 cores) and 576 GB RAM. All nodes have GPUs, which these runs don't use. Partitions: `short` 4 h, `normal` 1 day, `long` 7 days, `osg` 3 days (checked on ORCA, 2026-12-24; the site said 7 and 20 days). Slurm job arrays are supported. A job gets one core unless it asks for more. No per-user limits are set on the account (2026-12-24).
  - **Measured (2026-12-24, RESULTS "ORCA setup and H1 on ORCA").** One copy runs at 1 451 steps/s, about 16% slower than a laptop core. Throughput scales perfectly to 32 copies and reaches 7.5–8.1×10⁴ steps/s per node at 60–64 copies, against the expected order 10⁵ and 1.4×10⁴ on the laptop. On that basis cart-pole at L = 1024 is about 1.9 node-days and the Mackey-Glass sweep about 1.7–1.9 hours on one node.
  - **Prerequisites: done (2026-12-24).** OpenBLAS 0.3.30 with LAPACKE (Spack module), SPIRES and the harness built on a compute node, and H1 passing on both node types with identical hashes (`simulations/dropout_verification/orca/README.md`).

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
- **TK1 (Mackey-Glass pipeline).** The series matches a reference integration (`scipy` DDE solver or a fine-step RK4) to 10⁻⁶; the constant prediction $\bar y$ gives NRMSE exactly 1; ridge readout on the calibrated fault-free α = 1 reservoir passes the Mackey-Glass gate set at G2 (Section 5.2; DEBT TD3).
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

- **OP1 (calibration).** Method D, Section 5.2, per (task, α); the implementation's Stages 0–4 with fallbacks F1–F9. Pass for an order: on every calibration seed, $\bar r$, *s* and G lie within the reference's bands, and OP3 passes; WO1 passes at the orders it is run at. The bands are proposed (D1d). Output: one config per combination, with the reference's targets, the per-seed achieved values and any fallback used.
- **OP1c (should).** Stage 5 of Section 5.2: each order's own best validation error, reported next to its matched one; never used in the sweeps.
- **OP2 (operating point).** Section 5.6, per (task, α), on the D10 seed subset. Checks:
  - mean input $\bar I_j = \sum_k W_{jk} r_k + (W^{\mathrm{in}}\bar u)_j$ to 10⁻⁶ relative after edge terms (needs A2);
  - γ by replay at h, h/2 and 2h agree within 10% for ≥ 80% of active neurons (proposed); report the scatter.
- **WO1 (must).** Washout convergence at the reference and at two matched orders; Section 5.2, Stage 2 step 5 and Stage 4.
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
| D1a | $g\,G_{\mathrm{DC}}$ target, and the activity rule (DEBT TD20) | Method D (user, 2026-12-22): the α = 1 task optimum's G, mean rate and silent fraction, matched at every α; Section 5.2 |
| D2 | History length L | 1024 (user, 2026-12-22); matches the FPGA buffer and D14. Section 5.1. For cart-pole, a shorter L stays a last resort under D15 |

Still open within D1:

| ID | Decision | Proposed |
|---|---|---|
| D1d | Method D's parameters (Section 5.2) | tolerance 3σ of the reference's seeds, with floors of 5% (G), 2% ($\bar r$) and 0.005 (*s*); tie-break by lowest G within 5% of the best validation error; round cap 8; calibration seeds 10001–10010; which verdict of the mean-level switch is the pass criterion (both reported); RB3 targets $0.75\,\mu_G$ and $\min(1.25\,\mu_G, 0.95)$; Stage 1 and 5 search: Optuna TPE, ranges as in Section 5.2, 960 trials in batches of 20, 100 random first; ranges widened at G0, sampler seed 20261222, edge rule 5% |
| D1b | Calibrate per task or once for all tasks | per task (the operating point depends on the input statistics; N-MNIST's bursty input would sit far off a shared target) |
| D1c | How to run the option (a) variant in RB3 | at this plan's baseline (dt = 1, L, $\tau_m$), with `spectral_radius` 0.9 and $b$ chosen per α for activity only; the summer bias fit does not transfer |

Open:

| ID | Decision | Proposed |
|---|---|---|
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
| D4 | Mackey-Glass horizon, sampling, lengths | Section 5.3; the washout length is checked by WO1 (Section 5.2, Stage 2 step 5), whose tolerance and window lengths are also proposed |
| D5 | N-MNIST binning and downsampling | 5 ms bins, 2 × 2 pooling |
| D6 | N-MNIST readout aggregation | spike counts in 4 windows |
| D8 | Cart-pole encoding | 8 rectified inputs, 5 steps per action |
| D11 | Readout state | post-reset $V$ for Mackey-Glass and cart-pole; spike counts for N-MNIST |
| D12 | One-shot or iterated rescaling factor | one-shot (golden γ), with the re-measured $g$ reported |
| — | When the fault occurs | before the run (Section 5.4) |
| — | Gate thresholds for Mackey-Glass and N-MNIST | Mackey-Glass: set by the user at gate G2 from α = 1 data only, before any fractional order is matched (Section 5.2; user, 2026-12-24; the earlier proposal ≤ 0.1 assumed a 1-step horizon); N-MNIST: accuracy ≥ 0.90 — check against TK2's sanity numbers first |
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
