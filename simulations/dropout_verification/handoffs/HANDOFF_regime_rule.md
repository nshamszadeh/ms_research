# Handoff: choosing a justifiable firing-regime (activity) rule for calibration

> **Done 2026-12-22.** The user chose method D: match every order to the α = 1 task optimum. Plan §5.2 holds the decision; DEBT TD20 holds the record. Implementation continues from `handoffs/HANDOFF_calibration_method_D.md`. This file is kept for the record.

**For:** an agent session whose only job is to help the user choose the rule that says when a calibrated reservoir is "in the right firing regime", with every part of it justified by the literature or by what the measurements need. Then carry the choice out. This is DEBT TD20, the part about the activity rule.

**Written:** 2026-12-21 by Claude, at the end of the decisions session (`handoffs/HANDOFF_open_decisions.md`), which did the groundwork summarised below.

**Paths:** relative to `ms_research/simulations/dropout_verification/` (the simulation folder) unless they start with `ms_research/`. Plan = `ms_research/technical_documents/fault_theoretical_analysis/simulation_plan.md`; metrics document = `ms_research/technical_documents/metrics/experiment_metrics.tex`; theory = `neuron_dropout_FOR.tex` in the same folder as the plan.

## Read first

1. **This file.**
2. **`handoffs/HANDOFF_general_simulations.md`, "Rules that are not obvious from the code".** They apply here too.
3. **`handoffs/HANDOFF_open_decisions.md`, "How the user wants to work" and "Rules for this task".** They apply here too. In short:
   - ask plain questions, one at a time, with no abbreviation-heavy multiple choice;
   - point to what to read;
   - label recommendations as such and don't press;
   - judge per seed and list every miss;
   - verify before claiming;
   - draft plan and metrics text and edit only after approval;
   - edit with Edit/Write;
   - log every task in `ms_research/ai_usage_logs/<date>.md`;
   - list changed files;
   - no git writes.
4. **`DEBT.md`, TD20** (the whole entry) and its reading-guide entry. TD20 holds the probe results, the silent-neuron finding, the literature read so far (with quotes and page numbers) and the options. This file summarises it but doesn't replace it.
5. **`RESULTS.md`**, the two newest entries: "Firing-regime descriptors: irregularity and synchrony in OP2" and "OP1 feasibility probe at α = 1".
6. **`GLOSSARY.md`** for any term below.

## The question, in plain words

Calibration (OP1, plan §5.2) tunes three knobs per fractional order α: `bias`, `input_strength` and `spectral_radius`. It has two targets:
- **an activity rule:** now ≥ 70% of all N = 400 neurons firing at 0.02–0.15 spikes per step;
- **a gain target:** g₀·G_DC within 5% of a common value, proposed 0.8 (plan decision D1a).

Both must hold at every α, so that the orders are compared at a matched operating point (plan decision D1, option b, decided).

The user doesn't want to keep the 70% / 0.02–0.15 rule as it stands. In their words (2026-12-18):

> "I think a solid choice is to have an activity rule we can justify by previous work and literature, i.e. citation, rather than an arbitrary choice of at least 70% of neurons firing between 0.01 and 0.15 spikes per step."

Note: the plan's band is 0.02–0.15. The user wrote 0.01.

They also asked:

> "what is the deal with the silent neurons? I feel we shouldn't count them if they are silent by default, but wouldn't adjusting the gain change the number of silent neurons?"

**This session should produce:**
- a rule whose every component has a cited basis or a stated measurement reason;
- the numeric cutoffs and how each was chosen;
- the decision on how to count silent neurons.

The gain target (D1a) is *not* this session's decision, but it depends directly on the rule: the probes show that the activity rule caps the reachable gain. So report, for each candidate rule, the highest g₀·G_DC that meets it at each α tested.

## What is already known

