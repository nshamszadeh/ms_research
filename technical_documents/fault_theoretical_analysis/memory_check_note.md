# Memory check at α = 1: does strong drive swamp the neuron's own memory?

**Status:** drafted by Claude 2026-12-29, written to this file 2026-12-30. Tool written and its known-answer tests passed on the laptop on 2026-12-30 (user: "Yes, write the memory-check tool and run the laptop tests"; RESULTS "Memory-check tool"). **Ran on ORCA 2026-12-30** (job 382472; RESULTS "Memory check at α = 1"). The reading is not supported for the readout: the twin's readout is about twice as bad as the real one at every strong-drive point and seed. The spikes, though, are almost all set by the present drive. Found on the way: Stage 1's λ sits at the top of its grid. **Exploration, not calibration:** nothing here is a reference or an OP1 result, and it never feeds a reference.

**Where it comes from:** the main-session handoff (`simulations/dropout_verification/handoffs/HANDOFF_main_session.md`), open item 2, and the reading recorded under RESULTS "OP1 Stage 1, exploratory wide search" (2026-12-29). That search found the Mackey-Glass validation error levelling off at very strong drive: 0.0760 at `input_strength` 40–80, 0.0749 at 80–160, 0.0746 at 160–320. The firing rate stayed at 0.35–0.40 spikes per step throughout. The unchecked reading is that the membrane potential then follows the present input, so the neurons act almost like threshold units and their own memory matters little. This check tests that reading at α = 1. It bears on the F1 decision (DEBT TD21): where the reference should sit.

## The question

As `input_strength` grows, does each neuron's post-reset potential V reduce to its present input, so that the neuron's own integration (its kernel) no longer contributes to the task?

## Why it can be measured exactly at α = 1

At α = 1 and dt = 1, the GL coefficients are c₁ = −1 and c_k = 0 for k ≥ 2, so SPIRES's update (`spires-rl-1.0/src/neurons/flif_gl.c`, `update_flif_gl`) reduces to a leaky integrator with reset:

  V_j[n] = (1 − 1/τ_m) · V_j[n−1] + I_j[n] + b,   then V_j[n] = V_reset = 0 if it reached V_th = 1.

With τ_m = 10 the leak factor is 0.9. I_j[n] is the total synaptic input at step n, external plus recurrent and without the bias. SPIRES exposes it through `spires_read_input_currents` (addition A1), and the value is "exactly the value the neuron update consumed" (`include/spires.h`). With t_ref = 0 there is no refractory step. So at every step V splits exactly into:
- **present drive** D_j[n] = I_j[n] + b;
- **carried part** C_j[n] = 0.9 · V_j[n−1]: the neuron's own memory. At α = 1 a reset erases everything before the last spike.

**Memoryless twin.** The same neuron with no carried part. It fires when D_j[n] ≥ V_th and otherwise holds Ṽ_j[n] = D_j[n]. It is fed the logged currents, so the network's recurrent memory (spikes of the previous step) is kept. Only the neuron's own integration is removed. The twin is a diagnostic computed open-loop, not a network that could run on its own.

## Measures

Each measure is taken per neuron, over the 20 000-step training window, after the 5120-step washout, for active neurons only (r > 0: spiked at least once in the window). The γ > 0 reading of "active" (DEBT TD1) needs `mg_op2`'s replay and is not used here; that changes the draft of 2026-12-29, which offered it. Each is reported as its median and quartiles over neurons, per seed.

