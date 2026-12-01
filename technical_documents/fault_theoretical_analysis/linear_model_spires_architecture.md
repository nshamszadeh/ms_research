# Architecture: the linear FOR as a SPIRES neuron type (`FLIF_GL_LINEAR`)

Draft, 2026-11-19. Applies to `spires-rl-1.0`, branch `nshamsza/fault-simulations`: commit `811d1a0` plus your uncommitted `flif_gl_linear.{c,h}` and the `neuron.{c,h}` edits. Line numbers refer to that tree. Equations are cited by their label in `neuron_dropout_FOR.tex`.

## 1. Goal

Make SPIRES run the linear fractional-order reservoir of `eq:linfor`:

$$x_n = \Delta t^\alpha\big(A x_{n-1} + B u_n + \beta\big) - \sum_{k=1}^{L} c_k x_{n-k},\qquad A = -\tfrac{1}{\tau_m}\mathrm{Id} + W\,\mathrm{diag}(\gamma),$$
$$\beta = \big(\tfrac{V_{\mathrm{rest}}}{\tau_m} + b\big)\mathbf 1 + W\big(r - \mathrm{diag}(\gamma)\bar V\big).$$

It must be a neuron type, so that one config and seed give a spiking reservoir and a linear one with the same $W$, $W^{\mathrm{in}}$ and $W_{\mathrm{out}}$. The fault system, the readout and the training code then work on both without changes.

## 2. How a neuron's output reaches the rest of the network today

The network never reads a neuron's spike directly. `step_reservoir` ([reservoir.c:178](../../../spires-rl-1.0/src/reservoir.c#L178)) copies every neuron's output into a plain vector of doubles and hands that vector to the synapse layer:

