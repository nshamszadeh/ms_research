# Verification plan: the linearization and neuron-dropout theory in SPIRES

Companion to `neuron_dropout_FOR.tex` (the theory). Written 2026-11-04. Status: plan only, no simulation code exists yet.

## 0. How to use this document

You are an agent starting the simulation work that verifies the theory. Read, in this order:

1. Sections 1–5 of this file.
2. `neuron_dropout_FOR.tex` in full. The sections you will use most are 1.2 (linearization), 2 (fault as forcing), 3 (recovery), 4 (where the reservoir settles), 6.4 (vulnerability scores), 7 (predictions P1–P7) and 9 (SPIRES notes).
3. `linearization_supplement.tex`, Sections 5–6 (how γ is measured and why the gain depends on frequency), and `linearization_supplement_sim/neuron.c`, the reference single-neuron simulator.
4. The SPIRES files listed in Section 3.1.

Conventions in this file:

- Test IDs (H1, LF4, SF2, …) are stable. Use them in code, file names and `RESULTS.md`.
- Equations are cited by their LaTeX label in the `.tex` source (for example `eq:dstar`), because printed numbers shift as the document is edited. Section numbers refer to the compiled PDF.
- Everything marked **proposed** (parameters, thresholds) is a starting point. Confirm with the user before reporting a proposed threshold as a pass/fail criterion.
- Priority: **must** = needed for the midterm; **should** = strengthens it; **could** = optional.

## 1. Context and ground rules

**The theory in brief.** Setting all of neuron *j*'s weights to zero (F-all; variants F-out and F-in in `tab:variants`) acts on the surviving neurons as an injected forcing $-q_j s_j(t)$, the negative of what *j* used to send (`eq:pert`). To solve for the response, the spiking GL-FLIF reservoir is linearized around a stationary operating point: each spike train is replaced by $s_{j,n} \approx r_j + \gamma_j (V^f_{j,n} - \bar V_j)$, where $V^f$ is the free membrane potential (no threshold, no reset) and $\gamma_j = f_j'(\bar I_j)/G_{\mathrm{DC}}$ comes from the f–I curve. The result is the linear fractional-order reservoir (linear FOR, `eq:linfor`), with $A = -\mathrm{Id}/\tau_m + W\,\mathrm{diag}(\gamma)$. From it come the closed forms behind predictions P1–P7 (`tab:predictions`) and the spiking-specific claims of Section 6.

**Ground rules.**

1. Do not edit `neuron_dropout_FOR.tex` or `linearization_supplement.tex`. The user is studying and editing them. Record every disagreement between simulation and document in `RESULTS.md`, with numbers, and report it. The user decides what changes in the documents.
2. Never touch Lemma 1 (Section 1.1). It is the user's own proof, still unfinished.
3. `eq:spikelin` may contain an unfinished edit by the user. The equation to use is $s_{j,n} \approx r_j + \gamma_j (V^f_{j,n} - \bar V_j)$ with $\gamma_j = f_j'(\bar I_j)/G_{\mathrm{DC}}$.
4. **SPIRES checkouts and source control.**
   - **Use** `/home/spacebar/school/psu/research/spires-rl-1.0`, on the user's branch `nshamsza/fault-simulations`; its `origin` is the user's fork, `github.com/nshamszadeh/spires-rl-1.0`. The fault-injection module was ported into it on 2026-11-06 and is uncommitted:
     - `src/fault.c` and `src/fault.h` are untracked, and 19 tracked files are modified;
     - the port matches the original file for file;
     - with no fault injected, its output is byte-identical to upstream;
     - it passed 21,156 fault-behavior checks and a sanitizer run.
   - **Don't modify** `/home/spacebar/school/psu/research/spires`, which holds the original uncommitted fault work. Treat it as a read-only reference, with `origin` = upstream `github.com/txmastin/spires`.
   - **The user does all source control.** Never commit, push, branch, stash, reset or checkout in either repository. Edit working trees only, and at the end of each task list the tracked files you changed. That list includes `lib/libspires.a`, which is tracked in git, so every rebuild modifies it.
5. Keep SPIRES additions opt-in. A reservoir built from the same config and seed must have bitwise-identical weights and dynamics before and after your changes (test H0).
6. The user has a BS in mathematics but no background in perturbation theory or spiking networks. When you report results, first say in plain terms what each test shows, then give the numbers.

**Milestones (from the user).** By 2027-01-01 (midterm), the theory is verified in software: all SPIRES simulations and predictions P1–P7. By 2027-06-01 (final), hardware-in-the-loop (HiL) results are added. Fixed-point and HiL work are outside this plan apart from the compatibility notes in Section 8.

## 2. What is tested where

| Claim in the theory | Where (label / section) | Tests |
|---|---|---|
| GL-FLIF update, truncation leak $\varepsilon_L$, DC gain $G_{\mathrm{DC}}$ | `eq:glflif`, `eq:epsL`, Sec. 1.2 | H5, H6 |
| Free potential is affine in the input; reset identity $V = V^f - \eta * \kappa$ | `lem:linear`, `cor:affine`, Sec. 9 | H4 |
| f–I curve by replay; $r_j = f_j(\bar I_j)$ by construction | `eq:fI` | H3, OP2 |
| γ from the central difference agrees with windowed regression | Sec. 1.2, measurement paragraph | H5, OP2 |
| Gain depends on frequency (known gap 1) | Sec. 1.2, "two known gaps" | OP5, OP6 |
| Linear FOR reproduces the free potential | `eq:linfor` | OP5 |
| P1: permanent fault relaxes as $t^{-\alpha}$, turning exponential near $L$ | `eq:step`, P1 | LF2, SF3 |
| P2: transient fault decays as $t^{-1-\alpha}$ | `eq:pulse`, P2 | LF3, SF5 |
| P3: 1% recovery time capped by `eq:Tcap`; peaks at intermediate α for short buffers | `eq:Tcap`, `fig:recovery` | LF4, SF4 |
| P4: mean shift δ* independent of α at a fixed operating point, apart from $\varepsilon_L$ | `eq:dstar` | LF1, SF1, SF2 |
| P5: noise-free linear FOR loses exactly 1 unit of memory capacity (MC) per neuron | `eq:dmc`, `eq:dmcsum` | LF5, IV1 |
| P6: damage ranks by the vulnerability scores | Sec. 6.4 | IV2 |
| P7: effective gain $g\sqrt{1-p}$ under random dropout | `eq:geff` | LF6, CD1 |
| First-order eigenvalue shift, Bauer–Fike | `eq:bauerfike` | LF7 |
| Direct and propagated channels, cross term | `eq:error` | H8, SF7, IV3 |
| Threshold crossings and cascades | Sec. 6.1–6.2 | SP1, SP2, SP3 |
| A deafened neuron keeps firing | Sec. 6.3 | SF8 |
| Information transfer and active information storage (AIS) | `eq:dT`, `eq:cmi`, `eq:ais` | IV4 (blocked) |
| AIS falls under cumulative dropout (hypothesis) | Sec. 5.4 | CD3 (blocked) |
| Setup check, not a claim of the theory: the step size Δt = 1 is fine enough that no verdict depends on it | Section 5.11 of this plan | RS1 |

The document's own plan (Sec. 7.1) maps onto this one as follows:

- Stage 1 (linear GL network) is Phase 1.
- Stage 2 (spiking network) is Phases 2–6.
- Stage 3 (fixed-point) and Stage 4 (HiL) are deferred (Section 8).

## 3. SPIRES facts you need

### 3.1 Files

| File | What is in it |
|---|---|
| `include/spires.h` | Public API, including the local fault-injection section at the end |
| `src/reservoir.c` | `step_reservoir` (how inputs reach neurons), `compute_output`, `train_output_ridge_regression`, `reset_reservoir`, weight init and rescaling |
| `src/neurons/flif_gl.c`, `.h` | The GL-FLIF update, history ring buffer, reset and refractory logic, `MAX_MEM_LEN` |
| `src/neuron.c`, `src/neuron.h` | Neuron dispatch (`init_neuron`, `update_neuron`) and the GL coefficients `compute_gl_coeffs` |
| `src/fault.c`, `src/fault.h` | Local fault system: `CLAMP_LOW`, chosen-neuron faults, restore |
| `src/synapse.c`, `src/synapses/simple.c` | Recurrent weights; `synapse_zero_neuron`, `synapse_restore_neuron` |

