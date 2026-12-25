#!/usr/bin/env python3
"""Optuna smoke test for the calibration driver (HANDOFF_orca_setup.md, step 9).

No simulations. A synthetic objective (a quadratic in the log-scaled knobs)
over plan §5.2's Stage 1 ranges, searched the way Stage 1 will search:
TPE, multivariate, constant liar, 40 random startup trials, sampler seed
20261222, synchronous batches of 20 (ask 20, evaluate, tell in trial order),
the saved probe point enqueued in the first batch, journal file storage.

Checks, each run in separate processes:
  replay  two searches with the same seed ask for identical parameters,
          trial for trial (5 batches, 100 trials);
  resume  a search stopped after k batches and restarted from its journal
          gives the same 100 trials as an uninterrupted one, for every
          k = 1..4. (The handoff asked for k = 2 only, but k = 2 is 40
          trials, exactly where TPE takes over from the random startup
          trials: TPE's own random state has not been used yet, so a
          restart at k = 2 cannot show that it is lost. First run,
          2026-12-24, job 361809: both schemes passed at k = 2.)
  control a search with another seed must ask for different parameters,
          or the comparisons above prove nothing.

Two seeding schemes are tested, because Optuna keeps the sampler's random
state in memory only, not in the journal:
  once    one sampler per process, seeded with SEED (the obvious way);
  batch   a fresh sampler before every batch, seeded with SEED + batch index,
          so each batch depends only on the stored trials.
The driver must use a scheme whose replay and resume both pass.

Usage:
  optuna_smoke.py check OUTDIR             run every check, print verdicts
  optuna_smoke.py run JOURNAL SCHEME NBATCH  (internal) continue a search to
                                           NBATCH batches, then exit
"""
import json
import math
import os
import subprocess
import sys

SEED = 20261222
BATCH = 20
N_BATCHES = 5
N_STARTUP = 40
STUDY = "smoke"

# Plan §5.2, Stage 1 ranges, in alpha = 1 units.
RANGES = {
    "spectral_radius": (0.1, 5.0, True),
    "input_strength": (0.1, 12.0, True),
    "bias": (-0.15, 0.30, False),
}
ENQUEUED = {"spectral_radius": 1.5, "input_strength": 2.5, "bias": 0.11}
# Synthetic optimum, inside the ranges and away from the enqueued point.
OPT = {"spectral_radius": 0.9, "input_strength": 1.2, "bias": 0.05}


def objective(p):
    """Quadratic bowl in (log sr, log input, bias), each scaled to its range."""
    f = 0.0
    for k, (lo, hi, log) in RANGES.items():
        if log:
            x, x0, w = math.log(p[k]), math.log(OPT[k]), math.log(hi / lo)
        else:
            x, x0, w = p[k], OPT[k], hi - lo
        f += ((x - x0) / w) ** 2
    return f


def sampler(seed):
    import optuna
    return optuna.samplers.TPESampler(
        seed=seed, multivariate=True, constant_liar=True, n_startup_trials=N_STARTUP)


