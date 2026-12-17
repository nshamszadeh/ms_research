# SPIRES additions A1, A2 and A5: specification

Written 2026-12-15 for `spires-rl-1.0` (branch `nshamsza/fault-simulations`, uncommitted linear-neuron work on top of `811d1a0`). These are the three must-have additions in Section 4 of `simulation_plan.md`. The user writes the code; this document says what to write and how it will be tested.

| ID | Call | Used by |
|---|---|---|
| A1 | `spires_read_input_currents` | OP2 (mean input $\bar I$, γ by replay), MX1 (measured mean shift), test H3 (replay identity) |
| A2 | `spires_read_input_weights` | T4 (linear reservoir vs numpy), OP2 (mean-input identity) |
| A5 | `spires_scale_recurrent_weights` | MX4 (H3, gain restoration), LF9 |

Ground rules for all three:
- **Opt-in.** A run that never calls the new functions must be bitwise identical to today's (test H0). A1 adds one store per neuron per step but changes no arithmetic.
- **Error handling** follows the existing API: `SPIRES_ERR_INVALID_ARG` for NULL handles, buffers or bad values, checked in `spires_api.c` before calling into the core.
- Rebuild with `make CC=gcc`. Afterwards, re-run T5, the step 5 test and T6, plus ASan/UBSan on the new tests.
- **Fresh reservoir per run** (from A5 on, for every experiment): each run builds its reservoir from (config, seed) and destroys it; the harness never restores. See "Harness rule" under A5.

---

## A1. Input-current log

### What it records

For every neuron *i* updated on the last step, the value passed to `update_neuron` as `total_input` in `step_reservoir` (`src/reservoir.c`, inside the per-neuron loop):

$$I_{i,n} = \texttt{input\_strength}\,(W_{\mathrm{in}} u_n)_i + \sum_j W_{ij}\, y_{j,n-1}$$

Here $y$ is what each neuron transmits (`neuron_output`): the spike for spiking types, $\gamma V + o$ for `FLIF_GL_LINEAR`, and 0 for failed neurons. For synapse types other than `SIMPLE`, the recurrent term is whatever `synapse_row_dot` returns on the filtered trace; the log records it unchanged.

The **bias is not included.** It is added inside the neuron update (`rhs = -(V_prev - V_rest)/tau_m + input + bias`). This is what the replay needs: a copy of the neuron fed the logged value takes exactly the same branch as the original.

### Changes

**Implemented 2026-12-15** at the user's request, with a `buffer_size` argument (bytes, must equal `num_neurons * sizeof(double)`) checked like A2's. The internal reader returns −1 on a mismatch; the API maps it to `SPIRES_ERR_INVALID_ARG`. `last_input` is also set to NULL at the top of `create_reservoir`, next to `lin_gain`, so a future error path that frees it before allocation stays safe.

Verified:
- `tests/spires/t_a1_input_log.c`: A1a–e and H3 (replay, 0 mismatches over 6×10⁵ neuron-steps at α = 0.5 and 1.0) pass, at 1 and 4 threads, and clean under ASan/UBSan/LeakSanitizer.
- H0: a copy of SPIRES without the two stores gives bitwise-identical $W$, $V$ and spikes over 1000 steps with a fault and restore, at α = 0.3 and 1.0.
- `tests/spires/t_alloc_failure.c` fails each allocation in `spires_reservoir_create` in turn: no leaks at any point, including the new `last_input` allocation and the linear-neuron block.

1. **`struct reservoir`** (`src/reservoir.h`): add

   ```c
   /* Total synaptic input (external + recurrent, without the bias) that each
    * neuron received on the most recent step, as passed to update_neuron.
    * NaN for neurons that were failed on that step and for every neuron
    * before the first step after creation or reset. Length num_neurons;
    * allocated for every neuron type. */
   double *last_input;
   ```

2. **`create_reservoir`**: allocate `last_input` next to `failed_neurons`, filled with NaN (`NAN` from `<math.h>`, not `calloc`). Add `free(reservoir->last_input)` to **every** later error path in `create_reservoir`. The function has a hand-written free cascade per allocation, and the linear-neuron block after it frees `failed_neurons` explicitly, so it needs this too.