### The conflict that started this (probe, 2026-12-18)
- **α = 1.** With the plan's rule met, the highest g₀·G_DC found is 0.530, 0.550 and 0.571 on seeds 1–3, at `spectral_radius` 1.0, `input_strength` 1.0, `bias` 0.08.
- **α = 0.3.** The rule is met only at the lowest `spectral_radius` tried, giving 0.442, 0.444 and 0.447 on seeds 1–3. So under the plan's rule, a common target can be at most about 0.44.
- **α = 0.1 and 0.2 are untested.** A probe there is pending the user's approval and was held until the rule is chosen.
- **Raising the gain spreads the rates both ways.** At g₀·G_DC 0.79 (α = 1), 16% of neurons are silent and 32% fire above 0.15 per step.
- **The starting point needs a probe.** DC normalization (scaling α = 1 knob values by G_DC(1)/G_DC(α)) overshoots `spectral_radius` about threefold at α = 0.3, so the calibration driver must start from a probe.

### Silent neurons are mostly made by the recurrence
- At α = 1, seed 1, `input_strength` 0.6, the silent count grows 2 → 17 → 58 as `spectral_radius` goes 0.5 → 1.0 → 1.5.
- The sets are nested: neurons silent at a lower setting stay silent at higher ones.
- At α = 0.3 the silent fraction rises from 1.5% to 21%.
- So "don't count silent neurons" would let a higher gain pass simply by silencing neurons.
- A defensible version, proposed but not decided: call a neuron "silent by default" if it is silent with the recurrence switched off (`spectral_radius` 0, same seed and input), exclude only those, and count the rest. This ties to TD1, the open definition of "active".

### Literature already read in full (details and page numbers in DEBT TD20)
- **Brunel (2000)** defines the asynchronous irregular (AI) state:
  - stationary global activity, with irregular single-neuron firing;
  - irregularity measured by the CV of interspike intervals, "close to or higher than one" (p. 188);
  - the AI state is where its stationary linear-stability analysis applies.
- **Kumar et al. (2008), §2.6** defines the descriptors:
  - CV² of ISIs;
  - mean pairwise spike-count correlation in 2 ms bins, with a warning that it depends on bin size;
  - it gives **no numeric cutoffs**.
- **Maass et al. (2002)** matched the "level of firing activity" across the circuits it compared. That is a precedent for matching, but it gives no band.
- **Vincent-Lamarre et al. (2020)** describes its reservoir by regime, not by a rate band.
- **Not usable:** Srinivasan et al. (2025), a rate model. Ostojic (2014), seen as abstract only, and contested.
- **Conclusion so far:**
  - no source gives a rate band or an active-neuron fraction;
  - the citable basis is the regime: irregular, asynchronous, stationary;
  - the theory document also assumes "a stationary asynchronous state";
  - any numeric cutoffs are still ours to justify.

### Candidate reading list (given to the user 2026-12-19; citations verified, contents NOT read)
Only abstracts and metadata were seen, so what each paper is said to offer is a guess from its abstract until someone reads it. Only Teka 2014 is in the user's Zotero library.

| Paper | Could justify |
|---|---|
| van Vreeswijk & Sompolinsky 1996, *Science* 274:1724 | the balanced, irregular state |
| Renart et al. 2010, *Science* 327:587 | "asynchronous" despite shared input; maybe the best definition to cite |
| Shinomoto, Shima & Tanji 2003, *Neural Comput.* 15:2823 (LV); their 2009 *PLoS Comput. Biol.* follow-up (LvR) | irregularity measures less sensitive to rate changes driven by the input |
| Rajan, Abbott & Sompolinsky 2010, *Phys. Rev. E* 82:011903 | input suppresses internal fluctuations (rate model) |
| Lajoie, Lin & Shea-Brown 2013, *Phys. Rev. E* 87:052901 | spiking networks driven by a time-varying signal |
| Cohen & Kohn 2011, *Nat. Neurosci.* 14:811 | how to measure correlation; bin dependence |
| de la Rocha et al. 2007, *Nature* 448:802 | correlation rises with rate, so a correlation cutoff interacts with rates |
| Roxin et al. 2011, *J. Neurosci.* 31:16217 | the shape of the rate distribution (lognormal) as the rate part of the rule |
| Shoham, O'Connor & Segev 2006, *J. Comp. Physiol. A* 192:777 | many real neurons are nearly silent |
| Legenstein & Maass 2007, *Neural Netw.* 20:323 | spiking reservoirs; edge of chaos; a computational alternative to an activity rule |
| Bertschinger & Natschläger 2004, *Neural Comput.* | the same idea for binary/rate networks |
| Schrauwen et al. 2008, *Neurocomputing* 71:1159 | intrinsic plasticity: a per-neuron activity target (abstract not seen) |
| Teka, Marinov & Santamaria 2014, *PLoS Comput. Biol.* 10:e1003526 (in Zotero) | the fractional order changes interval variability, so one CV cutoff may not mean the same at every α |

