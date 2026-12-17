# SPIRES bug tracker

A running list of defects found in SPIRES (`spires-rl-1.0`, branch `nshamsza/fault-simulations`, base commit `811d1a0` plus uncommitted work) while building the dropout simulations. Claude adds entries as they are found; the user decides what gets fixed.

- **Status values:** open, fixed (with the date and how), won't fix, not a bug.
- **Impact on the thesis runs:**
  - *none*: cannot occur in the planned runs;
  - *workaround*: avoided by how the harness calls SPIRES;
  - *risk*: could silently change a result.
- Line numbers are as of the "found" date and drift as the code changes; the function names are the stable reference.

## Summary

| ID | Title | Found | Severity | Thesis impact | Status |
|---|---|---|---|---|---|
| B1 | `spires_step(r, NULL)` crashes | 2026-12-14 | medium | workaround | open |
| B2 | `reset_reservoir` NULL check does not return | 2026-12-15 | low | none | open |
| B3 | Allocation failures during creation are ignored; create returns `SPIRES_OK` | 2026-12-15 | medium | none (in practice) | open |
| B4 | Allocation failures during creation call `exit()` or segfault | 2026-12-15 | low | none (in practice) | open |
| B5 | `init_reservoir` ignores the return value of `init_weights` | 2026-12-15 | medium | none (in practice) | open |
| B6 | `spires_restore_reservoir` restores only failed neurons' rows and columns | 2026-12-15 | medium | workaround (harness never restores) | open; A5 refuses restore after scaling |
| B7 | `dt < 1`: spike reader sees only the last micro-step | 2026-11-09 | medium | workaround | open |
| B8 | `dt < 1`: refractory clock accumulates rounding, refractory period one step short | 2026-11-09 | low | workaround | open |
| B9 | STDP regrows severed edges on the sparse backend | 2026-12-15 | low | none (no plasticity in the plan) | open |
| B10 | The reservoir keeps the caller's `neuron_params` pointer and re-reads it on reset | 2026-12-17 | medium | workaround (harness owns the array for the reservoir's lifetime) | open |
| L1 | `neuron_fault_state` other than 0 is not supported | 2026-11-06 | — | none | limitation |
| N1 | Misleading-indentation warning in `snap_topo` | 2026-12-14 | — | none | not a bug |

Severity is about what the bug does to a SPIRES user in general. Thesis impact is about the planned runs.

---

## B1. `spires_step(r, NULL)` crashes

- **Where:** `step_reservoir` (`src/reservoir.c`) passes `input_vector` straight to `cblas_dgemv`.
- **What happens:** `include/spires.h` documents `spires_step(r, NULL)` as "Pass NULL for zeros". Instead, `cblas_dgemv` dereferences NULL and the process segfaults. The bug was already present in `811d1a0`.
- **How found:** test T6 crashed (2026-12-14); traced with ASan.
- **Fix suggestion:** in `step_reservoir`, if `input_vector == NULL` (or `num_inputs == 0`), zero `external_inputs` and skip the `dgemv`.
- **Workaround:** the harness always passes a zero vector. See plan §3.3, pitfall 7.

## B2. `reset_reservoir` NULL check does not return

- **Where:** `reset_reservoir` (`src/reservoir.c`, first lines).
- **What happens:** on a NULL reservoir it prints "Reservoir not initialized!" and then dereferences the pointer anyway.
- **Impact:** none through the public API, because `spires_reservoir_reset` checks for NULL first. It matters only for internal callers.
- **Fix suggestion:** add `return;` after the `fprintf`.

## B3. Allocation failures during creation are ignored

