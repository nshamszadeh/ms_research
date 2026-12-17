# Handoff: dropout simulations

**Read this first.** It says where the work stands and what to do next, for a new agent session. Update it at the end of every session.

**Last updated:** 2026-12-17, by Claude (session `badb33c4`).

## The project in one paragraph

The user's MS thesis studies how fractional-order (GL-FLIF) spiking reservoirs tolerate neuron dropout. The hypotheses, from the user's ECE 563 proposal §5:
- **H1:** integer order is more tolerant, measured by $f_{50}$.
- **H2:** the most tolerant α minimizes the linear model's predicted mean shift.
- **H3:** restoring the gain recovers ≥ 50% of lost skill.
- **H4:** fault-free performance and tolerance are anti-correlated.

The tasks are Mackey-Glass, N-MNIST and cart-pole, over α = 0.1–1.0 and fault fractions 0–0.40. Simulations run in SPIRES (`spires-rl-1.0`, branch `nshamsza/fault-simulations`).

## Read next, in this order

1. `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`. The plan: hypotheses, design, decisions (§9), tests (§6), order of work (§10). Read §3.3 (pitfalls) before writing any harness code.
2. `ms_research/technical_documents/metrics/experiment_metrics.tex`. The authority on metric definitions.
3. `RESULTS.md` (this folder): what has been tested, with numbers.
4. `SPIRES_BUGS.md` (this folder): known SPIRES defects and workarounds.
4a. `DEBT.md` (this folder): deferred items, meaning open questions, provisional choices, code shortcuts and documents behind the results, each with the milestone by which it must be resolved. Check it before starting a milestone, and update it when an item appears or is resolved.
5. `ms_research/technical_documents/fault_theoretical_analysis/spires_additions_A1_A2_A5.md`: the SPIRES additions and the fresh-reservoir rule.
6. `ms_research/ai_usage_logs/` (latest dates): what was asked and done, in order.

## Rules that are not obvious from the code

- **Git:** the user does all source control. Never commit, push, branch, stash, reset or checkout. `git archive`, `log`, `show` and `status` are fine because they read only. At the end of each task, list the files you changed.
- **Who writes code:** the user writes core SPIRES code. Implement in SPIRES only when asked; otherwise specify and test. Tests, harness and analysis code in `ms_research` are the agent's to write.
- **Logging:** after every task, update `ms_research/ai_usage_logs/<YYYY-MM-DD>.md`: key prompts verbatim and a table of what was done, with provenance and files. Edit files with the Edit/Write tools, not shell redirection, so the hook records them.
- **Don't edit** `neuron_dropout_FOR.tex` or its supplement (never Lemma 1). `research/spires` (not `spires-rl-1.0`) is read-only.
- **Fresh reservoir per run** (plan pitfall 11): build from (calibrated config file, seed), destroy at the end, and never call `spires_restore_*` in the harness. Hash $W$ and $W_{\mathrm{in}}$ at build time into the run's JSON.
- **One platform per experiment phase:** results are bitwise-reproducible per machine and build only. Don't mix laptop and ORCA runs within a phase.
- **V_rest = 0** in every run (plan §5.1). **dt = 1** always (pitfall 7 and §5.8). **Pass a zero vector, never NULL**, to `spires_step` (bug B1). **Run single-threaded** (`OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1`).
- **Harness:** all run code goes through `harness/harness.h`, which enforces the rules above (fresh reservoir with hash, V_rest = 0, dt = 1, no NULL step, nested chosen-index faults, readout outside SPIRES). It also owns the neuron parameter array, because SPIRES keeps the caller's pointer and re-reads it on reset (bug B10).
- **Tools:** build SPIRES with `make CC=gcc`, then `make` in this folder (binaries in `build/`). For numpy use `/home/spacebar/venv/bin/python3`; the system Python has none. For PDFs use `mutool draw -F txt`. Figures are pgfplots, not matplotlib.
- **Hardware (FPGA) work** belongs to a separate session. Don't start it here.

## Where things stand

**SPIRES: done for this study, and committed by the user as `fc80df2`.**
- The linear neuron `FLIF_GL_LINEAR`.
- A1 (`spires_read_input_currents`), A2 (`spires_read_input_weights`) and A5 (`spires_scale_recurrent_weights`, small design: a scaled reservoir refuses restore).