Build: `make CC=gcc` in the SPIRES root produces `lib/libspires.a` (`-O2`, no fast-math). The Makefile defaults to `clang`, which is not installed on this machine. Link with `-lspires -lopenblas -llapacke -lm -fopenmp`.

### 3.2 Symbol mapping

| Theory | SPIRES | Notes |
|---|---|---|
| $\Delta t$ | `cfg.dt` | Use `dt = 1.0`. Otherwise each input sample is held for `1/dt` micro-steps and the readout samples once per macro-step (Sec. 9, "Two time scales"). |
| $V_{\mathrm{th}}, V_{\mathrm{reset}}, V_{\mathrm{rest}}, \tau_m, \alpha, b, t_{\mathrm{ref}}$ | `neuron_params[0,1,2,3,4,6,7]` | Order: `[V_th, V_reset, V_rest, tau_m, alpha, T_mem, bias, t_ref]` |
| $L$ | `neuron_params[5] = T_mem`; $L = T_{\mathrm{mem}}/dt - 1$ | Set `T_mem = L + 1`. The buffer is capped at `MAX_MEM_LEN = 20000`, so $L \le 19999$. |
| $c_k$ | one shared array, `c[0]=1`, `c[k] = c[k-1](1-(α+1)/k)` | Shared by all neurons |
| $W$, with $W_{ij}$ the weight from $j$ to $i$ | `spires_read_weights`, row-major `W[i*N+j]` | Rescaled at construction so that $\rho(W)$ = `spectral_radius` |
| $W^{\mathrm{in}}$ | `input_strength × W_in` | No public accessor (addition A2) |
| $u_n$ | the vector passed to `spires_step` | |
| $s_n$ | `spires_read_spike_state`, called right after `spires_step` | Failed neurons read 0 |
| $V_n$ (after reset) | `spires_read_reservoir_state` | Failed neurons read 0. This is what the readout uses. |
| $V^f_n$ | not available | Shadow neuron (Section 5.6) |
| $I_n$ | not available | Addition A1 |
| $W_{\mathrm{out}}$, $y_n$ | `spires_read_readout`, `spires_compute_output` | $y = W_{\mathrm{out}} V$ on the post-reset $V$. No bias term, despite the comment in the header. |
| $g$, the spectral radius of $\tilde W = W\,\mathrm{diag}(\gamma)$ | not a config parameter | See pitfall 1 |

### 3.3 Behaviors and pitfalls