def run(journal, scheme, n_batches, seed=SEED):
    global SEED
    SEED = seed
    import warnings
    import optuna
    from optuna.distributions import FloatDistribution
    from optuna.storages import JournalStorage
    from optuna.storages.journal import JournalFileBackend

    warnings.filterwarnings("ignore", category=optuna.exceptions.ExperimentalWarning)
    optuna.logging.set_verbosity(optuna.logging.WARNING)
    storage = JournalStorage(JournalFileBackend(journal))
    study = optuna.create_study(study_name=STUDY, storage=storage, direction="minimize",
                                load_if_exists=True, sampler=sampler(SEED))
    if not study.trials:
        study.enqueue_trial(ENQUEUED)
    dists = {k: FloatDistribution(lo, hi, log=log) for k, (lo, hi, log) in RANGES.items()}
    states = {t.state.name for t in study.trials}
    if states - {"COMPLETE", "WAITING"}:
        sys.exit(f"journal holds trials in states {sorted(states)}: not at a batch boundary")
    done = sum(t.state.name == "COMPLETE" for t in study.trials)
    if done % BATCH:
        sys.exit(f"{done} complete trials: not a whole number of batches")
    for b in range(done // BATCH, n_batches):
        if scheme == "batch":
            study.sampler = sampler(SEED + b)
        trials = [study.ask(dists) for _ in range(BATCH)]
        values = [objective(t.params) for t in trials]
        for t, v in zip(trials, values):  # tell in trial order
            study.tell(t, v)


def sequence(journal):
    import optuna
    from optuna.storages import JournalStorage
    from optuna.storages.journal import JournalFileBackend
    optuna.logging.set_verbosity(optuna.logging.WARNING)
    study = optuna.load_study(study_name=STUDY,
                              storage=JournalStorage(JournalFileBackend(journal)))
    return [[t.number, t.state.name, {k: t.params[k].hex() for k in sorted(t.params)},
             None if t.value is None else t.value.hex()]
            for t in sorted(study.trials, key=lambda t: t.number)]


def sub(*args):
    # A separate interpreter for every search, so nothing is shared in memory.
    subprocess.run([sys.executable, os.path.abspath(__file__), "run", *map(str, args)],
                   check=True)


def first_difference(a, b):
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return f"first difference at trial {i}: {x[2]} vs {y[2]}"
    return f"lengths {len(a)} vs {len(b)}" if len(a) != len(b) else None


def check(outdir):
    import optuna
    os.makedirs(outdir, exist_ok=True)
    print(f"optuna {optuna.__version__}; storage JournalStorage(JournalFileBackend); "
          f"TPE multivariate, constant_liar, n_startup_trials {N_STARTUP}, seed {SEED}; "
          f"{N_BATCHES} batches of {BATCH}")
    verdicts = {}
    for scheme in ("once", "batch"):
        names = ["a", "b", "ctrl"] + [f"r{k}" for k in range(1, N_BATCHES)]
        j = {k: os.path.join(outdir, f"{scheme}_{k}.journal") for k in names}
        for path in j.values():
            if os.path.exists(path):
                os.remove(path)
        sub(j["a"], scheme, N_BATCHES)
        sub(j["b"], scheme, N_BATCHES)
        sub(j["ctrl"], scheme, N_BATCHES, SEED + 1000)
        for k in range(1, N_BATCHES):
            sub(j[f"r{k}"], scheme, k)          # stop after k batches ...
            sub(j[f"r{k}"], scheme, N_BATCHES)  # ... restart from the journal and finish
        a = sequence(j["a"])
        with open(os.path.join(outdir, f"{scheme}_sequence.json"), "w") as f:
            json.dump(a, f, indent=1)
        ok_n = len(a) == N_BATCHES * BATCH and all(t[1] == "COMPLETE" for t in a)
        enq = a[0][2] == {k: float(v).hex() for k, v in sorted(ENQUEUED.items())}
        checks = [("replay", "b")] + [(f"resume after {k}", f"r{k}") for k in range(1, N_BATCHES)]
        ok_resume = True
        for name, key in checks:
            other = sequence(j[key])
            diff = first_difference(a, other)
            ok = ok_n and diff is None
            if name == "replay":
                verdicts[(scheme, "replay")] = ok
            else:
                ok_resume &= ok
            print(f"  {scheme:<5} {name:<15} {len(other)} trials: "
                  f"{'identical' if diff is None else diff}  {'pass' if ok else 'FAIL'}")
        verdicts[(scheme, "resume")] = ok_resume
        ctrl = sequence(j["ctrl"])
        n_same = sum(x[2] == y[2] for x, y in zip(a[1:], ctrl[1:]))  # trial 0 is enqueued in both
        ok_ctrl = n_same == 0
        verdicts[(scheme, "control")] = ok_ctrl
        print(f"  {scheme:<5} {'control':<15} seed {SEED + 1000}: {n_same} of {len(a) - 1} "
              f"non-enqueued trials equal to seed {SEED}'s (want 0)  {'pass' if ok_ctrl else 'FAIL'}")
        best = min(a, key=lambda t: float.fromhex(t[3]))
        print(f"  {scheme:<5} trial 0 is the enqueued point: {'yes' if enq else 'NO'}; "
              f"best value {float.fromhex(best[3]):.4g} at trial {best[0]} "
              f"({ {k: round(float.fromhex(v), 4) for k, v in best[2].items()} })")
    good = [s for s in ("once", "batch")
            if verdicts[(s, "replay")] and verdicts[(s, "resume")] and verdicts[(s, "control")]]
    print(f"schemes passing replay, every resume and the control: {', '.join(good) if good else 'none'}")
    return 0 if good else 1


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "check":
        sys.exit(check(sys.argv[2]))
    if len(sys.argv) in (5, 6) and sys.argv[1] == "run":
        run(sys.argv[2], sys.argv[3], int(sys.argv[4]),
            int(sys.argv[5]) if len(sys.argv) == 6 else SEED)
        sys.exit(0)
    sys.exit(__doc__)