3. **`step_reservoir`**, in the parallel per-neuron loop:

   ```c
   if (r->failed_neurons[i]) {
       new_spikes[i] = 0.0;
       r->last_input[i] = NAN;
   } else {
       double recurrent_input = synapse_row_dot(&r->W, i, effective_input);
       double total_input = external_inputs[i] + recurrent_input;
       r->last_input[i] = total_input;
       update_neuron(r->neurons[i], r->neuron_type, total_input, r->dt);
       new_spikes[i] = neuron_output(r, i);
   }
   ```

   Each thread writes only its own *i*, so there is no race. With `dt < 1` (several micro-steps per call), the array holds the last micro-step's value. The plan always uses `dt = 1`; say so in the header comment.

4. **`reset_reservoir`**: refill `last_input` with NaN, since no step has run since the reset.

5. **`free_reservoir`**: `free(reservoir->last_input)`.

6. **`coarse_grain_reservoir`** builds its result through `create_reservoir`, so the new reservoir gets its own NaN-filled array. Nothing to do.

7. **Internal reader** (`reservoir.c`/`.h`):

   ```c
   int read_reservoir_input(const struct reservoir *reservoir, double *buffer,
                            size_t buffer_size);   /* 0, or -1 on NULL or size mismatch */
   ```

   This is a `memcpy` of `num_neurons` doubles.

8. **Public API** (`include/spires.h`, next to `spires_read_output_state`; implement in `spires_api.c`):

   ```c
   /* Reads the total synaptic input each neuron received on the most recent
    * spires_step: external (input_strength * W_in * u) plus recurrent
    * (W * transmitted outputs of the previous step), without the bias. This is
    * exactly the value the neuron update consumed, so feeding it to a copy of
    * the neuron reproduces that update. NaN for neurons that were failed on
    * that step, and for all neurons before the first step after creation or
    * spires_reservoir_reset. With dt < 1, the value of the last micro-step.
    * buffer has length num_neurons. No allocation.
    */
   spires_status spires_read_input_currents(const spires_reservoir *r, double *buffer,
                                            size_t buffer_size);  /* bytes */
   ```

   It returns `SPIRES_ERR_INVALID_ARG` for a NULL handle, impl or buffer.

### Notes

- **Why NaN and not 0 for failed neurons.** MX1 averages survivors' inputs. A 0 would enter a mean silently, while NaN fails loudly. The harness drops failed neurons by the fault mask anyway.
- **Cost:** one store per neuron per step against a history sum of up to 1024 MACs, so not measurable. The harness reads the array after each step only in the OP2/MX1 runs.
- **Pre-existing bug seen while reading `reset_reservoir`:** its NULL check prints an error but does not return, then dereferences the pointer. It's harmless through the public API, which checks first. It's worth a `return;` while you're in there; your call.

### Tests (file `tests/spires/t_a1_input_log.c`)

| ID | Setup | Pass |
|---|---|---|
| A1a | FLIF_GL, α = 0.5, N = 60, sparse SIMPLE, 3 inputs, random input; 2000 steps. At every step, compute $I$ independently from `spires_read_weights` (dense $W$), A2's $W_{\mathrm{in}}$, `input_strength`, $u_n$ and the previous step's spikes | max relative difference ≤ 1e-12 (summation order differs) |
| A1b | Same at α = 1.0, and with `FLIF_GL_LINEAR` (previous outputs from `spires_read_output_state`) | as A1a |
| A1c | Before the first step and right after `spires_reservoir_reset` | all NaN; all finite after one step (no faults) |
| A1d | Fault 7 chosen neurons, step | failed neurons NaN, survivors finite and equal to the independent computation (failed columns of $W$ are zero) |
| A1e | NULL handle, NULL buffer | `SPIRES_ERR_INVALID_ARG` |
| H3 (plan) | Replay: a standalone neuron built with `init_neuron`/`update_neuron` and the same parameters, fed the logged $I_{i,n}$ | spikes and $V$ bitwise identical for every *i*, *n* over 10⁴ steps |
| H0 (plan) | Same seed and input before and after the change | spikes and $V$ bitwise identical |