Claude suggested starting with Renart 2010, Rajan 2010, Roxin 2011 and Legenstein & Maass 2007. Ask the user what they have read before summarising papers to them. If you read one, record quotes with page numbers in DEBT TD20, as was done for Brunel and Kumar.

**Getting PDFs:**
- Zotero storage is `~/win/Zotero/storage/<key>/`; the database is `~/win/Zotero/zotero.sqlite`. Copy it before querying, since Zotero may hold a lock.
- Extract PDF text with `mutool draw -F txt`.
- Web-fetch subagents can download PDFs but could not extract their text. Do the extraction locally.

### What the regime measures showed on the 33 probe points (RESULTS, "Firing-regime descriptors")
- **Irregularity mostly follows `input_strength`, not the gain.** Mean CV at α = 1 is 0.47–0.59 at input 0.3 and 0.99–1.24 at 1.5–2.5. At α = 0.3 it is 0.97–1.18.
- **Correlation rises with `input_strength` and bin width.** Part of it is input-locked: every neuron receives the same Mackey-Glass signal. Brunel's and Kumar's asynchronous state assumes no shared time-varying input. This has not been separated out yet.
- **Irregularity and synchrony alone would accept the high-gain points.** At g₀·G_DC 0.79 the network is asynchronous (correlation 0.0001 at 1-step bins), but its rates are badly spread. So the rule needs a rate-spread or silent-fraction part as well.

## Open technical questions this session will meet

1. **Input-locked correlation versus network synchrony.** Options to weigh:
   - run the same reservoir and seed with the recurrence off (`spectral_radius` 0) and compare its correlation;
   - remove the input-locked part, for example by correlating residuals after subtracting each neuron's input-driven mean response, or by a shuffle across repeated input presentations.
   
   Renart 2010, Lajoie 2013 and Rajan 2010 may say how others handle this.
2. **CV is inflated when the input changes a neuron's rate over time.** Local measures (Shinomoto's LV) compare neighbouring intervals and are less affected. `harness/regime.c` computes only the CV now; adding LV is a small change.
3. **Per-neuron values are not stored.** `regime` in the OP2 JSON holds population summaries only. A rule judged per neuron (for example "≥ x% of neurons have CV ≥ y") needs `regime.c` to write per-neuron CV, and then a rerun.
4. **The rate-spread part of the rule.** For example: a silent fraction, a fraction above a saturation rate, or the shape of the distribution (Roxin 2011). Each cutoff needs a basis.
   - A measurement-based basis is available: γ (the gain by replay) needs enough spikes to estimate, and OP2's γ step-size agreement (TD9) gets worse at sparse operating points.
   - The probe data show this: γ agreement is 65–87% at α = 1's denser points and 92–96% at the α = 0.3 points meeting the plan's rule.
5. **Is one cutoff fair at every α?** Teka 2014 suggests the fractional order changes interval statistics. The rule must be the same procedure at every α (D1), but whether its cutoffs should be identical is a question to raise.
6. **Stationarity is already measured** (OP3, provisional details in TD18). Brunel's "stationary global activity" can point there.
7. **Silent-by-default definition** (above), and how it interacts with TD1 ("active").