1. **Carried share:** Σ|C| / (Σ|C| + Σ|D|) over steps with no spike. Also the mean number of steps since the last reset, which caps how far back the neuron's own memory reaches at α = 1.
2. **Twin agreement:** R² of V_j against Ṽ_j.
3. **Spike agreement:** the fraction of real spikes that the twin also fires (D ≥ V_th), and the twin's extra spikes as a fraction of the real ones. The twin's mean rate is reported too.
4. **Does the task use it:** three readouts with the same λ selection as `mg_run` (`lambda = auto`: fit on the first 80% of the training window, pick λ on the last 20% from 10⁻¹⁴ to 10², refit). The pooled validation NRMSE of each is reported:
   - on the real post-reset V (the plan's readout);
   - on the twin's Ṽ;
   - on the raw present drive D (no reset).

   **Only validation NRMSE. The test segment is never run or evaluated.**

Measures 1–3 show the mechanism; measure 4 shows whether it matters for prediction.

## Points, by a rule fixed before any result

All points are at α = 1, on seeds 10001–10003, the Stage 1 search seeds.

| Point | Source | Why | `input_strength` |
|---|---|---|---|
| P0 | Stage 1 trial 0, the old probe point (1.5, 2.5, 0.11), rate 0.15 | low-drive contrast | 2.5 |
| P20 | Stage 1 trial 357, its best (3.742, 19.83, 0.172) | the first search's edge | 19.8 |
| P40 | widened search, trial 1095, its best (5.282, 38.93, 0.429) | the widened search's edge | 38.9 |
| P80 | exploration, the best trial with `input_strength` in [80, 160) | start of the plateau | 80–160 |
| P320 | exploration, trial 1715, its best (17.3, 317.3, 0.867) | far plateau | 317 |

P80, read from `results/op1/mackey_glass_explore/`'s summary on ORCA (read only, 2026-12-30): trial 2675, (13.50, 118.0, 0.874), pooled validation NRMSE 0.0749, the best of the 661 trials at 80–160. No new configs are written: each point runs from its Stage 1 trial's own config file, which is read and never modified, so each run's readout on V must reproduce that trial's saved Stage 1 validation curve exactly. The job checks that. Knobs are given as (`spectral_radius`, `input_strength`, `bias`).

That makes 5 points × 3 seeds = 15 runs. Every seed is reported on its own, and every case where the seeds disagree is listed.

## How the result would be read

This is Claude's proposal, reported only, with no pass or fail unless the user fixes a rule before the run:
- **The reading holds** where, from some point upward, the carried share falls toward 0 and the twin's readout comes within a few percent of the real one on every seed. That would argue for a reference at or below the point where this starts.
- **The reading fails** if the carried share stays substantial and the twin's readout is clearly worse at every point. The plateau is then not a sign of swamping.
- **A strict rule, if the user wants one, stated before the run.** For example: "the neuron's own memory is negligible at a point if, on every seed, the twin's validation NRMSE is within 5% of the real readout's."

## What it cannot tell

At α < 1 a reset does not erase the history: the GL sum still reaches back over the last L = 1024 steps of V. So a fractional neuron may keep memory that the integer neuron at the same drive loses. This check shows whether strong drive reduces the integer reference neuron to a threshold unit, not whether the fractional kernel would matter there.

- **At α < 1 without task error:** the same decomposition holds exactly, with the carried part being the GL history term. Measures 1–3 could be repeated there under the G2 rule, because they involve no task error. That would be a separate activity-only run and needs the user's approval.
- **Measure 4 at α < 1** is task error, so it waits for gate G2.

## Code

The code is the agent's to write; no SPIRES change.
- `simulations/dropout_verification/tasks/mackey_glass/mg_memcheck.c`, using the harness and `mg_task`:
  - **Guards:** it refuses a config with α ≠ 1, so it cannot break the G2 rule by accident. It never runs the test segment.
  - **Per seed:** a fresh reservoir (pitfall 11), the washout, then the training window. It logs post-reset V, spikes and input currents (3 × 20 000 × 400 doubles, about 190 MB), computes measures 1–4 and writes one JSON.
- A Makefile entry.
- `simulations/dropout_verification/analysis/memcheck_summary.py`: the table per point and per seed.
- **Outputs:** `results/explore/mg_memcheck/` on ORCA, its own exploration folder.

## Known-answer tests before any run

All passed on the laptop on 2026-12-30 (`tests/tasks/run_memcheck.sh`, `tests/analysis/test_memcheck_summary.py`); details in RESULTS "Memory-check tool". The list below was drafted before the code; the script also checks that a repeated run is identical and that the other guards work (t_ref, the linear neuron, a fixed λ, `readout_input`).

1. **Exact reconstruction:** V rebuilt from the logged currents, 0.9 · V[n−1] + I[n] + b with the reset, equals SPIRES's V at every step, to rounding. This also confirms the α = 1 reduction above.
2. **Zero-memory case:** with τ_m = 1 the leak factor is exactly 0. The twin must then equal the neuron exactly: carried share 0, R² = 1, identical spikes, identical readouts.
3. **Same readout as `mg_run`:** the real-V readout's validation NRMSE equals `mg_run`'s `readout.validation` minimum for the same (config, seed), to all printed digits.
4. **Guard:** the tool exits with an error on a config with α ≠ 1.

## Cost and steps

**Cost:**
- Measured on the laptop (2026-12-30): `mg_memcheck` 20 s per run against `mg_run`'s 25 s on the same config (no test segment, three ridge paths). On ORCA, assuming the same ratio to `mg_run`'s 30.5 s with 60 at once: about 25 s per run.
- 15 runs: about 7 CPU-minutes and under 1 minute of wall time in one batch on one ORCA node.
- A 2–3 minute test job first.
- The same SPIRES build as Stage 1 (fc80df2).

**Steps:**
1. Claude writes the code and runs the known-answer tests on the laptop.
2. The user commits and pushes.
3. On ORCA, in order: `git pull --ff-only`, the build, the test job, then the batch. Each command is shown to the user before it runs.
