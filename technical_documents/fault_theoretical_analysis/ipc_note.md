# Note: information processing capacity (IPC) on the Mackey-Glass reservoir

**Status:** a note for the user's decisions. Nothing in it is decided or implemented, and the simulation plan is unchanged. Written by Claude on 2026-12-29, at the user's request ("Yes, pause NARMA and draft the IPC note. Let's drop NARMA entirely in fact."). Tracked as DEBT TD23.

**Why:** Mackey-Glass stays the first task (DEBT TD22, decided 2026-12-29). Its weakness is that it needs only the last few tens of inputs: a nonlinear readout of the last 17–34 values predicts it almost exactly at every horizon tried (`simulations/dropout_verification/RESULTS.md`, "Mackey-Glass baselines at horizons 6, 17, 50 and 84"). So the task can't show what a reservoir does with its 1024-step fractional memory. The user's question (2026-12-29): whether to "just go with mackey-glass and additionally calculate the reservoir's information processing capacity in place of running NARMA". IPC measures, task-independently, how much of the reservoir's capacity is memory and how much is nonlinear processing, and at which delays. It is a measure, not a task, so it adds to Mackey-Glass and doesn't replace it.

**Paths:** relative to `ms_research/`. "The plan" is `technical_documents/fault_theoretical_analysis/simulation_plan.md`; "the theory" is `technical_documents/fault_theoretical_analysis/neuron_dropout_FOR.tex`.

**What I read:** Dambre et al. 2012 (Zotero `3XY25P4W`), the main text in full; Wringe et al. 2025 (Zotero `RR85PG6D`), §8.1. **Not read:** Dambre's supplementary material, which gives the rationale for their noise threshold and the treatment of a bias term; Kubota et al. 2021 (Phys. Rev. Research 3:043135), which extends IPC to noisy and non-i.i.d. inputs and isn't in Zotero. Anything below that depends on those is marked.

---

## 1. What IPC is (Dambre et al. 2012)