## Tools that exist

- **`tasks/mackey_glass/mg_op2 <config> <seed> <out.json>`** (about 70–80 s per run, single-threaded). It writes, among other things:
  - per-neuron `rate`, `gamma`, `flag`, `I_mean`, `Vbar`;
  - `g0_GDC`, `frac_in_band_0.02_0.15`, `frac_silent`, `frac_active_gamma_ok`;
  - `td9_variants`, `op3`;
  - `regime`: `cv_mean`, `cv2_mean`, `cv_median`, `n_cv`, and `corr_mean_by_bin` at 1, 2, 5 and 10 steps, with pair counts.

  See `README.md` for the run command and environment.
- **`harness/regime.{h,c}`**: the CV and correlation code. Its tests are `tests/tasks/regime_unit.c` and `regime_check.py` (numpy recomputation), run by `tests/tasks/run_op2.sh`. Rerun that script after any change.
- **`tasks/mackey_glass/mg_run`**: activity only, about 10 s at α = 1 and about 15 s at α = 0.3.
- **`analysis/op1_probe.py`**: the probe driver. It takes a grid in α = 1 units, DC-normalized; options `--sr`, `--inp` and `--bias` set the grid. It runs activity at every point, OP2 at candidates and extra seeds at the best points. It is resumable and writes `summary.json`. Its scoring uses the plan's rule, so a new rule needs a new scoring step.
- **The saved probe outputs: `results/op1_probe_2026-12-18/`.** This is laptop-only (gitignored). Its `README.md` maps the subfolders. Its 33 `*_op2r.json` files can be rescored under any candidate rule without new simulation, as long as the rule uses only fields already stored. Start there.

## Compute

- **Ask before any new simulation runs.** The laptop was approved for the 2026-12-18 probes only.
- Quote a cost in CPU-minutes first, from the timings above, and use about 6 parallel jobs.
- Rescoring saved JSONs is free; do it without asking.
- Run single-threaded.
- Calibration itself (OP1) is not this session's to start.

## What to deliver, once the user chooses

1. **`DEBT.md` TD20.**
   - Record the rule as "decided (user, <date>): …" in their words, with each component's basis and cutoff.
   - Update the summary row and the reading guide.
   - TD20 stays open until D1a (the target) is also set. Say so.
2. **Plan text for approval:** §5.2 "Calibration across α" (the rule, how silent neurons count, step 1 starting from a probe), §9 (D1a's row, if the user also sets the target), and RB3, whose 0.6 and 0.95 variants need restating. Draft only; edit after approval.
3. **Code.**
   - Implement the rule's measurement in `harness/regime.c` or `op2.c`, with known-answer tests in the style of `regime_unit.c`.
   - Make `op1_probe.py` score with it.
   - Rerun `run_op2.sh`. Record any changed numbers in `RESULTS.md`, saying what they were before.
4. **Rescore the saved probe points under the chosen rule.** Report the highest g₀·G_DC meeting it at α = 1 and α = 0.3, per seed. Then ask whether to probe α = 0.1 and 0.2 before a target is set.
5. **Update `handoffs/HANDOFF_open_decisions.md`, TD20 entry,** so the decisions session can take D1a, TD9 and TD21 forward. Update `handoffs/HANDOFF_general_simulations.md`'s next steps.
6. **Usage log and changed-files list,** as always.

## Suggested first move

Report back briefly. Ask which of the candidate papers the user has read, or wants to discuss, and what they took from them. The decisions session's last offer, not yet taken up, was to draft two or three candidate rules and score them on the saved probe points. Each would combine a cited regime part (irregularity, asynchrony, stationarity) with a rate-spread or silent-fraction part, with cutoffs justified by the measurements. Offer that again, but let the user's reading lead.