---

## A2. Input-weight reader

### What it returns

The stored input matrix `W_in`, which is N × `num_inputs`, row-major, **without** `input_strength`. The effective input weights are `input_strength × W_in`, and the caller knows `input_strength` from its config.

The plan's earlier wording ("multiplied by `input_strength`") is changed here so that an independent computation can reproduce SPIRES exactly. `step_reservoir` computes `input_strength * (W_in u)` through `cblas_dgemv` with alpha, which rounds differently from `(input_strength * W_in) u`. With the raw matrix, the harness can use the same grouping.

### Changes

**Implemented 2026-12-15** at the user's request, with an added `buffer_size` argument (bytes) that must equal `num_neurons * num_inputs * sizeof(double)`, the size of all of W_in. A mismatch is an error return, not an `assert`: it doesn't abort a long run and isn't compiled out under `NDEBUG`. Test file `tests/spires/t_a2_input_weights.c`: A2a–e pass, clean under ASan/UBSan.

1. **Internal reader** (`reservoir.c`/`.h`):

   ```c
   int read_reservoir_input_weights(const struct reservoir *r, double *buffer,
                                    size_t buffer_size);
   ```

   Returns −1, printing the two sizes to stderr and leaving the buffer untouched, on a NULL argument or a size mismatch. Otherwise it `memcpy`s `num_neurons * num_inputs` doubles and returns 0.

2. **Public API** (`include/spires.h`, next to `spires_read_weights`):

   ```c
   /* Reads the input weight matrix W_in into a caller-provided buffer
    * (length num_neurons * num_inputs, row-major: buffer[i*num_inputs + k] is
    * the weight from input k to neuron i). Unscaled: the reservoir applies
    * input_strength * W_in * u. Faults do not change W_in (a failed neuron is
    * simply not updated). No allocation.
    */
   spires_status spires_read_input_weights(const spires_reservoir *r, double *buffer,
                                           size_t buffer_size);  /* bytes; see above */
   ```

   It returns `SPIRES_ERR_INVALID_ARG` for a NULL handle, impl or buffer.