- **How found:** `tests/spires/t_alloc_failure.c` (2026-12-15) fails each allocation in `spires_reservoir_create` in turn. At 15–27 of the 47–58 allocation points per configuration, the allocation failed but create still returned `SPIRES_OK`. No memory leaked at any point.
- **Sites:**
  - **Neuron structs.** `init_flif_gl` (`src/neurons/flif_gl.c:9`), `init_flif_gl_linear` (`flif_gl_linear.c:10` and `:35`) and `init_lif_discrete` (`lif_discrete.c:7`) return NULL. The loop in `create_reservoir` stores the NULL in `neurons[i]` without checking. The reservoir crashes at its first step or reset.
  - **Spectral-radius scratch arrays.** In `spectral_radius_arnoldi` (`src/math_utils.c:141–149`), on failure it prints a message and returns 0.0. `rescale_weights` treats a radius ≤ 1e-9 as "nothing to rescale", so **W is left unscaled and create reports success**. This is the one site that could silently produce a wrong reservoir rather than a crash.
  - **CSR build.** `csr_build_from_rows` (`src/sparse.c:270–272`) returns an empty matrix (`{0}`), and creation continues with it.
- **Impact:** only when memory runs out, which the planned runs (N ≤ 400) are far from. The spectral-radius case is the one to fix first, because its failure is silent.
- **Fix suggestion:** check each return and propagate an error to `create_reservoir`/`init_reservoir`, freeing what was allocated. For `spectral_radius_arnoldi`, return a negative sentinel on failure and have `rescale_weights` return `EXIT_FAILURE`.

## B4. Allocation failures during creation call `exit()` or segfault

- **How found:** same test as B3. At 23–34 points per configuration the process ended instead of returning an error.
- **Sites:**
  - `get_shared_gl_coeffs` (`src/neuron.c`, about line 41) calls `exit(EXIT_FAILURE)` when the shared GL coefficient array can't be allocated ("Exiting!"). It does this inside an OpenMP critical section.
  - Most weight-initialization failures segfault, because `init_reservoir` doesn't check `init_weights` (B5) and later code uses the NULL arrays. The exact sites weren't traced, because the test's child processes die before reporting.
- **Impact:** as B3.
- **Fix suggestion:** return NULL or an error through `init_neuron` and `create_reservoir` instead of exiting. Fixing B5 removes most of the segfaults.

## B5. `init_reservoir` ignores the return value of `init_weights`

- **Where:** `init_reservoir` (`src/reservoir.c`) calls `init_weights(r); rescale_weights(r); randomize_output_layer(r);` and returns `EXIT_SUCCESS` unconditionally.
- **What happens:** `init_weights` returns `EXIT_FAILURE` on allocation failure, after freeing `W_in`/`W_out` and setting them to NULL. Creation then reports success with NULL weight arrays. `spires_reservoir_create` already handles a failing `init_reservoir` (it calls `free_reservoir`), so propagating the return value is enough.
- **Fix suggestion:** `if (init_weights(r) != EXIT_SUCCESS) return EXIT_FAILURE;`, and the same for the other two calls.

## B6. `spires_restore_reservoir` restores only failed neurons' rows and columns

- **Where:** `restore_reservoir` and `restore_neuron` (`src/fault.c`).
- **What happens:** restore rewrites each failed neuron's row and column from the snapshot taken when the fault system was created. Any other change to the weights after that point, such as scaling the survivors (A5) or calling `rescale_weights`, is not undone. Restore then leaves a mixed matrix. The `struct fault_system` comment already warns about rescaling ("recreate it if you rescale the weights afterwards").
- **Impact:** an H3 run that scaled the survivors and then restored would silently start the next run from scaled weights.
- **Handling (2026-12-15, small A5):** not fixed in SPIRES.
  - A5 makes both restore calls return `SPIRES_ERR_INVALID_ARG` once a reservoir has been scaled.
  - The harness never restores: every run builds a fresh reservoir from (config, seed), which is deterministic (plan pitfall 11).
  - A full fix (reload every weight from the snapshot) was designed and dropped as unnecessary; see the A5 review in the 2026-12-15 log.

## B7. `dt < 1`: the spike reader sees only the last micro-step

- **Where:** `step_reservoir` runs `1/dt` micro-steps per call. `spires_read_spike_state` returns the spike vector of the last micro-step only.
- **What happens:** spikes in earlier micro-steps are invisible to the caller. Measured 2026-11-09: 89% of spikes hidden at `dt = 0.1`.
- **Workaround:** the plan runs at `dt = 1` always. Finer time resolution is done by rescaling the parameters (plan §5.8).