- **Capacity for one function.** Drive the system with i.i.d. input u(t) and record N state variables x(t). For a target z(t) that is a function of past inputs, fit the best linear readout and set C[z] = 1 − min MSE / ⟨z²⟩ (their eq. 5). C lies between 0 and 1: 0 if the states can't reconstruct z at all, 1 if some linear combination of them equals z. Because the readout is linear, a nonzero capacity for a nonlinear z means the nonlinearity happened inside the reservoir.
- **The basis.** For u uniform on [−1, 1], the targets are products of normalized Legendre polynomials of the past inputs, y_{d}(t) = Π_i P_{d_i}(u(t−i)), with at least one d_i > 0 (their eq. 12). These functions are orthogonal, so their capacities measure independent things and can be added. The total degree Σ d_i sorts them: degree 1 is linear memory (exactly Jaeger's memory capacity at each delay), degree 2 includes u(t−i)·u(t−j) and P₂(u(t−i)), and so on.
- **The bound (their Theorems 4 and 7).** The sum of capacities over any orthogonal set is at most N. It equals N when the system has fading memory and its N state variables are linearly independent, with the basis complete. Their reading: all such systems "have in principle the same total normalized capacity"; what differs is how it is split between memory and nonlinearity.
- **Summaries (their eqs. 13–14).** The linear share L = (degree-1 capacity)/N, and the nonlinearity NL = (capacity weighted by degree)/N. Across their three example systems, raising the input strength moves capacity from linear memory to higher degrees: a "fundamental trade-off" between memory and nonlinearity.
- **Finite data.** Each measured capacity is biased upward by chance fits. They ran T = 10⁶ steps and set to zero every capacity below a threshold ε (1.7 × 10⁻⁴ for their 50-unit echo-state network), with the rationale in the supplementary material (not read). They measured degrees up to 9.
- **Noise.** Capacity spent on functions of an unobserved noise input is lost to the signal, and more so the more nonlinear the system (their Fig. 4).
- **Wringe's view (§8.1.2–8.1.3):** IPC is the general form of memory capacity; NARMA-N is only a proxy for "memory capacity N". This was the reason to prefer IPC over NARMA-n (TD22).

## 2. What IPC adds to this thesis

1. **It generalizes a prediction the theory already makes.** The theory's P5 (Memory capacity, readout retrained): in a linear, noise-free reservoir with a retrained readout, removing one neuron costs exactly one unit of memory capacity, "independent of α". With state noise, the theory says the linear loss falls below 1 "by an α-dependent amount". The plan lists P5 as the "could" tests LF5/IV1, and memory capacity under cumulative dropout as SP1–SP3/CD2 (Appendix C).
2. **It says where that capacity goes (Claude's reading of Dambre's theorem, not tested).** The SPIRES reservoir is deterministic, and with a finite GL window (L = 1024) its state depends only on the input history, so it should have fading memory. If its states are linearly independent, Dambre's Theorem 7 puts the total at N for the intact reservoir and N − f·N for the faulty one. So the *total* loss per removed neuron would be exactly 1 at every α, also for the spiking reservoir. What the theory calls "state noise" (the spike-train fluctuations the linearization drops) is, in this deterministic system, a nonlinear function of the input, so IPC should count it as higher-degree capacity rather than lose it. **The α-dependence would then be in how the loss is split** by degree and by delay, not in its total. That is a sharper, testable version of P5.
3. **It explains Mackey-Glass results without a second task.** Mackey-Glass needs nonlinear functions of the last ~17–34 inputs. If a low α moves capacity toward long delays, where Mackey-Glass has nothing to use, the IPC profile shows it directly. That gives a mechanism for H4 (fault-free performance against α) and for any α-dependence in H1.
4. **It separates the reservoir's loss from the readout's.** H1 uses a frozen readout. IPC, by definition, refits the readout per function, so it measures what the faulty reservoir can still compute. The gap between the two is the part of the damage a retrained readout would recover.

## 3. Proposed design (each choice is a decision in Section 6)

- **Configurations (I2):** the calibrated configuration of each order α = 0.1, …, 1.0, as method D produces it for Mackey-Glass. No separate calibration for IPC: it measures the reservoir as calibrated for the task.
  - Intact, and with random neuron dropout at f ∈ {0.1, 0.2, 0.4}, the fractions H3 uses.
  - Faults by the plan's fault protocol (FP1: fault before the run, then washout), readout refitted per function.
  - Seeds: 10 per (α, f), drawn from the main-sweep seeds.
- **Gate (I2):** IPC at α < 1 only after gate G2, like the fractional task error. IPC at α = 1 can run once the α = 1 reference is fixed.
- **Input (I3):** i.i.d. uniform on [−a, a] with a = 0.374, so its standard deviation, 0.216, equals that of Mackey-Glass's encoded input tanh(x − 1) (DEBT TD5). The Legendre polynomials are taken of u/a. Mackey-Glass's input has mean −0.065 and is strongly autocorrelated, while this one has mean 0 and none, so the operating point may shift.
  - **Activity check:** at every IPC run, report the mean rate, silent share, mean-driven share and g₀·G_DC beside the configuration's Mackey-Glass values. If they fall outside Stage 3's bands, the IPC numbers are reported as "at a shifted operating point", not rerun.
- **Basis (I4), proposed truncation:**

  | total degree | delays covered | functions |
  |---|---|---|
  | 1 | 1–2048 (twice L; above Dale's 2N = 800) | 2048 |
  | 2 | all pairs and squares within 64 | 2080 |
  | 3 | within 16 | 816 |
  | 4 | within 8 | 330 |
  | 5 | within 6 | 252 |

  That is about 5500 targets. The windows shrink with degree because the count grows roughly as (window)^degree. Dambre went to degree 9 for N = 50, and the hard threshold of a spiking neuron may put capacity at high degrees, so the measured total may fall short of N. That shortfall is reported, not hidden.
- **Estimator (I5):**
  - Capacity in-sample over T = 10⁶ steps after the standard washout of 5120 (WO1 applies), as Dambre does. Ordinary least squares, with a bias column (it doesn't change the capacity of the zero-mean targets in the limit; the supplementary's treatment not read), and λ fixed at the bottom of our grid only if needed for numerics.
  - **Null threshold (Claude's proposal):** in the same run, compute the same basis on a second, independent uniform sequence that is never fed to the reservoir. Its capacities are pure chance fits, about N/T = 4 × 10⁻⁴ each. Set ε at the 99.9th percentile of these null capacities, per degree. This replaces Dambre's ε, whose rationale I haven't read.
  - **Long tails (Claude's concern, specific to fractional orders):** power-law memory may spread degree-1 capacity thinly over many delays, each term below ε but adding up to a lot. Truncation would then undercount memory most at low α, exactly where it matters. So for degree 1, also report the bias-corrected sum per delay band (Σ (C_k − null mean) over, say, 1–32, 33–256, 257–2048), with its null spread, instead of truncating term by term.
- **Readout state (I6):** the post-reset V, as in the task readout, so the IPC and task numbers describe the same states. The theory's memory-capacity formulas use the free potential, and its note on the post-reset readout ("Readout state is the post-reset V") says to "expect deviations from this filter in measured direct losses and MC". Measuring the free potential as well is possible only if SPIRES exposes it (not checked).
- **What is reported (I7):** per (α, f) and seed:
  - the total measured capacity;
  - its split by degree;
  - the degree-1 profile C_k against delay k;
  - L and NL;
  - for faults, the loss per removed neuron, in total and by degree, against P5's 1.

## 4. Cost (Claude's estimate, to be timed before any submission)

- **Simulation:** on ORCA, Stage 1's `mg_run` took about 30 s for about 30 000 steps with 60 runs in parallel, so about 1 ms per step at α = 1. A 10⁶-step run would be about 17 min. α < 1 is untimed here.
- **Capacities, streamed during the run:** accumulate XᵀX (401 × 401) and Xᵀz for every target, so no state matrix is stored. That is about 401 × 5500 multiply-adds per step, roughly 2 × 10¹² per run, a few minutes on one core. Both the null and the real targets are included.
- **Total for the design above:** 10 orders × 4 fault levels × 10 seeds = 400 runs, about 400 × 20 min ≈ 130 CPU-hours, about 2–3 hours of wall time on one 64-core ORCA node. Intact only (I2's smaller option): 100 runs, about 35 CPU-hours, under 1 hour.
- **First step if approved:** one timed 10⁶-step run at α = 1 and at α = 0.1 on the reference, cost quoted before it is submitted.

## 5. Code needed

- **An i.i.d. input source in the harness**, beside Mackey-Glass's, with its seed recorded in the run JSON.
- **An IPC accumulator:** the Legendre basis over the delay windows, streamed XᵀX and Xᵀz, the null sequence, capacities at the end, all in a new run program (for example `tasks/ipc/ipc_run.c`) with the same JSON layout and provenance as `mg_run`.
- **Tests:**
  - a linear reservoir with known memory capacity (the theory's Table "tab:mc" setup) recovers it at degree 1;
  - a system with a known nonlinearity (for example a state that is exactly u(t−1)·u(t−2)) gives capacity 1 for that function and about 0 elsewhere;
  - the total for a small linear reservoir equals N;
  - the null capacities have mean close to N/T;
  - Mackey-Glass's `mg_run`, `mg_op2` and `mg_wo1` outputs stay byte-identical.
- **SPIRES itself is unchanged.** Faults use the existing `spires_fault_neuron`.

## 6. Decisions for the user

Each one is a plain question; my recommendation is in brackets.

- **I1. Role:** is IPC a supporting measurement (descriptive, plus one pre-registered prediction: the total loss with a retrained readout is about 1 per neuron at every α, and the α-dependence is in the split), or a new hypothesis with a pass rule? [supporting, with the prediction stated before any data]
- **I2. Scope:** intact reservoirs at every α only, or also the faulty ones at f = 0.1, 0.2, 0.4? And IPC at α < 1 only after G2? [both intact and faulty, since the faulty runs carry the P5 test; yes, after G2]
- **I3. Input:** uniform on ±0.374 (Mackey-Glass's spread), with the activity check reported beside each run? [yes]
- **I4. Basis:** the truncation in the table above, fixed after the timed run? [yes]
- **I5. Estimator:** in-sample over 10⁶ steps with the null-sequence threshold, plus band sums for degree 1? [yes]
- **I6. Readout state:** post-reset V only, or also the free potential if SPIRES can give it? [post-reset V; the free potential only if it is already exposed]
- **I7. Reporting:** the per-run list in Section 3? [yes]

## 7. Risks

- **The measured total may fall well short of N** if the spiking nonlinearity puts much capacity above degree 5, or outside the windows. Then "the loss is 1 per neuron" can't be checked on the total, only on the measured part. The shortfall itself is reported per α.
- **Operating-point shift:** the i.i.d. input isn't Mackey-Glass's, so IPC describes the reservoir near, not at, its task operating point. The activity check shows how near.
- **The null threshold and the band sums are my constructions,** not Dambre's. Dambre's own threshold rationale (supplementary) should be read before I5 is settled.
- **Cost grows with T and the windows,** so the timed run comes first.

## References

- Dambre, J., Verstraeten, D., Schrauwen, B. & Massar, S. (2012). Information processing capacity of dynamical systems. *Sci. Rep.* 2:514. Main text read; supplementary not read.
- Wringe, C., Trefzer, M. & Stepney, S. (2025). Reservoir computing benchmarks: a tutorial review and critique. arXiv:2405.06561. §8.1 read.
- Jaeger, H. (2002). Short term memory in echo state networks. GMD Report 152. Cited through Dambre and the theory; not read here.
- Kubota, T., Takahashi, H. & Nakajima, K. (2021). Unifying framework for information processing in stochastically driven dynamical systems. *Phys. Rev. Research* 3:043135. Cited through Wringe; not read, not in Zotero.