1. **`spectral_radius` is not g.** SPIRES sets $\rho(W)$. The theory's critical gain refers to $\tilde W = W\,\mathrm{diag}(\gamma)$, which depends on the measured gains. Compute $g = \rho(\tilde W)$ from measured γ and calibrate (Section 5.3).
2. **Truncation moves the DC stability boundary.** At DC, an eigenvalue λ of $A$ becomes $\lambda - \varepsilon_L/\Delta t^\alpha$ (`eq:epsL`). A real eigenvalue $\lambda_W$ of $\tilde W$ therefore destabilizes at $\lambda_W\, G_{\mathrm{DC}} = 1$, not at $\lambda_W \tau_m = 1$. Report both $g\tau_m$ and $g\,G_{\mathrm{DC}}$.
3. **Don't use `spires_train_ridge` for these experiments.** It calls `reset_reservoir` first, which re-initializes every neuron and loses the GL history. It also has no washout and trains on the post-reset $V$. Train readouts in the analysis code, on recorded states.
4. **`spires_reservoir_reset` resets neurons only.** It re-initializes the neurons. Weights and injected faults persist.
5. **`CLAMP_LOW` is F-all.** It zeroes row and column *j* of $W$, sets $V_j = 0$ and marks *j* failed. A failed neuron is not updated, and its spike and state read as 0, so its readout weight is effectively removed too. Its row of $W^{\mathrm{in}}$ is untouched but has no effect. F-out and F-in do not exist yet (addition A3).
6. **Restoring a neuron leaves a gap in its history.** A failed neuron is not updated, so its GL history buffer and step counter freeze. `spires_restore_neuron` puts back its weights and the $V$ saved at fault time, and the neuron resumes as if no time had passed, with a gap of *d* steps in its own history. That is not the idealized pulse of `eq:pulse`; see SF5.
7. **The fault system snapshots $W$ when it is created.** Create it after the reservoir is fully built.
8. **Initial condition.** The history sum skips slots not yet written, and the leak term at step 0 uses $V_{\mathrm{rest}}$. With $V_{\mathrm{rest}} = 0$, this is exactly the zero-history start of `lem:linear`.
9. **No RNG while stepping.** Stepping is deterministic. Parallelism comes from OpenMP over neurons and OpenBLAS `dgemv` for the input. Run each simulation single-threaded (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`) and parallelize across processes (the machine has 22 cores and 15 GB of RAM). H1 checks determinism.
10. **Weight distributions.** Each nonzero weight of $W$ and $W_{\mathrm{in}}$ has a magnitude uniform on $[0,1)$ and is positive with probability `ei_ratio`. $W$ is then rescaled to the configured spectral radius.
11. **Cost.** Each neuron update costs O(L) because of the ring-buffer history sum, which uses a modulo per term. Total cost is proportional to N × L × (number of neuron copies) per step. Measure throughput during H1 and size runs from it.

## 4. Required SPIRES additions (Phase 0a)

The harness also needs shadow neurons (Section 5.6). Those need no SPIRES change: build them with the internal `init_neuron` / `update_neuron` from `src/neuron.h`, linking against `libspires.a`, so they use exactly SPIRES's arithmetic.

**A1. Input-current log (must).** Add a per-reservoir array `last_input[N]`. In `step_reservoir`, store `total_input` (recurrent plus external, before the neuron adds its bias) for each updated neuron, and NaN for failed neurons. Expose it as `spires_status spires_read_input_currents(spires_reservoir *r, double *buf)`. With `dt = 1` this is $I_{i,n}$ of `eq:glflif`.

**A2. Input weights (must).** Add `spires_read_input_weights(r, buf)`, returning an N × `num_inputs` row-major array already multiplied by `input_strength`. This is the theory's $W^{\mathrm{in}} = B$.

**A3. Fault variants, each with an undo (must).**

| Variant | What it does | Effect on neuron *j* |
|---|---|---|
| F-out (silence *j*) | Zero column *j* of $W$ only | Keeps integrating, spiking and contributing to the readout |
| F-in (deafen *j*) | Zero row *j* of $W$ and row *j* of $W^{\mathrm{in}}$ | Keeps integrating, with only its bias and its own history; keeps its outgoing column |
| Partial outgoing scaling | Multiply column *j* by $(1-\varepsilon)$ | Keeps integrating; used by the dose-response test SF1 |
| Transient output mask | F-out for *d* steps, then restore column *j* | Keeps integrating normally throughout |

The transient output mask is the cleanest realization of the pulse forcing in `eq:pulse`.

`synapse_restore_neuron(w, j, row, col)` already writes an arbitrary row and column for every synapse type, so these are thin wrappers:
- F-out writes (current row, zero column);
- F-in writes (zero row, current column);
- scaling writes (current row, scaled column).

Do not route these variants through `failed_neurons`, which stops the neuron's update. Keep enough saved data to undo each change.

**A4. State fork (should; saves re-running the washout).** Add `spires_copy_dynamic_state(dst, src)`. It copies every neuron's `V`, `spike`, `t_prev`, `internal_step` and `V_history` from `src` to `dst`, for two reservoirs with identical config and seed, with FLIF_GL neurons, SIMPLE synapses and no plasticity. A faulty run can then start from the golden state at $n_0$.

Each addition gets a test in Phase 0 (H0, H3, H7, H8).

## 5. Experimental conventions

### 5.1 Baseline configuration (proposed)

- `dt = 1`, $\tau_m = 10$, $V_{\mathrm{th}} = 1$, $V_{\mathrm{reset}} = V_{\mathrm{rest}} = 0$, $t_{\mathrm{ref}} = 0$ (variant: $t_{\mathrm{ref}} = 2$). The bias $b$ is set by calibration, starting at 0. SPIRES's `dt` stays 1 in every run; finer time resolution is set in the harness (Section 5.11) and checked by RS1.
- α ∈ {0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}. $L$ ∈ {64, 256, 1024}, plus 4096 or 8192 where a power-law window is needed.
- N = 200 (500–1000 for P7 and size checks). `SPIRES_CONN_RANDOM`, `connectivity = 0.1`.
- `ei_mode = SPIRES_EI_PER_SYNAPSE` with `ei_ratio = 0.5`. This gives zero-mean weights, which the circular-law arguments of Sec. 4.2 assume. Robustness variant: Dale's law (`SPIRES_EI_PER_NEURON`, `ei_ratio = 0.8`).
- `SPIRES_SYNAPSE_SIMPLE`, sparse backend, `SPIRES_PLASTICITY_NONE`. The theory assumes both (Sec. 9, "Assumed settings").
- `num_inputs = 1`. Readouts are trained offline, so `num_outputs` does not matter.

The document says Stage 2 should use "the model and normalization of Mastin et al." Their paper does not publish the parameters or the across-α normalization behind its Figs. 2–3; the only concrete configuration is SPIRES's `examples/spoken_digit_recognition` (Δt = 0.1, $\tau_m = 20$, `T_mem = 10`, bias $b(\alpha) = 0.057 + 0.986\,e^{-7.083\alpha}$, N = 400, scale-free, `ei_ratio = 0.8`). **Decided 2026-11-09: the user chose this plan's baseline, not Mastin's.**

### 5.2 Input

Use $u_n = \bar u + \sigma_u \xi_n$, with $\xi_n$ i.i.d. N(0, 1) from a seeded generator owned by the harness, separate from the reservoir seed. There are two reasons for i.i.d. input:
- the memory-capacity result `eq:dmcsum` assumes it;
- its fluctuations smooth the f–I curve.

Together with `input_strength` and $b$, the values of $\bar u$ and $\sigma_u$ set the operating point.

### 5.3 Calibrating the operating regime (proposed targets)

There are three regimes, defined by $g\tau_m$ with $g = \rho(W\,\mathrm{diag}(\gamma))$:
- R1: about 0.5, strongly damped;
- R2: about 0.8;
- R3: about 0.95, near critical.

In every regime, aim for at least 70% of neurons active ($r_j \ge 10^{-3}$) and active-neuron rates of 0.02–0.15 spikes per step.

Procedure:
1. Run the golden run.
2. Measure γ (Section 5.9) and compute $g$.
3. Multiply `spectral_radius` by target/actual.
4. Repeat until within 5%. Changing $W$ changes γ, so expect 2–4 rounds.

Calibrate each α separately, because the rheobase depends on α through $G_{\mathrm{DC}}$. Save every final configuration in `experiments/`. Stay out of the chaotic regime: the theory assumes the input-driven, echo-state regime (Sec. 4.3).

### 5.4 Washout and stationarity

- Discard the first $T_{\mathrm{wash}} \ge \max(10L,\ 5000)$ steps (proposed).
- Measure the operating point over $T_{\mathrm{meas}} \ge 2 \times 10^5$ steps. The supplement found that windowed regression needs about that much to get within 5%.
- Check stationarity: each neuron's rate and mean $V^f$ in the two halves of the measurement window should agree within 3 batch-means standard errors.
- Check asynchrony: the synchrony index $\chi^2 = \mathrm{Var}(\text{population-mean spike train}) / \text{mean}_i \mathrm{Var}(s_i)$ should be ≪ 1. Section 8 of the document assumes a stationary asynchronous state.

### 5.5 Golden and faulty runs

- Build the golden reservoir $R_g$ and the faulty one $R_f$ from the same config and seed, so their weights are identical, and drive both with the same input.
- Either step both from step 0 (H2 checks that they agree) or fork $R_f$ from $R_g$ at $n_0$ with A4.
- Inject the fault into $R_f$ between steps $n_0$ and $n_0 + 1$.

**Step convention.** $t_f = n_0 + 1$ is the first step whose update sees the fault: the survivors' input there lacks $W_{:,j}\, s_{j,n_0}$. Then:
- $\delta_n = 0$ exactly for $n \le n_0$;
- time since the fault is $m = n - n_0$, so $m = 1$ at $t_f$;
- record from $n_0 - 100$ to $n_0 + T_{\mathrm{post}}$.

$\delta_n = V^{f\prime}_n - V^f_n$ on the survivors, using each run's own free potential.

### 5.6 Shadow quantities (computed online by the harness)

For each neuron in each reservoir, the harness keeps up to three kinds of extra neuron copies, all built with SPIRES's own neuron code:

- **Free potential $V^f$.** A FLIF_GL neuron with the same parameters but $V_{\mathrm{th}} = +\infty$, fed each step with $I_{i,n}$ from A1. It never spikes, so its $V$ is exactly $V^f$ (`eq:vfree`), computed with the same arithmetic as SPIRES. The faulty run's shadows are fed the faulty run's own input.
- **Replay copies (operating-point runs, golden only).** The same parameters as the real neuron, fed $I_{j,n} \pm h$, plus $\pm h/2$ and $\pm 2h$ for the step-size check. These give the f–I slope by `eq:fI`.
- **Membrane-filtered spike train $z_j$ (Sec. 6.4).** A copy with $V_{\mathrm{th}} = \infty$ and $V_{\mathrm{rest}} = b = 0$, fed $s_{j,n-1}$.

Failed neurons get no shadow updates.

**HiL compatibility.** Write the analysis so that $V^f$ can also be rebuilt offline from logged spikes as $I_n = W s_{n-1} + W^{\mathrm{in}} u_n$, then passed through `eq:vfree`. This is not bit-exact but is adequate. The HiL rig will log spikes and $V$, not $I$.

### 5.7 Trials, averaging, and microscopic divergence

A fault can shift the timing of individual spikes, and such shifts can spread. The golden and faulty spike trains may then decorrelate even while mean rates barely move. The linear theory predicts δ given the input; it does not contain this divergence. Two consequences:

- **Mean-based tests (P1, P3, P4) use the trial average ⟨δ(t)⟩** over K trials. A trial is either a fresh input seed (with its own washout) or a different fault time in one long golden run (forked with A4, with fault times spaced more than $T_{\mathrm{post}}$ apart).
- **Measure the divergence.** With $\delta^{\mathrm{lin}}$ the per-trial linear prediction (Section 5.8),
  $D(m) = \mathbb{E}\lVert \delta_{n_0+m} - \delta^{\mathrm{lin}}_{n_0+m}\rVert^2 \,/\, \big(2\sum_i \mathrm{Var}(V^f_i)\big)$.
  $D \approx 1$ means the two runs are fully decorrelated.

Choose K so that the standard error of ⟨δ⟩ is at most $\varepsilon\lVert\delta^*\rVert/3$ at the ε used for recovery times. Start with K = 50 and adjust.

### 5.8 Linear predictions

Always compute predictions by running the discrete linear recursion with the simulation's own Δt, L and $c_k$. The continuous Mittag-Leffler forms (`eq:conv`, `eq:step`, `eq:pulse`) are asymptotic approximations of that recursion; Phase 1 tests them separately.

For a fault on neuron *j*, restrict to the survivors:

$$\delta_n = \Delta t^\alpha\left(A'\,\delta_{n-1} - q_j\,\varphi_{n-1}\right) - \sum_{k=1}^{L} c_k\,\delta_{n-k}, \qquad \delta_n = 0 \text{ for } n \le n_0,$$

- $A'$ and $q_j$ come from golden-run measurements (Sec. 2.1 of the document).
- $\varphi = s_j$, the golden spike train, gives the per-trial prediction.
- $\varphi = r_j$, a constant, gives the mean prediction.
- The steady state is the truncated form of `eq:dstar`, $\delta^*_L = (A' - \varepsilon_L/\Delta t^\alpha\,\mathrm{Id})^{-1} q_j r_j$.

**F-out needs no separate prediction.** In the linear model, column *j* of $\tilde W$ is zero under both F-out and F-all, so the survivors see the same forcing and nothing from *j*. In SPIRES their trajectories are even bitwise identical (H8). The channel split of `eq:error` can therefore be computed from F-all runs alone: direct channel $= -w_j x_j$ (golden), propagated channel $= e + w_j x_j$. An F-out run is needed only to study neuron *j*'s own response. This sharpens the document's plan, which says to separate the channels by running F-out.

### 5.9 Measuring γ

- **Primary: replay central difference** (`eq:fI` and the paragraph after it).
  - Use $h = 0.2\,\sigma_{I,j}$, where $\sigma_{I,j}$ is the standard deviation of $I_{j,n}$. In the supplement, $h = 0.02$ at σ = 0.1 worked.
  - Accept γ when $h/2$, $h$ and $2h$ agree within 10%; otherwise flag the neuron.
  - The ± replays share the same input fluctuations, so their difference has far less variance than two independent runs would.
- **Check: windowed regression.** Regress 1000-step window means of $s_j$ on those of $V^f_j$; 100–300-step windows suffice at α ≥ 0.9. Never regress step by step: that measures the fast gain, which is about 5× too large at α = 0.5.
- **Silent neurons near threshold** keep their small nonzero γ. Do not zero it.

### 5.10 Recovery time

- **Relative distance.** $e(m) = \lVert\langle\delta_{n_0+m}\rangle - \delta^*\rVert / \lVert\delta^*\rVert$, where $\delta^*$ is the mean over a late window and $T_{\mathrm{post}} \ge 5\,T_{\mathrm{cap}}$.
- **Recovery time.** $T_\varepsilon$ is the smallest $m$ such that $e(m') \le \varepsilon$ for every later $m'$ in the window. The forcing first acts at $m = 1$. Appendix A gives reference values in this convention.
- **The cap, generalized from 1% to ε:**
  $T_\varepsilon \lesssim \min\big(T^{\mathrm{pow}}_\varepsilon,\ \ln(1/\varepsilon)/\lvert\ln z^*\rvert\big)$, with $T^{\mathrm{pow}}_\varepsilon = (\varepsilon\lvert\lambda\rvert\Gamma(1-\alpha))^{-1/\alpha}$ from `eq:Teps`.
  - Use ε = 1% where the noise floor allows, and otherwise 5%; report which.
  - λ is the real eigenvalue of $A'$ closest to 0. If the slowest mode is complex, report that separately: `eq:Tcap` is derived for real modes.
- **Finding z\*.** $z^*$ is the largest root in (0, 1) of $C_L(z) - \Delta t^\alpha\lambda/z$, with $C_L(z) = \sum_{k=0}^L c_k z^{-k}$. Find it by scanning down from $z = 1$ and bisecting. Do not use polynomial root finders on degree-L polynomials; they are ill-conditioned.

### 5.11 Time resolution

The user worries that Δt = 1 is too coarse. RS1 checks this. The facts it rests on:

- **Δt is not a separate setting in SPIRES.** For FLIF_GL with SIMPLE synapses, SPIRES at `dt` = h is the same model as SPIRES at `dt = 1` with the parameters below and each input value held for 1/h calls to `spires_step`. This was checked on 2026-11-09: 200 neurons, 2000 inputs, h = 0.1, α = 0.5; V agreed to 7×10⁻¹⁶ with no reset mismatches.

  | At step h | Same model at `dt = 1` |
  |---|---|
  | $\tau_m$ | $\tau_m / h^\alpha$ |
  | $b$, `input_strength`, `spectral_radius` | each × $h^\alpha$ |
  | `T_mem`, $t_{\mathrm{ref}}$ | each ÷ h |
  | input held for 1/h micro-steps | harness passes each $u_n$ 1/h times |

  So the resolution is set by $\tau_m$ in steps, not by `dt`. Mastin et al.'s Δt = 0.1, $\tau_m = 20$ is $\tau_m = 20 \cdot 10^\alpha$ steps.
- **Always run SPIRES at `dt = 1`; apply h in the harness.** Make h a config parameter (default 1) that applies the mapping above and holds each input value. Do not use SPIRES's `dt` < 1, for three reasons:
  1. `spires_read_spike_state` returns only the last micro-step's spikes. At `dt = 0.1` it hid 89% of spikes. `V` and the A1 input log are likewise visible only at the end of each `spires_step`. The theory's step is the micro-step, so Sections 5.5–5.8 and H2–H8 need every one.
  2. The refractory clock adds up `dt`, so rounding error accumulates. At `dt = 0.1`, $t_{\mathrm{ref}} = 2$ gives 19 held steps instead of 20; 31 of the 51 values from 0 to 5 are one step short. Steps that are powers of two (0.5, 0.25) are exact.
  3. The 20000-step buffer cap covers only 2000 time units at `dt = 0.1`.
- **What changes with h.** $g\tau_m$ is unchanged by the mapping, so the regime targets of Section 5.3 still apply. Per-step quantities scale with h: rates, γ, and the activity thresholds of Section 5.3 (state those per unit time, $r/h$). Durations in steps scale with 1/h. Potentials, including δ*, are unchanged. Compare across h in time units.
- **Cost.** About $1/h^2$ per unit of simulated time: 1/h updates per input, and L grows as 1/h. That is 4× at h = 1/2 and 16× at h = 1/4. Use powers of two for h.
- **Discretization error.** This is the error of the step-h update against the continuous equation $D^\alpha x = -x/\tau_m + 1$ (zero start, full history, $\tau_m = 10$). It is the largest error over t = 1–100, as a fraction of the steady state. The reference solution is the Richardson extrapolation of h = 0.02 and 0.01 (computed 2026-11-09):

  | α | $\tau_m^{1/\alpha}$ | h = 1 | 0.5 | 0.2 | 0.1 |
  |---|---|---|---|---|---|
  | 0.3 | 2154 | 0.20% | 0.22% | 0.10% | 0.05% |
  | 0.5 | 100 | 0.35% | 0.25% | 0.11% | 0.06% |
  | 0.7 | 27 | 0.56% | 0.28% | 0.11% | 0.05% |
  | 0.9 | 13 | 1.4% | 0.66% | 0.26% | 0.13% |
  | 1.0 | 10 | 1.9% | 0.94% | 0.37% | 0.18% |

  α = 1 is the coarsest case, at 10 steps per time constant. The predictions of Section 5.8 run the same discrete update as SPIRES, so this error is shared by theory and simulation. It matters only for the continuous Mittag-Leffler forms, claims about a continuous-time neuron, and matching hardware.
- **Hardware.** The FPGA also works in steps and folds Δt into its constants (Mastin et al., Fig. 9 caption). For HiL comparisons, use the hardware's $\tau_m$ and L in steps at h = 1. Keep both as config variables; they are not known yet.

## 6. Test catalogue

### Phase 0: harness validation (all must)

Run H5 and H6 first: they need no SPIRES changes.

- **H0 (additions are opt-in).** Build a reservoir from one config and seed with the unmodified library and with the modified one. Compare $W$, $W_{\mathrm{in}}$ and 1000 steps of spikes and $V$. Pass: bitwise identical.
- **H1 (determinism).** Run twice with the same config, seed and input. Pass: bitwise-identical $s$, $V$ and $I$ over $10^4$ steps. Repeat with `OMP_NUM_THREADS` 1 and 4; if they differ, run single-threaded and record the fact. Record the throughput here.
- **H2 (no difference before the fault).** In lockstep runs, spikes and $V^f$ are identical for $n \le n_0$, and the first difference appears at $n \ge t_f$.
- **H3 (replay identity).** A replay copy at Δ = 0, fed the logged $I_{j,n}$, reproduces $s_{j,n}$ bitwise for every *j* and *n*. This is the "by construction" claim after `eq:fI`.
- **H4 (reset identity, Sec. 9).** Check $V_{j,n} = V^f_{j,n} - \sum_{m\le n}\eta_{n-m}\kappa_{j,m}$, using:
  - the reset kernel: $\eta_0 = 1$, $\eta_n = -(\Delta t^\alpha/\tau_m)\eta_{n-1} - \sum_{k=1}^L c_k\eta_{n-k}$;
  - $\kappa_{j,m}$ = (value the update would have produced) $- V_{\mathrm{reset}}$ on reset or held steps, and zero otherwise. Rebuild the would-be values from the recorded $V$, which is what the history holds, and the recorded $I$.

  Run with $t_{\mathrm{ref}} = 0$ and with $t_{\mathrm{ref}} = 2$. Pass: maximum residual ≤ $10^{-9}\max\lvert V^f\rvert$. (One neuron gave $10^{-16}$.)
- **H5 (single-neuron reference).** Drive a standalone SPIRES FLIF_GL neuron with $I_n = \mu + \sigma\xi_n$. Use α = 0.5, L = 64 (`T_mem = 65`), $\tau_m = 10$, $V_{\mathrm{th}} = 1$, $V_{\mathrm{reset}} = V_{\mathrm{rest}} = b = t_{\mathrm{ref}} = 0$, μ = 0.22, σ = 0.1. Also run α = 1 at μ = 0.12.
  - Compare with `linearization_supplement_sim`. Its `data/` folder is not committed; `./generate.sh` regenerates `numbers.txt` in a few minutes. Reference values are in Appendix A.
  - SPIRES's update and `neuron.c` do the same floating-point operations in the same order. If you reuse `neuron.c`'s xorshift generator, seed and Box–Muller transform, the spike trains should match bitwise. If they don't, check for FMA contraction.
  - Otherwise, pass: statistical agreement within 3%.
- **H6 (scalar step response).** Drive a SPIRES neuron with $V_{\mathrm{th}} = +\infty$ with constant input 1, $V_{\mathrm{rest}} = b = 0$, $\tau_m = 10$. Pass:
  - it matches the harness's reference recursion to $10^{-12}$;
  - it settles at $G_{\mathrm{DC}}$;
  - $T_{1\%}$ equals the Appendix A values exactly.
- **H7 (fork identity, A4).** Fork at $n_0$, then step both reservoirs with the same input and no fault. Pass: bitwise identical for $10^4$ steps.
- **H8 (fault variants, A3).** Pass if all of the following hold:
  - **F-out vs F-all:** the survivors' $V$, $s$ and $I$ are bitwise identical when the same neuron is faulted at the same $n_0$.
  - **F-out:** neuron *j* keeps spiking, and every logged $I'_i$ equals $\sum_{k\ne j}W_{ik}s'_{k,n-1} + (W^{\mathrm{in}}u_n)_i$ to rounding.
  - **F-in:** $I'_j = 0$ exactly.
  - **Undo:** restores the weight snapshot bitwise.

### Phase 1: the linear FOR (harness code, not SPIRES)

SPIRES couples neurons through spikes, so it cannot run the linear FOR. Implement `eq:linfor` directly: dense $A$, $B$, β, and a GL ring buffer. It has two uses:
- synthetic networks with controlled spectra, to test the closed forms (this phase);
- SPIRES-derived $A$, $B$, β, to produce the predictions used in Phases 2–6.

The document's Table `tab:exponents`, Table `tab:mc` and Figure `fig:recovery` were produced by code that is not in the repository. Reproducing them here doubles as a check on the new code.

- **LF1 (steady state and α-independence, P4; must).**
  - Setup: Gaussian $\tilde W$ with entry variance $g^2/N$, N = 100, $g\tau_m$ ∈ {0.5, 0.8}, α over the full grid, L ∈ {64, 1024, 19999}. Apply a constant forcing $-q_j r_j$ and run to convergence.
  - Pass: the steady state matches the truncated `eq:dstar` to $10^{-8}$ relative.
  - Report: a table showing that the untruncated form $A'^{-1}q_j r_j$ is α-independent and how far the truncated one moves with α through $\varepsilon_L$.
- **LF2 (P1 exponent; must).**
  - Reproduce `tab:exponents`: N = 100, Gaussian coupling with $g\tau_m = 0.8$, $\tau_m = 2$, L = 6000, F-all at step 3000. Fit the log–log slope of $d\delta/dt$ from 300 to 2500 steps after the fault, projected onto the left eigenvector of the slowest real mode of $A'$; also report $\lVert d\delta/dt\rVert$.
  - Use at least 10 network seeds, and add α = 0.5, 0.7, 0.9.
  - Check the break: at L = 500, the decay should look straight on log–log axes before about L and straight on semi-log axes after it.
  - Pass (proposed): $\lvert\text{fit} - (-1-\alpha)\rvert \le 0.1$ for α ≥ 0.6. α = 0.4 is expected to miss, because the fit window starts before $\lvert\lambda\rvert^{-1/\alpha}$ (Sec. 3.4); report it without a verdict.
- **LF3 (P2 pulse; must).**
  - Same networks. Apply a pulse forcing $-q_j s_j$ for 20 steps, the transient output mask in linear form, and fit the tail against $t^{-1-\alpha}$.
  - Pass: exponent within ±0.1 for α ≥ 0.6, and the tail has the sign of δ* (remark after `eq:pulse`).
- **LF4 (P3 recovery cap; must).**
  - Scalar: reproduce `fig:recovery` ($\tau_m = 10$; L ∈ {64, 256, 1024}; α from 0.3 to 1.0 in steps of 0.05), then repeat at $\tau_m = 100$.
  - Networks: N = 100, $g\tau_m$ ∈ {0.5, 0.8}. Compare $T_{1\%}$ of the mean response with `eq:Tcap`.
  - Pass:
    - the figure's values are reproduced exactly in the Appendix A convention;
    - $1 \le T_{\mathrm{cap}}/T_{1\%} \le 1.7$ everywhere, with one step of slack (at α = 1, $T_{\mathrm{cap}} = 43.7$ against 44);
    - at L = 64, $\tau_m = 10$, the curve peaks at an interior α.
- **LF5 (P5 memory capacity; must).** Compute MC analytically from impulse responses, so there is no sampling noise and no lag window:
  - $h_k$: the response to a unit impulse in $u$ at time 0;
  - $C = \sum_k h_k h_k^\top + (\sigma_n^2/\sigma_u^2)\sum_k G_k G_k^\top$, where $G_k$ is the matrix impulse response to state noise;
  - $MC_k = h_k^\top C^{-1} h_k$;
  - sum k until the terms converge.

  The document does not say where its state noise enters. Add it inside the parentheses of `eq:linfor` and record that convention.

  Setup: the `tab:mc` configuration ($\tau_m = 4$, L = 400, $g\tau_m = 0.7$), N ∈ {10, 50}, 50 networks per α ∈ {0.5, 0.7, 1.0}.

  Pass:
  - **noise-free:** total loss 1 ± 0.02;
  - **readout-only loss:** equals the sum of `eq:dmc` and is ≤ 1 (`eq:dmcsum`), with and without noise.

  Report with noise σ = $10^{-3}$:
  - the whole-network loss, which the document does not prove is ≤ 1 (Section 9, item 6);
  - the ratio of propagated to readout loss against α (the document says 1.3–3.6, growing as α falls).

  As a cross-check, sampled MC with 300 lags should show the low-α shortfall the document describes (0.79 at α = 0.5).
- **LF6 (P7 spectral radius; must).**
  - Matrices: Gaussian $\tilde W$, and SPIRES-style sparse matrices (uniform magnitudes, random signs, connectivity 0.1), with N ∈ {200, 1000}.
  - Delete a random fraction p ∈ {0, 0.1, …, 0.5} of neurons and compare $\rho$ with $g\sqrt{1-p}$ over 10 seeds.
  - Repeat with heterogeneous γ, drawn from the Phase 2 distribution, and check $g^2 = N_{\mathrm{act}}\sigma_W^2\langle\gamma_j^2\rangle$ (Aljadeff et al.).
  - Pass: within 5% at N = 1000.
- **LF7 (eigenvalue perturbation; should).** Treat a single deletion as zeroing row and column *j*, which keeps the matrix N × N.
  - Compare the first-order shifts from `eq:bauerfike` with the exact ones.
  - Verify Bauer–Fike in its correct form: every eigenvalue of the perturbed matrix lies within $\kappa(U)\lVert\Delta A\rVert$ of some unperturbed eigenvalue. The document states the bound per eigenvalue (Section 9, item 5).
- **LF8 (discrete-time stability; could).** Map the region of the complex λ-plane where the explicit scalar GL recursion with Δt = 1 stays bounded. Compare it with Matignon's continuous-time sector $\lvert\arg\lambda\rvert > \alpha\pi/2$. This is a limitation listed in Sec. 8 of the document.

### Phase 2: operating point and linearization in SPIRES

- **OP1 (calibration; must).** Section 5.3, for each (α, L, regime). Output: one config file per combination.
- **OP2 (operating point; must).** Measure $r_j$, $\bar I_j$, $\bar V_j$, $\sigma_{I,j}$ and $\gamma_j$ (replay at h, h/2 and 2h, plus windowed regression).
  - **Mean input:** $\bar I_j = \sum_k W_{jk}r_k + (W^{\mathrm{in}}\bar u)_j$. This holds exactly for time averages over matched windows (with the one-step spike delay), apart from edge terms. Pass: ≤ $10^{-6}$ relative after the edges are accounted for.
  - **Mean free potential:** $\bar V_j = G_{\mathrm{DC}}(V_{\mathrm{rest}}/\tau_m + \bar I_j + b)$. This checks $G_{\mathrm{DC}}$, including $\varepsilon_L$, inside the network. Pass: within 0.5%.
  - **γ:** replay and windowed regression agree. Pass (proposed): within 15% for at least 80% of active neurons; report the scatter.
  - Report the step-size stability across h/2, h and 2h.
- **OP3 (stationarity and asynchrony; must).** Section 5.4.
- **OP4 (mean free potential of active neurons; should).**
  - Plot a histogram of $\bar V_j - V_{\mathrm{th}}$ for neurons with $r_j > 0$.
  - Section 6.1 of the document says active neurons have $\bar V$ above $V_{\mathrm{th}}$. Fluctuation-driven firing ($r_j > 0$ with $\bar V_j < V_{\mathrm{th}}$) would contradict that.
  - Report the fraction of such neurons. This is a known open issue.
- **OP5 (linear FOR against SPIRES; must; characterization).**
  - Drive the linear FOR, built from OP2's $A$, $B$ and β, with the same $u$, and compare $x^{\mathrm{lin}}$ with $V^f$.
  - The means should agree: $\bar V$ is a fixed point of the linear model by construction, so this is a consistency check.
  - For the fluctuations, compare per neuron:
    - variance ratio;
    - coherence;
    - transfer gain against frequency.

    Summarize at periods ≥ 1000, 100 and 10 steps.
  - Expected: the linear model underestimates fluctuations at high frequency, because of the frequency-dependent gain. Report the period at which the variance ratio crosses 2.
- **OP6 (in-situ gain against frequency; should).**
  - Add $a\sin(2\pi n/P)$, with $a \approx 0.1\,\sigma_{I,j}$, to the recorded input of a replay copy.
  - Gain = (spike modulation) / ($V^f$ modulation) at period P, as in `neuron.c`'s `sine` mode. Use P ∈ {10, 30, 100, 300, 1000, 3000}.
  - Report gain/$\gamma_j$ against α, and compare with the supplement's Figure 3: for one α = 0.5 neuron it was 2× at P = 100 and 7× at P = 10.

### Phase 3: single-neuron faults in SPIRES

**Fault set** for each (α, L, regime):
- 20 random active neurons;
- the 5 neurons with the largest $\lVert W_{:,j}\rVert r_j$;
- 5 silent neurons near the rheobase.

Use K trials per fault (Section 5.7).

- **SF1 (dose-response; should; run first).**
  - Scale *j*'s outgoing column by $(1-\varepsilon)$, ε ∈ {0.1, 0.25, 0.5, 1}. In the linear regime ⟨δ*⟩/ε is constant.
  - Classify a fault as **linear-regime** if $\lvert\delta^*(1)\,/\,(\delta^*(0.1)/0.1) - 1\rvert \le 0.1$ (proposed). SF2 uses this classification.
- **SF2 (mean shift δ*, P4; must).**
  - Compare the measured δ* with `eq:dstar` (truncated form), using each α's own measured $r$ and $A'$. Also compare with the untruncated form.
  - Pass (proposed):
    - median relative error ≤ 20% over linear-regime faults;
    - after the $\varepsilon_L$ correction, the residual shows no α trend (the 95% CI of its slope against α includes 0).
  - Without the correction, a trend is expected at L = 64. Report by regime.
- **SF3 (relaxation shape, P1; must).**
  - Compare ⟨δ(t)⟩ with the linear mean prediction over the whole window, as $\lVert\langle\delta\rangle - \delta^{\mathrm{lin}}\rVert/\lVert\delta^*\rVert$ against time.
  - Fit the power-law slope of $d\langle\delta\rangle/dt$ over $[\lvert\lambda_{\mathrm{slow}}\rvert^{-1/\alpha}, L/2]$, where that window is non-empty, and look for the break near L.
  - A usable window needs long buffers (4096–8192) and is practical mainly for α ≥ 0.6 in regime R1. In R1 the slowest real mode has $\lvert\lambda\rvert \approx 0.05$, so at α = 0.6 the window starts at about 150 steps. At α = 0.3 and $\lvert\lambda\rvert = 0.1$ it starts at about 2150 steps, and the asymptotic regime ($\lvert\lambda\rvert t^\alpha \gg 1$) is barely reached before the 20000-step buffer cap. Report low-α fits, but don't give them a verdict.
  - Pass (proposed): exponent within ±0.15; curve error ≤ 20% of $\lVert\delta^*\rVert$ after $\lvert\lambda\rvert^{-1/\alpha}$.
- **SF4 (recovery time, P3; must).**
  - Measure $T_\varepsilon$ of ⟨δ⟩ over the α grid × L ∈ {64, 256, 1024} at $\tau_m = 10$, and at the hardware's $\tau_m$ if the user supplies it.
  - Compare with the linear-recursion $T_\varepsilon$ and with $T_{\mathrm{cap}}$ (Section 5.10).
  - Pass: $T_\varepsilon \le \lceil T_{\mathrm{cap}}\rceil + 1$, and the curve is not monotone in α at L = 64. P3's stated falsifier is a monotone curve.
- **SF5 (transient fault, P2; must).**
  - Primary: the transient output mask (A3), d ∈ {5, 20}. Fit the tail of ⟨δ⟩ against $t^{-1-\alpha}$; its sign should match δ*.
  - Secondary: a transient F-all through `spires_fault_neuron` / `spires_restore_neuron`. Report how it differs, given the history gap (Section 3.3, item 6).
  - The signal is small, so expect to need large K.
  - Pass (proposed): exponent within ±0.15 for α ≥ 0.6.
- **SF6 (per-trial response and divergence; must; characterization).**
  - Compare per-trial δ with the linear prediction driven by the golden $s_j$: fraction of variance explained, against time and by frequency band.
  - Track the divergence D(m) from Section 5.7.
  - This shows whether single runs can be compared with theory or only averages can, which matters for planning the HiL work.
- **SF7 (channels; should).**
  - Train a fixed readout offline on golden states for delayed recall of $u_{n-k}$, k ∈ {1, 5, 10}.
  - For F-all, split the output error into direct and propagated parts (`eq:error`; Section 5.8). Report each part's variance and the cross term, which can be negative.
  - Compare each part with its linear prediction.
  - Do this twice: with the readout on $V^f$ (the theory's state) and on the post-reset $V$ (SPIRES's readout).
  - Sec. 9 of the document predicts how the post-reset readout state differs: the filter $1 - \bar\kappa_j\gamma_j\eta(z)$ and the mean offset.
- **SF8 (the deafened neuron keeps firing, Sec. 6.3; should).**
  - Apply F-in and track neuron *j*'s rate in windows after the fault.
  - Expect an echo that fades as a power law, capped by L, then the bias-only rate:
    - 0 if $b$ is below the bias rheobase $V_{\mathrm{th}}/G_{\mathrm{DC}} - V_{\mathrm{rest}}/\tau_m$;
    - otherwise regular periodic firing.

    With zero input the neuron is deterministic, so its final rate must equal that of a standalone noiseless neuron with input 0.
  - When $b$ exceeds the rheobase, look for a narrowband peak in the downstream neurons' $V^f$ spectra and in the output error.

### Resolution check (after Phase 3)

- **RS1 (time resolution; must, requested by the user).** RS1 checks that the Δt = 1 step is fine enough: no verdict in Phases 2–3 should come from discretization error. Section 5.11 has the mapping and the reasons. The test has two parts.
  - **Part A (scalar; no SPIRES; can run with Phase 1).**
    - Reproduce the discretization-error table of Section 5.11, extended to h = 1/4 and 1/8.
    - Pass: the table is reproduced to two significant figures, and the error roughly halves with h (first-order convergence).
  - **Part B (network).**
    - Setup:
      - Repeat OP2, SF2 and SF4 with h ∈ {1, 1/2, 1/4}, at α ∈ {0.5, 0.8, 1.0}, regime R2, and L = 256 at h = 1 (so L = 256/h).
      - Use the same reservoir seed, input sequence and faults at every h. Faults: 10 random active neurons from the Phase 3 fault set.
      - Start from the h = 1 calibration mapped by Section 5.11, with no recalibration. Measure $g\tau_m$ at each h. If it moves more than 5% from target, report the move, then recalibrate before comparing.
    - Compare in time units:
      - rates as $r/h$;
      - γ as $\gamma/h$;
      - $T_\varepsilon$ as $h\,T_\varepsilon$;
      - δ* as is.

      For each quantity X, report the changes $X(1)-X(\tfrac12)$ and $X(\tfrac12)-X(\tfrac14)$. Also report the extrapolated $X(0) \approx 2X(\tfrac12) - X(1)$, and the h = 1 error relative to it. Spiking makes convergence uneven, so report a ratio of successive changes far from 2 rather than forcing the extrapolation.
    - Pass (proposed):
      - every OP2, SF2 and SF4 verdict is the same at all three h;
      - the median relative change from h = 1 to h = 1/4 is at most 10% for δ*, for $T_\varepsilon$ in time units, and for γ.
    - If a verdict changes, rerun that test throughout at h = 1/2, report both, and flag it in `RESULTS.md`.
    - Cost: about 4× (h = 1/2) and 16× (h = 1/4) the matching h = 1 runs, from Section 5.11. Keep K as in Phase 3.

### Phase 4: information measures and vulnerability

- **IV1 (MC in SPIRES; must).**
  - With i.i.d. $u$, train ridge readouts for lags k = 1…K, with K ≥ 300 and more at low α. Train on golden states after the washout, in the harness, not with `spires_train_ridge`. Evaluate on held-out data.
  - MC = $\sum_k R^2_k$. Choose and document a finite-sample bias correction: subtract the null $R^2$ from shuffled targets, or use a significance threshold. With N regressors, each lag carries a bias of about N/T.
  - States: $V^f$ and the post-reset $V$.
  - For each fault:
    - **readout-only loss:** drop column *j* and retrain. Compare with `eq:dmc` computed from the golden covariance; they should agree up to the ridge term.
    - **whole-network loss:** retrain on the faulty run.
  - Report the losses and the propagated/readout ratio against α.
- **IV2 (vulnerability ranking, P6; must).**
  - Fault every neuron (F-all), or at least 100 random neurons plus the extremes of each score. Start at α ∈ {0.5, 0.8, 1.0} in regime R2.
  - Scores, from the golden run only (Sec. 6.4):

    | Score | Formula |
    |---|---|
    | S1 | $\lvert w_j\rvert\,\mathrm{std}(x_j)$ |
    | S2 | $\beta_j^2\,\mathrm{Var}(x_j \mid x_{-j})$ |
    | S3 | $\lVert W_{:,j}\rVert\, r_j$ |
    | S4 | $\lVert W_{:,j}\rVert\,\mathrm{std}(z_j)$ |
    | S5 | number of postsynaptic neurons whose mean input lies within $\lvert W_{ij}r_j\rvert$ of the rheobase |

  - Measured losses:

    | Loss | What is measured |
    |---|---|
    | L1 | increase in output MSE, readout fixed |
    | L2 | whole-network ΔMC |
    | L3 | $\lVert\delta^*\rVert$ |
    | L4 | RMS of $\delta - \langle\delta\rangle$ over the survivors |
    | L5 | number of switched neurons (SP2) |

  - Primary pairs: S1–L1, S2–L2, S3–L3, S4–L4, S5–L5. Compute Spearman ρ with bootstrap 95% CIs.
  - Pass: ρ > 0 with a CI that excludes 0. The document's falsifier is "no correlation".
  - The document weights S3 and S4 "by the slow-mode components of $A'$" without defining that. Compute the unweighted scores, plus a variant weighted by $\lVert P_{\mathrm{slow}}q_j\rVert$, where $P_{\mathrm{slow}}$ projects onto the eigenvectors of $A'$ with the smallest 10% of $\lvert\mathrm{Re}\,\lambda\rvert$. Report both.
- **IV3 (output-error power; should).** Compare the bias term of `eq:errpower`, $(w'^\top\delta^* - w_j\bar x_j)^2$, with the measured mean output error, and the fluctuation term with the measured fluctuation power.
- **IV4 (information transfer and AIS; blocked).** The Gaussian closed forms `eq:cmi` and `eq:ais` can be evaluated on $V^f$. The document says the estimator Mastin et al. used is unknown (Sec. 7.1, Sec. 8). Ask the user before implementing anything here. Note that `eq:ais` uses a one-step history, but the GL state is not Markov; use a history of length ≥ L, or report the bias.

### Phase 5: cumulative dropout

- **CD1 (P7; must).**
  - Apply random sequential F-all faults (`spires_generate_fault`) up to p = 0.5, in steps of 0.05, with N = 500.
  - At each p, run a new washout and re-measure γ on the damaged network. Compute $\rho(\tilde W_p)$ two ways: (a) with the original γ (pure deletion), and (b) with the re-measured γ.
  - Compare both with $g\sqrt{1-p}$. Expect (a) to match (as in LF6) and (b) to drift, because the operating point moves. `eq:geff` assumes fixed gains; that is an open issue.
- **CD2 (MC against p; should).** Spike-train fluctuations act as noise, so MC should fall with p (Sec. 4.2).
- **CD3 (AIS against p; blocked on IV4).** The hypothesis of Sec. 5.4.

### Phase 6: spiking-specific effects

- **SP1 (threshold crossings, Sec. 6.1; should).**
  - For every fault in Phases 3–4, predict which postsynaptic neurons switch.
  - For noise-driven neurons, use the replay curve: the predicted new rate is $f_i(\bar I_i - W_{ij}r_j)$. The replay definition allows this shift directly (Δ = $-W_{ij}r_j$).
  - A neuron is observed to switch if its steady-state rate crosses $10^{-3}$ spikes per step in either direction.
  - Report the confusion matrix.
- **SP2 (cascades, Sec. 6.2; must).**
  - Let S be the number of switched neurons per fault. Estimate $\hat m = 1 - 1/\mathbb{E}[1+S]$ for each α and regime.
  - Correlate S with the cascade-risk score S5.
  - Flag $\hat m \ge 0.5$.
- **SP3 (cascade timing; could).** Measure the time to reach 90% of the final switch count, against α. Sec. 6.2 predicts slower cascades at low α.

## 7. Code, data and reporting

Proposed layout (confirm the location with the user):

```
ms_research/simulations/dropout_verification/
  README.md        build and run instructions
  Makefile
  harness/         C: lockstep golden/faulty runner, shadow neurons, logging
                   (links libspires.a; includes spires-rl-1.0/src/neuron.h for shadows)
  linear/          linear FOR simulator
  analysis/        Python analysis (numerics only; no plotting)
  figures/         pgfplots .tex sources and the .dat files they plot
  experiments/     one config file per experiment and configuration
  results/         raw outputs (gitignored)
  RESULTS.md       one entry per test ID
```

**Tooling.** numpy and scipy are not installed system-wide (Python 3.14). Create a virtual environment in the simulation directory; it needs numpy and scipy, but not matplotlib (see Figures). If that is not possible, write the analysis in C. `gcc`, `make`, `latexmk` and `mutool` are available; `pdftoppm` and `pdfinfo` are not.

**Data.**
- Arrays as `.npy`: float64 for potentials, uint8 for spikes. The `.npy` header is easy to write from C.
- One metadata JSON per run, recording:
  - the full config and all seeds (reservoir, input, fault);
  - the git commit and dirty flag of SPIRES and of `ms_research`;
  - compiler flags, thread counts and wall time.
- Storage is about 160 MB per float64 array for N = 200 over $10^5$ steps. Keep raw data only around fault times, and accumulate operating-point statistics online.

**Figures.** Make every figure with pgfplots in LaTeX, not matplotlib. The user prefers how pgfplots figures look, and every figure in `neuron_dropout_FOR.tex` and `linearization_supplement.tex` is made this way.

How the existing figures were made:
- **One script makes all the data.** `linearization_supplement_sim/generate.sh` compiles `neuron.c` and runs one command per figure, each writing a small whitespace-separated `.dat` file of the plotted points. It also writes `numbers.txt`, which holds the values used for reference lines. Seeds are fixed, so rerunning the script reproduces the coordinates byte for byte. Follow the same pattern: every plotted curve must be regenerable from code in the repository by one script.
- **Coordinates are pasted into the document.** Each curve is an `\addplot coordinates {(x,y) ...}` block in the `.tex` file, so the documents compile without the simulation folder. Values are printed with fixed decimals (`%.4f`). Reference lines are separate plots drawn from the numbers in `numbers.txt`: a tangent line as a dashed `domain=a:b, samples=2` plot, and the γ levels and the rheobase as dashed or dotted lines.
- **One gap.** The recovery figure in the main document (`fig:recovery`) predates this workflow, and its generator is not in the repository yet.

Style: copy the axis options of the existing figures so new ones match.
- **Axis:** `width=0.92\textwidth, height=7cm`, `tick label style={font=\small}`, `label style={font=\small}`, `axis line style={gray!60}`, `grid=major`, `grid style={gray!15}`, and `\pgfplotsset{compat=1.18}`.
- **Legend:** `font=\small, draw=none, fill=white, fill opacity=0.85, text opacity=1`, placed inside the plot area.
- **Colors:** `blue!75!black` for the main measured curve, `gray` or `gray!70!black` for comparisons, and `red!75!black` dashed for theory and tangent lines.
- **Marks and lines:** thick lines; marks of 1.4–2 pt when points are sparse.
- **Axes for scaling plots:** `semilogyaxis` or `loglogaxis`, with points spaced logarithmically.
- **Theory against measurement:** prediction dashed, measurement solid with marks. Error bars go through `error bars/.cd, y dir=both, y explicit` with `(x,y) +- (0,e)` coordinates.

Workflow for the simulation results:
- **Working figures** (for `RESULTS.md`): one standalone `.tex` file per figure in `figures/` (`\documentclass{standalone}` with pgfplots), reading its data with `\addplot table {file.dat}`. Compile with `latexmk` and link the PDF.
- **Figures for the user's documents:** paste the coordinates into the document, as above. Only propose such a figure; the user decides what goes into the documents (ground rule 1).
- **Point counts:** keep plots to at most a few thousand points. pdfLaTeX runs out of memory on larger pgfplots data, so downsample first, or compile very large plots with `lualatex`.
- **Checking:** compile in a scratch directory. Don't redirect latexmk's console output to `<name>.out`, because that overwrites hyperref's bookmark file and breaks the next run. Render pages with `mutool draw -r 80 -o page%d.png file.pdf` and look at the images before reporting.

**`RESULTS.md`.** One entry per test ID, with:
- the date and configuration IDs;
- the outcome: pass, fail, inconclusive or characterization;
- the key numbers;
- links to data and figures;
- any discrepancy with the document, citing the LaTeX label.

Where a result would update a number in the document, say so explicitly. The user decides whether to change the document.

## 8. Deferred: fixed-point model and HiL

- **Fixed-point model (Stage 3 of the document's plan).** This needs the FPGA formats from the user:
  - state word width;
  - coefficient format (the document cites UQ0.16, which gives an effective history of 699 steps at α = 0.5 and 99 at α = 0.9; Sec. 8);
  - rounding mode.

  Implement it as a quantize-after-update option on `flif_gl` or as a new neuron type. Quantization noise acts as state noise, which pushes the MC loss below 1 (Sec. 5.1).
- **HiL (final milestone).** The rig logs $V$ and spikes. The analysis must therefore rebuild $V^f$ offline (Section 5.6). If SF6 shows fast divergence, it must rely on trial-averaged quantities, since single runs will not match the per-trial prediction.

## 9. Known issues in the theory document that affect testing

Do not fix these in the document; be aware of them when interpreting results.

1. **The gain depends on frequency** (Sec. 1.2, known gaps). γ is accurate only for periods of about 1000 steps or more at α = 0.5. Frequency-domain results and the information measures are accurate only at low frequencies.
2. **"Active neurons have $\bar V$ above $V_{\mathrm{th}}$"** (Sec. 6.1) ignores fluctuation-driven firing. Tested in OP4.
3. **`eq:ais` uses a one-step history**, but the GL state is not Markov.
4. **Notation clashes:**
   - $r_k$ (a cross-covariance, Sec. 5.1) vs $r_j$ (a rate);
   - $\beta_k$ (regression coefficients) vs β (the constant vector in `eq:linfor`);
   - $\kappa(U)$ (a condition number) vs $\kappa_{j,m}$ (reset sizes, Sec. 9).
5. **`eq:bauerfike` is stated per eigenvalue.** Bauer–Fike bounds the distance from each perturbed eigenvalue to the nearest unperturbed one. Tested in LF7.
6. **The total MC loss with noise is not proven ≤ 1.** Only the readout-only part is (`eq:dmcsum`). Measured in LF5.
7. **$g\sqrt{1-p}$ assumes the gains stay fixed.** Tested in CD1.
8. **The slow-mode weighting of the Sec. 6.4 scores is undefined.** IV2 computes it both ways.
9. **The prose says 537 steps** (τ_m = 100, L = 64, α = 0.9), while the counting convention of `fig:recovery` gives 538. This is a one-step convention difference, not an error.
10. **The α normalization (bias or input gain)** sets the distances to the rheobase and therefore the cascade statistics (Sec. 6.2). It matters for OP1.
11. **`eq:spikelin` may show an in-progress edit** (ground rule 3).

## 10. First-session checklist

1. Read the material listed in Section 0.
2. Questions for the user. Answered on 2026-11-06 and 2026-11-09:
   - **Commit the fault work first?** No. The user handles all source control (ground rule 4).
   - **Is the code location in Section 7 acceptable?** Yes.
   - **Match Mastin et al.?** No. Use this plan's baseline (Section 5.1), with time resolution checked by RS1 (Section 5.11).
   - **What are the hardware's $\tau_m$, L and Δt?** Unknown. Keep them as config variables, adjustable without recompiling.

   Still open: are the proposed thresholds acceptable, including RS1's?
3. Build SPIRES with the fault port (done 2026-11-06). Run H5 and H6 using standalone neurons.
4. Implement A1–A4 and pass H0–H8.
5. Run Phase 1 alongside the Phase 2 calibration (OP1); they are independent.
6. Then Phase 3 and RS1 Part B, followed by Phases 4–6. RS1 Part A can run with Phase 1.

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
| gain/γ at period 100 / 10 (α = 0.5) | about 2 / 7 |

**Scalar step response** (H6, LF4): $x_n = (-x_{n-1}/\tau_m + 1) - \sum_{k=1}^{L}c_k x_{n-k}$, Δt = 1, zero history. The forcing first acts at m = 1, and $T_{1\%}$ is the smallest m after which $\lvert x - x_\infty\rvert \le 0.01\lvert x_\infty\rvert$ holds for good. The $T_{\mathrm{cap}}$ column uses λ = −1/τ_m and ε = 1%. Values were computed for this plan; they match `fig:recovery`.

| $\tau_m$ | L | α | $\varepsilon_L$ | $G_{\mathrm{DC}}$ | $T_{1\%}$ | $z^*$ | $\ln 100/\lvert\ln z^*\rvert$ | $T_{\mathrm{cap}}$ |
|---|---|---|---|---|---|---|---|---|
| 10 | 64 | 0.3 | 0.2209 | 3.117 | 131 | 0.969021 | 146.3 | 146.3 |
| 10 | 64 | 0.5 | 0.0704 | 5.869 | 159 | 0.973609 | 172.2 | 172.2 |
| 10 | 64 | 0.7 | 0.0182 | 8.463 | 133 | 0.968388 | 143.4 | 143.4 |
| 10 | 64 | 1.0 | 0 | 10.000 | 44 | 0.900000 | 43.7 | 43.7 |
| 10 | 1024 | 0.5 | 0.0176 | 8.501 | 1268 | 0.996978 | 1521.4 | 1521.4 |
| 100 | 64 | 0.9 | 0.0025 | 80.079 | 538 | 0.991528 | 541.3 | 541.3 |

At α = 1, $z^* = 1 - \Delta t/\tau_m$ exactly; this is a quick check on the root finder.

## Appendix B. Formulas the harness needs

- **GL coefficients:** $c_0 = 1$, $c_k = c_{k-1}(1 - (\alpha+1)/k)$. The truncation leak is $\varepsilon_L = \sum_{k=0}^L c_k$, and $G_{\mathrm{DC}} = (1/\tau_m + \varepsilon_L/\Delta t^\alpha)^{-1}$.
- **Reset kernel** (Sec. 9): $\eta_0 = 1$, $\eta_n = -(\Delta t^\alpha/\tau_m)\eta_{n-1} - \sum_{k=1}^L c_k\eta_{n-k}$, so that $\eta(1) = G_{\mathrm{DC}}/\Delta t^\alpha$.
- **Linear FOR** (`eq:linfor`):
  - $x_n = \Delta t^\alpha(A x_{n-1} + B u_n + \beta) - \sum_{k=1}^L c_k x_{n-k}$;
  - $A = -\mathrm{Id}/\tau_m + W\mathrm{diag}(\gamma)$;
  - $\beta = (V_{\mathrm{rest}}/\tau_m + b)\mathbf 1 + W(r - \mathrm{diag}(\gamma)\bar V)$.

  Its stationary mean is $\bar V$ exactly.
- **Fault response:** the recursion in Section 5.8, with the steady state $\delta^*_L = (A' - \varepsilon_L/\Delta t^\alpha\,\mathrm{Id})^{-1}q_j r_j$.
- **Analytic memory capacity:** see LF5. In the noise-free case, $MC = \mathrm{tr}(C^{-1}S) = N$ when the lag sums converge.
- **Recovery cap:** see Section 5.10.
