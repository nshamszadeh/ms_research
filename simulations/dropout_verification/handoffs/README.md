# Handoffs

Starting documents for new agent sessions on the dropout simulations. Each one is named `HANDOFF_<purpose>.md`. Start a session by pointing the agent at the one that matches its job.

| File | For a session that… | Written / last updated |
|---|---|---|
| `HANDOFF_general_simulations.md` | does the simulation work in general. Read it first whatever the job: it has the project summary, the rules every session follows, where things stand and the next steps. Update it at the end of every session | 2026-12-17; pointers 2026-12-21 |
| `HANDOFF_open_decisions.md` | helps the user settle the open decisions in `DEBT.md` (how they want to be asked, each decision's state, what to change once it is made) | 2026-12-17; TD20 notes 2026-12-21, 2026-12-22 |
| `HANDOFF_regime_rule.md` | **Done 2026-12-22** (method D chosen). Did only one of those decisions: choosing a literature-justified firing-regime (activity) rule for calibration (DEBT TD20) | 2026-12-21; done 2026-12-22 |
| `HANDOFF_orca_setup.md` | **Done 2026-12-24** (ORCA is ready). Got ORCA ready for calibration: code and build there, tests and H1 passing, Python with numpy, scipy and Optuna, Slurm templates, measured run times. No calibration runs | 2026-12-24; done 2026-12-24 |
| `HANDOFF_calibration_method_D.md` | implements and runs the calibration across α by method D (plan §5.2): the α = 1 Mackey-Glass reference (Optuna search on ORCA), then matching every order to it. **On hold (2026-12-28)** until `HANDOFF_narma_viability.md` reported which task comes first; that study was dropped 2026-12-29 and Mackey-Glass stays (DEBT TD22), so the hold now rests only on the calibration decisions in `HANDOFF_first_task_decisions.md` (F1 and others). Its "ORCA: what is ready" section has the paths, environment, job template, run times and the Optuna seeding requirement | 2026-12-22; ORCA, Optuna and gate 2026-12-22 to 2026-12-24; ORCA ready 2026-12-24 |
| `HANDOFF_first_task_decisions.md` | continues the decisions session of 2026-12-28 and 2026-12-29: whether Mackey-Glass can stay the first task (its regime measured: about half mean-driven; low-order activity matchable), the plan corrections D1–D7 (applied 2026-12-29: the theory assumes mean-driven neurons; the rate band retired), and the calibration decisions that keeping Mackey-Glass needs (F1, TD9's G spread, F6). Mackey-Glass was kept on 2026-12-29, so these are now the next decisions | 2026-12-29; first task decided 2026-12-29 |
| `HANDOFF_narma_viability.md` | decides whether NARMA-n can replace Mackey-Glass as the first task (never an extra task), after Mackey-Glass's best error came out mean-driven and at the `input_strength` edge. Fixes viability criteria with the user, measures both tasks the same way at α = 1 only, and writes a decision document that also covers the case where neither is satisfactory. **Closed 2026-12-29: NARMA-n dropped by the user before any NARMA code or run; Mackey-Glass stays the first task, with information processing capacity to be added as a measure (DEBT TD22, TD23; `ms_research/technical_documents/fault_theoretical_analysis/ipc_note.md`). Kept as a record** | 2026-12-28; closed 2026-12-29 |

**Conventions:**
- Paths inside a handoff are relative to the simulation folder (`ms_research/simulations/dropout_verification/`) unless they start with `ms_research/`.
- A handoff for a narrower job assumes the general handoff's rules, and says what it adds.
- When a session's job is finished, mark its handoff as done at the top rather than deleting it, and remove its row's pointer from the other handoffs.

These files were in the simulation folder until 2026-12-21: `HANDOFF.md` is now `HANDOFF_general_simulations.md`, and `DECISIONS_HANDOFF.md` is now `HANDOFF_open_decisions.md`. Usage logs before that date use the old names.