## B8. `dt < 1`: the refractory period is one step short

- **Where:** `update_flif_gl` (`src/neurons/flif_gl.c`): `t_prev += dt` accumulates floating-point error, and the test is `t_prev > t_ref`.
- **What happens:** at `dt = 0.1`, most `t_ref` values give one micro-step too few. For example, `t_ref = 2` gives 19 micro-steps instead of 20. Found 2026-11-09.
- **Workaround:** the plan uses `dt = 1` and `t_ref = 0`.
- **Fix suggestion:** count refractory steps as an integer (`llround(t_ref/dt)`), or compare with a tolerance.

## B9. STDP regrows severed edges on the sparse backend

- **Where:** `synapse_simple_apply_stdp` (`src/synapses/simple.c`).
- **Found:** by reading the code during the A5 review (2026-12-15); not yet reproduced by a test.
- **What happens:**
  - A fault zeroes a neuron's row and column but keeps them as explicit zeros in the CSR pattern (`csr_zero_neuron`).
  - The sparse STDP loop updates every stored entry, including those zeros. The dense loop skips `w == 0`.
  - So for an edge i ← j with j failed, if i fires while j's presynaptic trace (`x_pre_e[j]` or `x_pre_i[j]`, not reset by the fault) is still nonzero, `stdp_one` potentiates the zero to a small nonzero weight. This is positive for an excitatory j and negative for an inhibitory j.
- **Consequences:**
  - None on the dynamics while j stays failed, because a failed neuron transmits 0.
  - But `spires_read_weights` then shows nonzero entries in a failed neuron's column, which breaks the "failed rows and columns are zero" invariant that A5 and the gain calculation (ρ of the survivor block) rely on.
  - The sparse and dense backends behave differently.
- **Impact:** none for the thesis, which uses no plasticity. A5 should refuse to run with plasticity on (see the A5 review).
- **Fix suggestion:** skip entries whose source or target is failed. The synapse layer doesn't see `failed_neurons`, so either pass the mask down or reset the failed neuron's traces in `process_clamp_low` and skip `w == 0` in the sparse loop as the dense loop does.

## B10. The reservoir keeps the caller's `neuron_params` pointer and re-reads it on reset

- **Where:** `init_reservoir` (`src/reservoir.c`) stores `reservoir->neuron_params = p->neuron_params`, the caller's pointer, not a copy. `reset_reservoir` re-initializes every neuron from that pointer.
- **Found:** by reading the code while writing the harness (2026-12-17). Not observed as a failure.
- **What happens:** `spires.h` doesn't say the array must outlive the reservoir. A caller that builds the config in a helper with the parameters on the stack, returns, and later calls `spires_reservoir_reset` gets neurons re-initialized from dead stack memory: undefined behaviour, and in practice silently wrong α, L, τ_m or bias after the reset. Changing the array after creation also changes the neurons at the next reset.
- **Existing tests:** all keep the array alive across their resets (static arrays, or locals of the function that resets), so no earlier result is affected.
- **Impact:** workaround. The harness stores the parameters inside its own reservoir handle, which lives exactly as long as the reservoir. The fault protocol resets the reservoir before every fault level, so this matters for every run.
- **Fix suggestion:** copy the array in `init_reservoir` (8 doubles for the GL types; the length depends on the neuron type) and free it in `free_reservoir`. Or document the lifetime requirement in `spires.h`.

## L1. `neuron_fault_state` other than 0 is not supported (limitation)

- **Where:** `struct fault_system` comment in `src/fault.h`: "IMPORTANT: as of now, only works if neuron_fault_state == 0.0".
- **Impact:** none. CLAMP_LOW at 0 is the fault model of the thesis.

## N1. Misleading-indentation warning in `snap_topo` (not a bug)

- **Where:** `src/spires_api.c`, `snap_topo`: `if (k < 0) k = 0; if (k > 2) k = 2;` on one line. GCC warns with `-Wmisleading-indentation` on every build.
- **Assessment:** the two `if`s are independent and both are meant to run, so the code is correct. Putting them on separate lines would silence the only build warning.