**Tests passed** (in `tests/spires/` unless noted; details in `RESULTS.md`):
- T5, step 5 and T6 (the linear neuron);
- A1 including the H3 replay, A2, A5;
- H0 (`run_h0.sh`, against `811d1a0`);
- H1 (`run_h1.sh`: determinism and throughput);
- T4 (`run_t4.sh`: the linear reservoir against numpy `eq:linfor`);
- the allocation-failure leak test;
- Phase 1, in `tests/linear_model/`: LF1 (`run_lf1.sh`, ε_δ ≤ 3e-13) and LF9 (`run_lf6_lf9.sh`, g restored to 3e-14).

**LF6 failed** (judged per seed; the user decided on 2026-12-17 not to use seed means). At N = 1000, 2 of 120 cases exceed 5%: Gaussian, heterogeneous γ, f = 0.4, seeds 6 and 10 (−5.0%, −5.8%). Part of each miss is the count-based formula ignoring γ heterogeneity, the rest a single-seed spectral fluctuation. It does not block H3: MX4 uses the measured c, which LF9 validates. See `RESULTS.md`, LF6. No follow-up has been decided.

**TK1 (Mackey-Glass pipeline) failed on TK1c only, which is to be rechecked after OP1** (`RESULTS.md`, TK1). The harness (`harness/`), the generator and the task run (`tasks/mackey_glass/`) and `make` exist. TK1a, TK1b, the ridge check and determinism pass. With the plan's readout (post-reset V + bias), untuned α = 1 spiking reservoirs reach only NRMSE 0.33–0.71, against 0.1; adding the current input u_n as a feature gives 0.07, but changes what S(f) measures. **User decision (2026-12-17):** keep the plan's readout (states only) and recheck TK1c on the calibrated α = 1 configuration after OP1. The summer generator was wrong (wrong delay slots, other parameters) and was not ported.

**FP1, H5 and the OP2 tooling pass** (2026-12-17; `RESULTS.md`).
- `tasks/mackey_glass/mg_op2` measures rate, Ī, V̄, γ by replay and g₀·G_DC for one (config, seed) in about 70 s.
- H5 showed SPIRES's FLIF_GL equals the supplement's neuron bitwise, and that OP2's γ reproduces the supplement's values.
- Open definition: "active" for f_act means r > 0 or γ > 0. They differ by 24 of 400 neurons in the TK1c config.

**Finding from LF1:** at the matched operating point (D1), δ* has no direct ε_L dependence: G_DC cancels. H2's α-dependence must come from the measured (r, γ) and the readout.

**Decided:**
- **D1:** matched operating point; calibrate once at f = 0, then freeze.
- **D14:** the FPGA is tentatively N = 100, L = 1024.
- **V_rest = 0** and the fresh-reservoir rule.

**Open decisions** (plan §9):
- D1a–c: the g·G_DC target, per-task calibration, and the option (a) variant.
- D2–D13.
- **D15:** cart-pole runtime. It is ≈ 260 h at L = 1024 on the laptop, and ORCA is the proposed fix pending measurement.

**Measured:** 0.575 ms per step at N = 400, L = 1024, single-threaded. The laptop delivers only about 7.9 single-core equivalents under full load.

## Next steps

Milestone: **2027-01-01**, calibration, fault-free gate and pre-registered ranking (plan §1.1).

1. **The OP1 loop for Mackey-Glass.** Claude recommended the laptop (about 2–3 CPU-hours; the user has not decided). Start from the DC-normalized α = 1 values; run `mg_op2`; adjust `bias`/`input_strength` for activity and `spectral_radius` for g₀·G_DC; do the 10-seed check; save the configs in `experiments/`. The final configs need D2 (L) and D1a (the target). Then recheck TK1c at α = 1. This is the critical path to Jan 1.
2. **Then:** OP3 (stationarity, from the same logs), δ*_L(S) and M(α) for PR1 (needs D11's post-reset correction), the PL1 pilot, GT1 and PR1.
3. **When the user wants it:** a Slurm script to run `run_h1.sh` on one full ORCA node, to settle D15. The user submits jobs. ORCA facts are in the memory note `orca-cluster`.

Also outstanding:
- H6 (the scalar step response) needs saving as a test file. H5 is done (`tests/tasks/h5_single_neuron.c`).
- TK2 (N-MNIST) and TK3 (cart-pole) pipelines. FP1 is done.
- Once OP1 gives calibrated operating points, LF1 and LF6 could be rerun with measured (γ, r) in place of the synthetic stand-in. In each driver the operating point is generated in one place, at the top of `main`.

## Housekeeping

- `lib/libspires.a` shows as modified in `spires-rl-1.0` after every rebuild. Mention it in the changed-files list; the user decides whether to commit it.
- `ms_research` has uncommitted files: the plan, the A1/A2/A5 spec, this folder and the recent logs. The user commits them.