1. **Before the micro-step loop** (line 210): `last_spikes[i] = failed ? 0 : get_neuron_spike(neuron i)`. This is the output from step n−1.
2. **Inside the loop:**
   - `synapse_prepare(&W, last_spikes, dt)` returns the vector the weights act on. For `SYNAPSE_SIMPLE` it returns `last_spikes` unchanged ([synapse.c:178](../../../spires-rl-1.0/src/synapse.c#L178)).
   - `synapse_row_dot(&W, i, ·)` is a plain weighted sum, `Σ_k W_ik x_k`: either `csr_row_dot` ([sparse.c:69](../../../spires-rl-1.0/src/sparse.c#L69)) or `cblas_ddot`. **Nothing in it assumes the entries are 0 or 1.**
   - `total_input = external + recurrent` goes to `update_neuron`.
   - `new_spikes[i] = get_neuron_spike(neuron i)` (line 226) becomes `last_spikes` for the next micro-step.
3. **Plasticity** (lines 234–236) also consumes `new_spikes`, and it does assume spikes.

**So the answer to "how do we output V instead of spikes":** change what goes into that vector at lines 210 and 226, and nothing else. The synapse layer, `csr_row_dot`, the input `dgemv`, the readout and the fault mask all work unchanged on a vector of real numbers.

## 3. Design decisions

### D1. What a linear neuron transmits: $y_j = \gamma_j V_j + o_j$, not raw $V_j$

The theory's recurrent input to neuron $i$ is $\sum_j W_{ij}\,s_{j,n-1}$, with the linearized spike train substituted:
$$s_{j} \approx r_j + \gamma_j (x_j - \bar V_j) = \gamma_j x_j + (r_j - \gamma_j \bar V_j).$$
A linear neuron should therefore transmit
$$y_j = \gamma_j V_j + o_j,\qquad o_j = r_j - \gamma_j \bar V_j,$$
with $\gamma_j$, $r_j$ and $\bar V_j$ measured from the golden spiking run (OP2 in `simulation_plan.md`).

With that output, SPIRES's existing update is `eq:linfor` term for term, with no further changes. The neuron's right-hand side is $-(V_{n-1} - V_{\mathrm{rest}})/\tau_m + I_n + b$, with $I_n = \sum_j W_{ij} y_{j,n-1} + B u_n$. Expanding:

| SPIRES term | `eq:linfor` term |
|---|---|
| $-V_{n-1}/\tau_m$ | the $-\mathrm{Id}/\tau_m$ part of $A x_{n-1}$ |
| $\sum_j W_{ij}\gamma_j V_{j,n-1}$ | the $W\mathrm{diag}(\gamma)$ part of $A x_{n-1}$ |
| $\sum_j W_{ij} o_j$, plus $V_{\mathrm{rest}}/\tau_m + b$ | β |
| `input_strength · W_in u_n` | $B u_n$ |
| one-step delay from `last_spikes` | $x_{n-1}$ in $A x_{n-1}$ |

Raw-V output is the special case $\gamma_j = 1$, $o_j = 0$. Make it the default, but don't run experiments with it, for two reasons:
- It isn't the theory's model.
- It is usually unstable. With output $V$, the coupling is $W$ itself, and a real mode goes unstable once an eigenvalue of $W$ exceeds $1/G_{\mathrm{DC}}$. That limit is 0.170 at α = 0.5, L = 64, τ_m = 10, and 0.1 at α = 1. SPIRES's usual `spectral_radius = 0.9` diverges. Measured gains are small (γ ≈ 0.175 in the supplement's neuron), and that is what keeps $W\mathrm{diag}(\gamma)$ stable.

### D2. γ and o are per neuron, so the reservoir stores them, not the neuron

`neuron_params` is one array shared by every neuron, so it can't carry per-neuron $\gamma_j$ and $o_j$. Store two arrays on `struct reservoir`, `lin_gain[N]` and `lin_offset[N]`, and set them through a new API call after creation.

Storing them in the neuron struct instead breaks in two places:
- `reset_reservoir` ([reservoir.c:911](../../../spires-rl-1.0/src/reservoir.c#L911)) frees and re-creates every neuron from `neuron_params`, which would wipe the gains.
- `spires_train_ridge` calls `reset_reservoir`.

Reservoir-owned arrays survive both. The neuron then stays a pure free-potential neuron: its state is $V$, and it knows nothing about gains.

### D3. A failed neuron transmits 0, not $o_j$

`step_reservoir` already writes 0 for failed neurons. For a linear neuron that removes both the state term $\gamma_j x_j$ and the constant $o_j$, which is exactly the F-all fault of `eq:pert`: "removing the neuron removes both". Keep it that way, and don't special-case linear neurons in the mask.

### D4. Keep FLIF_GL's 8-slot parameter layout

Use `[V_th, V_reset, V_rest, τ_m, α, T_mem, bias, t_ref]` and ignore `V_th`, `V_reset` and `t_ref`. The same `neuron_params` array then works for both types, and a spiking config becomes a linear one by changing only `neuron_type`.

### D5. A linear neuron has no spikes

`get_neuron_spike` returns 0.0 for it, so `spires_read_spike_state` and `compute_activity` read 0. What it transmits is read through a new call (Section 6).

### D6. Reject plasticity with linear neurons

STDP accumulates `new_spikes` into traces as if they were 0/1. Other synapse types (PSC, fractional) would filter $y$, which is well defined but not the theory's model (`neuron_dropout_FOR.tex` §9, "Assumed settings"). Allow them, but document that the theory assumes `SYNAPSE_SIMPLE`.

## 4. Changes, file by file

### 4.1 `src/neurons/flif_gl_linear.h`

| Change | Kind |
|---|---|
| Delete the commented-out spike fields (`V_th`, `V_reset`, `spike`, `t_prev`) and drop `t_ref`; a linear neuron has no refractory period | remove |
| Don't redefine `MAX_MEM_LEN`. Include `flif_gl.h`, or move the macro to a shared header, so the two caps can't drift apart | modify |
| Struct keeps `V_rest, tau_m, alpha, bias, V, internal_step, mem_len, V_history, coeffs` | keep |
| Prototypes `init_flif_gl_linear`, `update_flif_gl_linear` and `free_flif_gl_linear` match the `.c` file | keep |

### 4.2 `src/neurons/flif_gl_linear.c`

| Change | Kind |
|---|---|
| Rename the three functions. They are still `init_flif_gl`, `update_flif_gl` and `free_flif_gl`, the same symbols as `flif_gl.c`, which causes a duplicate-definition error once it compiles | modify |
| `init`: drop `t_prev` and `t_ref`; keep the `mem_len` computation and history initialisation exactly as in `flif_gl.c` | modify |
| `update`: delete the spike reset, the `if (t_prev > t_ref)` / `else` refractory branch, the threshold test and the reset; delete `t_prev += dt`. Keep the head index, `V_prev`, history sum, `rhs`, `V = pow(dt, α)·rhs − history`, the history write and `internal_step++` | remove / keep |
| Keep the arithmetic in the same order as `flif_gl.c`, so test T2 can require bitwise equality | constraint |

### 4.3 `src/neuron.h`

| Change | Kind |
|---|---|
| Move `FLIF_GL_LINEAR` to the **end** of `enum neuron_type`, after `FLIF_DIFFUSIVE`. As placed now, it shifts `FLIF_DIFFUSIVE` from 4 to 5, and the public value `SPIRES_NEURON_FLIF_DIFFUSIVE` (4) is cast straight across ([spires_api.c:71](../../../spires-rl-1.0/src/spires_api.c#L71)), so diffusive configs would silently become linear ones | modify |
| `#include "neurons/flif_gl_linear.h"`, the cause of today's implicit-declaration error | add |

### 4.4 `src/neuron.c`

Every dispatch function needs a `FLIF_GL_LINEAR` case. Most have a `default:` that calls `exit(EXIT_FAILURE)`, so a missing case kills the program.

| Function | Change |
|---|---|
| `init_neuron` | Compute the shared GL coefficients as the `FLIF_GL` case does. Today `*shared_neuron_data` is NULL for the new type, so `coeffs` is NULL and the first update would crash. Factor the coefficient block into a static helper used by both cases, rather than copying it |
| `update_neuron` | call `update_flif_gl_linear` |
| `get_neuron_state` / `set_neuron_state` | read / write `->V` |
| `get_neuron_spike` | return 0.0 (D5) |
| `free_neuron` | call `free_flif_gl_linear`. This switch has no `default`, so forgetting it leaks silently |
| new `get_neuron_output(neuron, type)` | Spike for spiking types, `V` for `FLIF_GL_LINEAR`. Gains are applied in the reservoir (D2) |

### 4.5 `src/reservoir.h` and `src/reservoir.c`

| Location | Change | Kind |
|---|---|---|
| `struct reservoir` | add `double *lin_gain, *lin_offset` (NULL for other neuron types) | add |
| `create_reservoir` | For `FLIF_GL_LINEAR`, allocate both arrays with defaults 1 and 0 (raw V, D1). Free them on the error paths | add |
| Lines 98 and 383 | The shared GL coefficients are freed only when `neuron_type == FLIF_GL`, so the linear type leaks them. Free whenever `shared_neuron_data != NULL`, or test both types | modify |
| `free_reservoir` | free the two arrays | add |
| New static helper `neuron_output(r, i)` | `failed → 0`; `FLIF_GL_LINEAR → lin_gain[i]·V_i + lin_offset[i]`; otherwise the spike | add |
| `step_reservoir` lines 210 and 226 | Use `neuron_output` instead of `get_neuron_spike`. **This is the whole change to the data path** (Section 2). Consider renaming `last_spikes` / `new_spikes` to `last_out` / `new_out` | modify |
| `reset_reservoir` | no change; the gains live on the reservoir and survive (D2) | — |
| `coarse_grain_reservoir` | Builds a new reservoir, so the gains revert to defaults. Either copy the merged gains or refuse linear neurons. Not needed for the plan | later |

### 4.6 `src/fault.c`

| Location | Change |
|---|---|
| `process_clamp_low` switch ([fault.c:148](../../../spires-rl-1.0/src/fault.c#L148)) | Add a `FLIF_GL_LINEAR` case that saves `{V, 0.0}` and sets `V = fault_state`. Without it, every fault on a linear reservoir returns `FAULT_ERROR` |
| `restore_neuron_state` switch ([fault.c:222](../../../spires-rl-1.0/src/fault.c#L222)) | Add a case that restores `V`. This switch has no `default`, so without the case a restore silently skips the membrane state |

Nothing else in the fault system changes. The row and column zeroing and the `failed_neurons` mask are model-agnostic, and an edge fault (zeroing one $W_{ij}$) will need no neuron-side code either.

### 4.7 Public API: `include/spires.h` and `src/spires_api.c`

| Change | Kind |
|---|---|
| Append `SPIRES_NEURON_FLIF_GL_LINEAR` after `SPIRES_NEURON_FLIF_DIFFUSIVE` | add |
| Add `_Static_assert`s pairing every public neuron enum value with the internal one, as is already done for the fault enums ([spires_api.c:331](../../../spires-rl-1.0/src/spires_api.c#L331)). That would have caught the enum shift in 4.3 at compile time | add |
| `spires_reservoir_create`: reject `plasticity_type != NONE` with `FLIF_GL_LINEAR` (D6) | add |
| Document the 8-slot parameter layout for the new type, noting which slots are ignored (D4) | add |
| New calls; see Section 6 | add |

### 4.8 Nothing to change

- Makefile: it already picks up `src/neurons/*.c` by wildcard.
- Synapses, `sparse.c`, the input `dgemv`, `compute_output` (it reads `V`, which is the theory's readout state $x$), the ridge and RLS training, and the agile optimizer.

## 5. Your current changes: what to fix

1. **Enum order** in `neuron.h` (4.3). This is a silent bug for diffusive users. Move the new value to the end.
2. **Missing include** of `flif_gl_linear.h` in `neuron.h`, the current compile error.
3. **Duplicate function names** in `flif_gl_linear.c` (4.2).
4. **The spike, threshold and refractory code** still in `flif_gl_linear.c`. These are the other 10 compile errors (4.2).
5. **NULL coefficients** in the `init_neuron` case. The comment "may need additional code here" is right (4.4).
6. **Missing `FLIF_GL_LINEAR` cases** in `update_neuron`, the getters and setters, `get_neuron_spike` and `free_neuron` (4.4).

## 6. New public calls

```c
/* FLIF_GL_LINEAR only. gain and offset are length num_neurons; either may be
   NULL to keep its current values (defaults gain = 1, offset = 0). Neuron j
   then transmits gain[j]*V_j + offset[j]; to match eq:linfor pass
   gain = gamma, offset = r - gamma .* Vbar from the golden spiking run.
   SPIRES_ERR_INVALID_ARG for other neuron types. */
spires_status spires_set_linear_output(spires_reservoir *r,
                                       const double *gain, const double *offset);

/* What each neuron sent to the network on the last step: the spike for
   spiking types, gain*V + offset for FLIF_GL_LINEAR, 0 for failed neurons. */
spires_status spires_read_output_state(spires_reservoir *r, double *buffer);
```

`spires_read_output_state` is optional, but tests T3 and T5 are much easier with it.

The plan's additions A1 (input-current log) and A2 (input-weight reader) are also needed for T4, because $W^{\mathrm{in}}$ has no public reader yet.

## 7. Tests (expected results)

| ID | Setup | Pass |
|---|---|---|
| T0 | Existing neuron types, before and after your changes (the port's H0 dump) | Byte-identical $W$, $W_{\mathrm{out}}$, spikes, $V$, $y$ |
| T1 | Same config and seed, `FLIF_GL` vs `FLIF_GL_LINEAR` | Bitwise-identical $W$, $W^{\mathrm{in}}$, $W_{\mathrm{out}}$. Neuron init draws no random numbers, so the weights can't depend on type |
| T2 | One neuron: `FLIF_GL_LINEAR` vs `FLIF_GL` with `V_th = +INFINITY`, same input sequence | Bitwise-identical $V$ every step |
| T3 | One neuron, constant input 1, $V_{\mathrm{rest}} = b = 0$, τ_m = 10, α = 0.5, `T_mem = 65` (L = 64), `dt = 1` | Settles at $G_{\mathrm{DC}} = 5.869$; $T_{1\%} = 159$ steps in the Appendix A convention |
| T4 | Network with random gains and offsets, i.i.d. input, compared with an independent dense implementation of `eq:linfor` (numpy) using $W$, $B$, β from SPIRES | Max relative difference ≤ 1e-10 over 10⁴ steps; this is rounding only, since the summation order differs |
| T5 | `spires_set_linear_output` then `spires_reservoir_reset` | Gains unchanged; transmitted values follow the new state |
| T6 | `CLAMP_LOW` on neuron *j* at $n_0$ in a linear reservoir; golden vs faulty in lockstep | Bitwise identical for $n \le n_0$. For $n > n_0$, survivors' δ equals the discrete recursion of `simulation_plan.md` §5.8 with φ = $y_j$ (golden), to ≤ 1e-10. Restore puts $W$ back bitwise |
| T7 | Gains 1, offsets 0, `spectral_radius = 0.9`, α = 0.5, L = 64 | Diverges. Documents D1's stability limit $\rho < 1/G_{\mathrm{DC}} = 0.170$; not a pass/fail test |

## 8. Later and out of scope

- **Edge dropout faults** sit in the fault system, not the neuron. They work unchanged for both neuron types (4.6).
- **Coarse-graining** linear reservoirs (4.5).
- **dt < 1**. The linear neuron behaves like FLIF_GL under micro-steps, but the plan runs at `dt = 1` (§5.11).