A `spires_copy_input_weights` (malloc'd) would mirror `spires_copy_weights`, but the harness doesn't need it. Leave it out unless you want the symmetry.

### Tests (file `tests/spires/t_a2_input_weights.c`)

| ID | Setup | Pass |
|---|---|---|
| A2a | FLIF_GL, N = 60, 5 inputs, `input_strength` = 0.37. From the reset state (no spikes yet, so the recurrent term is 0), step once with unit input $e_k$, read A1 | for every *k*: `last_input` = `input_strength × W_in[:, k]` bitwise (alpha · column, as dgemv computes with a unit vector) |
| A2b | Two reservoirs from the same config and seed | identical buffers; a different seed gives different ones |
| A2c | Fault 10 neurons, read again; restore, read again | unchanged, bitwise |
| A2d | Weight statistics on N = 400, 8 inputs | every entry's magnitude in [0, 1) and positive fraction near `ei_ratio` (plan §3.3, pitfall 9); reported, not judged |
| A2e | NULL handle, NULL buffer | `SPIRES_ERR_INVALID_ARG` |

---

## A5. Recurrent weight scaling

**Design chosen by the user on 2026-12-15: the small A5.** A scaled reservoir is never restored; it is destroyed. Each H3 run uses a freshly built reservoir (see "Harness rule" below). An earlier draft that reloaded every weight from the fault snapshot was dropped: it was about 70 lines, most of them in `restore_reservoir`, for a capability the experiments don't need.

### What it does

It multiplies every stored recurrent weight by a factor *c* > 0. On a faulted reservoir, the failed rows and columns are explicit zeros, so this scales exactly the survivor block $W_{\mathcal{U}\mathcal{U}}$: the H3 intervention. The harness computes *c* (from the measured spectrum with golden γ, or the literal $1/\sqrt{1-f}$); SPIRES only applies it.

After scaling, the reservoir can still be stepped, faulted further, reset and read, but it **cannot be restored**: `spires_restore_reservoir` and `spires_restore_neuron` return `SPIRES_ERR_INVALID_ARG`. This is why. `restore_neuron` rewrites only the failed neurons' rows and columns from the fault snapshot (bug B6 in `SPIRES_BUGS.md`). After fault → scale → restore, the formerly failed neurons' edges would come back unscaled while every survivor-to-survivor weight stayed multiplied by *c*, a mixed matrix with no meaning. Refusing makes that misuse an error instead of a silent wrong result.

### Assumptions checked against the code (2026-12-15)

| Assumption | Holds? |
|---|---|
| Scaling touches the weights and nothing else | Yes, for all five synapse types. `SIMPLE`, `PSC_HOMOGENEOUS`, `FRACTIONAL` and `FRACTIONAL_MULTIEXP` scale through `synapse_simple_scale`; `PSC_HETEROGENEOUS` scales its `weights` array only, not `tau` or `trace` |
| On a faulted reservoir it scales exactly $W_{\mathcal{U}\mathcal{U}}$ | Yes. Faults leave explicit zeros (`csr_zero_neuron` writes 0 in place; dense `memset`s the row and zeroes the column), and 0·c = 0 for finite c |
| The result is `c * w` bitwise | Yes. Sparse is `cblas_dscal` over `values`; dense is `cblas_dscal` over n². Both are element-wise multiplies (checked by test A5a) |
| Excitatory/inhibitory signs and the cached `neuron_sign` stay valid | Yes, for c > 0 |
| Neuron state, `W_in`, the readout, A1's `last_input` and A2 are unaffected | Yes |
| Plasticity is compatible | **No.** STDP clips weights to `[0, W_max]` every update (`stdp_one`), so scaling by c > 1 can be partly undone silently. On the sparse backend, STDP also regrows severed edges (bug B9), breaking "failed rows and columns are zero". So A5 refuses reservoirs with plasticity |

### Changes

Line numbers are as of 2026-12-15, after A1 and A2. `fault.c` and `fault.h` do not change.

1. **`src/reservoir.h`**, after line 62 (`double *last_input;`), add the field:

   ```c
   /* Set by scale_recurrent_weights (A5) and never cleared. While set, the
    * recurrent weights no longer match the fault system's snapshot, so the
    * API refuses to restore this reservoir; destroy it instead. */
   int weights_scaled;
   ```

   After line 103 (`int rescale_weights(...)`), add the declaration:

   ```c
   int scale_recurrent_weights(struct reservoir *reservoir, double c);
   ```

2. **`src/reservoir.c`**, after line 49 (`reservoir->last_input = NULL; ...`):

   ```c
   reservoir->weights_scaled = 0;
   ```

   Before `int randomize_output_layer` (line 820), after `rescale_weights`:

   ```c
   /* Multiplies every stored recurrent weight by c (A5). Explicit zeros, such as
    * failed neurons' rows and columns, stay zero, so on a faulted reservoir this
    * scales exactly the surviving block. Does not change spectral_radius, which
    * records the construction target. Returns -1 (nothing changed) for c <= 0,
    * NaN or inf, or a reservoir with plasticity (STDP clips weights to W_max and
    * would partly undo the scaling); 0 otherwise. */
   int scale_recurrent_weights(struct reservoir *reservoir, double c)
   {
       if (!reservoir || !(c > 0.0) || !isfinite(c))
           return -1;
       if (reservoir->plasticity.type != PLASTICITY_NONE) {
           fprintf(stderr, "scale_recurrent_weights: not supported with plasticity.\n");
           return -1;
       }
       synapse_scale(&reservoir->W, c);
       reservoir->weights_scaled = 1;
       return 0;
   }
   ```

   `!(c > 0.0)` also catches NaN. `<math.h>` (for `isfinite`) is already included, and `PLASTICITY_NONE` comes in through `reservoir.h` → `plasticity.h`.

3. **`src/spires_api.c`**: guard both restore wrappers. In `spires_restore_reservoir` (line 494) and `spires_restore_neuron` (line 504), after each one's NULL check, add:

   ```c
   /* A5: a scaled reservoir is never restored (restore would rewrite only the
      failed rows and columns, leaving the survivors scaled). Destroy it and
      build a fresh one from (config, seed) instead. */
   if (r->impl->weights_scaled)
       return SPIRES_ERR_INVALID_ARG;
   ```

   After the closing brace of `spires_restore_neuron` (line 512), add the wrapper:

   ```c
   spires_status spires_scale_recurrent_weights(spires_reservoir *r, double c)
   {
       if (!r || !r->impl)
           return SPIRES_ERR_INVALID_ARG;
       if (scale_recurrent_weights(r->impl, c) != 0)
           return SPIRES_ERR_INVALID_ARG;
       return SPIRES_OK;
   }
   ```

4. **`include/spires.h`**, after line 410 (`spires_restore_neuron`):

   ```c
   /* Multiplies every recurrent weight by c (c > 0 and finite). On a faulted
    * reservoir the failed rows and columns are zero, so this scales exactly
    * the weights among surviving neurons. Does not change W_in, the readout,
    * neuron state or the configured spectral_radius.
    * A scaled reservoir can still be stepped, faulted and reset, but it can no
    * longer be restored: spires_restore_reservoir and spires_restore_neuron
    * return SPIRES_ERR_INVALID_ARG from then on. To get the unscaled reservoir
    * back, destroy it and create a new one from the same config and seed
    * (construction is deterministic).
    * SPIRES_ERR_INVALID_ARG for a NULL handle, c <= 0, NaN or inf, or a
    * reservoir with plasticity.
    */
   spires_status spires_scale_recurrent_weights(spires_reservoir *r, double c);
   ```

   In the comment above `spires_restore_reservoir` (lines 404–408), add one sentence: "Refused (SPIRES_ERR_INVALID_ARG) after spires_scale_recurrent_weights."

In total that's one field, one function, one wrapper, two guards and two comments: about 30 lines. Reject c ≤ 0 because c = 0 would sever the reservoir silently, and a negative c flips every sign, breaking Dale's law under `EI_PER_NEURON` and the cached `neuron_sign`.

### Harness rule: a fresh reservoir for every run

A5 relies on this rule, and it applies to every experiment, not only H3.

**Construction is deterministic.** A reservoir built from the same (config, seed) has bitwise-identical $W$, $W_{\mathrm{in}}$ and initial neuron state:
- weights come from the reservoir's own seeded RNG (`cfg.seed`);
- the spectral radius comes from `spectral_radius_arnoldi`, whose start vector uses a fixed local LCG;
- neuron initialization draws no random numbers.

Test H1 in the plan checks this; T6 and A2b already depend on it. A preliminary check on 2026-12-15 found it holds: N = 400, p = 0.1, `FLIF_GL` and `FLIF_GL_LINEAR`, both backends, α ∈ {0.1, 0.5, 1.0}, with $W$, $W_{\mathrm{in}}$ and initial $V$ bitwise identical across two builds and between 1 and 4 threads. "Config" here means the calibrated configuration file for that (task, α) from OP1, so the pair (config file, seed) fully identifies a reservoir.

**The rule.** Every run builds its reservoir from (config, seed) and destroys it at the end. The harness **never calls `spires_restore_reservoir` or `spires_restore_neuron`**. A run is:

| Experiment | One run | Steps |
|---|---|---|
| GT1, MS1 (main sweep) | one (task, α, seed) | build → fault system → washout, train and save the readout, evaluate $P(0)$ → fault the next neurons of $\pi_s$ for each f in increasing order (nested sets only add faults), reset, washout, evaluate → destroy |
| MX4 (H3) | one (task, α, seed, f, rescaling variant) | build → fault system → fault $\mathcal{S}_s(f)$ → `spires_scale_recurrent_weights(r, c)` → reset, washout, evaluate with the readout saved by MS1 for that (task, α, seed) → destroy |
| OP1, OP2, MX1, MX3 (measurement runs) | one (task, α, seed, f, and scaled or not) | build → fault (and scale, for MX4's gain re-measurement) → golden run with A1 logging → destroy |

**Consequences for the harness:**
- **The readout lives in the harness.** It is trained on the fault-free run, saved to disk per (task, α, seed), and applied by later runs. This was already the case (plan pitfall 3).
- **Each run records a fingerprint of its reservoir.** Hash $W$ (from `spires_read_weights`) and $W_{\mathrm{in}}$ (A2) right after construction, for example FNV-1a over the bytes, and store the hash in the run's JSON. An MX4 run must match the MS1 run of the same (task, α, seed); a mismatch aborts the run. This catches a changed config, seed or library, and any loss of determinism.
- **Threads.** Determinism holds single-threaded, which is how every run executes (plan pitfall 8). H1 also checks construction at `OMP_NUM_THREADS` 4, to know whether the rule would survive multi-threaded runs.
- **Cost.** Building a reservoir at N = 400 is milliseconds against seconds to minutes per run.

### Tests (file `tests/spires/t_a5_scale.c`)

| ID | Setup | Pass |
|---|---|---|
| A5a | FLIF_GL, N = 60, sparse and dense backends; read $W$, scale by c = 1.37, read again | every entry equals `1.37 * w` bitwise; zeros stay zero |
| A5b | Fault 12 chosen neurons, scale by c | failed rows and columns still exactly 0; survivors scaled as A5a |
| A5c | Fault, scale, then `spires_restore_reservoir` and `spires_restore_neuron` | both `SPIRES_ERR_INVALID_ARG`; $W$, `failed_neurons` and neuron state unchanged |
| A5d | Scale with no faults, then `spires_restore_reservoir` | `SPIRES_ERR_INVALID_ARG` (the guard doesn't depend on faults) |
| A5e | After scaling: step, fault another neuron, reset | all succeed; the new fault's row and column are 0 |
| A5f | c ∈ {0, −1, NaN, +inf}, NULL handle | `SPIRES_ERR_INVALID_ARG`; $W$ unchanged; restore still allowed afterwards (flag not set) |
| A5g | Reservoir with `SPIRES_PLASTICITY_STDP` | `SPIRES_ERR_INVALID_ARG`; $W$ unchanged |
| A5h | `SPIRES_EI_PER_NEURON`, c = 2 | every nonzero keeps its sign |
| A5i | Build, fault, scale, destroy; build again from the same (config, seed) | $W$ and $W_{\mathrm{in}}$ of the new build bitwise equal to the first build's before faulting (the harness rule in miniature) |
| A5j | Linear reservoir (`FLIF_GL_LINEAR`, gains and offsets set), fault, scale by c, step | survivor recurrent input from A1 equals c × the unscaled prediction to 1e-14 relative |
| LF9 (plan) | Matrices of LF6, $c = g_0/g(\mathcal{S})$ | $g$ after scaling equals $g_0$ to 1e-10 |

---

## Files touched

| File | A1 | A2 | A5 |
|---|---|---|---|
| `src/reservoir.h` | `last_input` field, `read_reservoir_input` | `read_reservoir_input_weights` | `weights_scaled` field, `scale_recurrent_weights` |
| `src/reservoir.c` | allocate (+ every error path), step, reset, free, reader | reader | init flag, function |
| `src/fault.c`, `src/fault.h` | — | — | — |
| `src/spires_api.c` | `spires_read_input_currents` | `spires_read_input_weights` | `spires_scale_recurrent_weights`; guards in both restore wrappers |
| `include/spires.h` | declaration and comment | declaration and comment | declaration and comment; one sentence in the restore comment |

Status (2026-12-15): A1, A2 and A5 (small design) implemented and tested. `tests/spires/t_a5_scale.c` A5a–j pass, at 1 and 4 threads and clean under ASan/UBSan/LeakSanitizer. H0 against a copy of SPIRES without A1's stores and without A5 is bitwise identical. Construction determinism is unchanged. T5, step 5, T6, A1, A2 and the allocation-failure test still pass. LF9 waits for LF6's matrices.
