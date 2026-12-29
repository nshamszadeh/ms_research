"""OP1 Stages 1 and 5: the Optuna search (plan §5.2, Stage 1 step 1).

Synchronous batches: ask a whole batch, evaluate it, tell the results in
trial order, then ask the next. A fresh TPESampler is made before every batch,
seeded seed + batch index, because Optuna's journal does not save the
sampler's random state (RESULTS "ORCA setup and H1 on ORCA", job 361827).
Settings (plan §5.2; D1d, Stage 1's set at gate G0 on 2026-12-28): TPE,
multivariate, constant liar, 100 random startup trials (40 before G0), seed
20261222, 48 batches of 20 (12 before G0; op1_lib.N_BATCHES); the probe point
enqueued as trial 0 in Stage 1, nothing enqueued in Stage 5.

Each trial carries the user attribute `batch`. Resume rules (the plan leaves
the mid-batch case to the driver; tested in tests/analysis/test_op1_search.py):
  - a complete batch (all its trials finished) is left alone;
  - a batch whose trials were all asked but not all told (job killed while
    the runs were going, or between tells): its parameters are in the
    journal, so the driver re-evaluates them (the runner reuses every run
    JSON already written) and tells the unfinished ones, in trial order. The
    final journal equals an uninterrupted search's;
  - a batch only partly asked (killed while asking, which takes
    milliseconds): its trials are marked FAIL with user attribute
    `discarded`, and the whole batch is asked again with the same seed. TPE
    ignores FAIL trials, so the re-asked batch equals the uninterrupted one.
    In batch 0 the enqueued point is enqueued again if it was consumed.
A trial whose runs failed (op1_runner: retried once) is told as FAIL with
user attribute `failed_runs`, never as a value.
"""
import math
import warnings

SEED = 20261222
BATCH = 20
N_BATCHES = 12
N_STARTUP = 40


def _optuna():
    import optuna
    warnings.filterwarnings("ignore", category=optuna.exceptions.ExperimentalWarning)
    optuna.logging.set_verbosity(optuna.logging.WARNING)
    return optuna


def sampler(seed, n_startup=N_STARTUP):
    optuna = _optuna()
    return optuna.samplers.TPESampler(seed=seed, multivariate=True, constant_liar=True,
                                      n_startup_trials=n_startup)


def open_study(journal, name):
    optuna = _optuna()
    from optuna.storages import JournalStorage
    from optuna.storages.journal import JournalFileBackend
    storage = JournalStorage(JournalFileBackend(journal))
    return optuna.create_study(study_name=name, storage=storage, direction="minimize",
                               load_if_exists=True, sampler=sampler(SEED))


def distributions(ranges):
    from optuna.distributions import FloatDistribution
    return {k: FloatDistribution(lo, hi, log=log) for k, (lo, hi, log) in ranges.items()}


def _batch_trials(study, b):
    return [t for t in study.get_trials(deepcopy=False)
            if t.user_attrs.get("batch") == b and not t.user_attrs.get("discarded")]


def _tell(study, t, value):
    """Tell frozen trial t its value, or FAIL with `failed_runs`."""
    from optuna.trial import TrialState
    if value is None or not math.isfinite(value):
        study._storage.set_trial_user_attr(t._trial_id, "failed_runs", True)
        study.tell(t.number, state=TrialState.FAIL)
    else:
        study.tell(t.number, value)


def _discard(study, t):
    from optuna.trial import TrialState
    study._storage.set_trial_user_attr(t._trial_id, "discarded", True)
    if t.state in (TrialState.RUNNING, TrialState.WAITING):
        study.tell(t.number, state=TrialState.FAIL)


def search(journal, name, ranges, evaluate_batch, *, seed=SEED, batch=BATCH, n_batches=N_BATCHES,
           n_startup=N_STARTUP, enqueue=None, stop_after=None, progress=None):
    """Run (or resume) the search to n_batches batches.
    evaluate_batch(b, params_list) -> list of values (None = failed trial).
    stop_after: (testing) return after this many batches are complete.
    Returns the study."""
    _optuna()
    from optuna.trial import TrialState
    study = open_study(journal, name)
    dists = distributions(ranges)
    unfinished = (TrialState.RUNNING, TrialState.WAITING)
    # A trial asked but killed before it got its batch attribute.
    for t in study.get_trials(deepcopy=False):
        if t.state == TrialState.RUNNING and "batch" not in t.user_attrs:
            _discard(study, t)
    for b in range(n_batches):
        if stop_after is not None and b >= stop_after:
            break
        tr = _batch_trials(study, b)
        if len(tr) == batch and all(t.state not in unfinished for t in tr):
            continue                                   # complete batch
        if 0 < len(tr) < batch:                        # killed while asking
            for t in tr:
                _discard(study, t)
            tr = []
        if not tr:
            if b == 0 and enqueue is not None and not any(
                    t.state == TrialState.WAITING for t in study.get_trials(deepcopy=False)):
                study.enqueue_trial(enqueue)
            study.sampler = sampler(seed + b, n_startup)
            for _ in range(batch):
                study.ask(dists).set_user_attr("batch", b)
            tr = _batch_trials(study, b)
        tr = sorted(tr, key=lambda t: t.number)
        values = evaluate_batch(b, [dict(t.params) for t in tr])
        for t, v in zip(tr, values):                   # tell in trial order
            if t.state in unfinished:
                _tell(study, t, v)
        if progress:
            progress(b, study)
    return study


def import_trials(journal, name, ranges, records, source):
    """Fallback F1 (plan §5.2): add an earlier search's valued trials to a new
    study whose ranges are widened, before its first batch, so TPE starts from
    them. records: trial_records() of the earlier search. Each imported trial
    carries user attributes `imported` (= source) and `src_number` (its number
    in the earlier search) and no `batch`, so search() never counts it as part
    of a batch. Idempotent: a resumed job finds every import already there and
    adds nothing. Refuses a study that already has trials of its own, a partial
    import, and a parameter outside the new ranges. Returns the number of
    trials imported (now or before)."""
    optuna = _optuna()
    study = open_study(journal, name)
    dists = distributions(ranges)
    valued = [r for r in records if r.get("state") == "COMPLETE" and r.get("value") is not None
              and math.isfinite(r["value"])]
    have = study.get_trials(deepcopy=False)
    imp = [t for t in have if t.user_attrs.get("imported") is not None]
    own = [t for t in have if t.user_attrs.get("imported") is None and not t.user_attrs.get("discarded")]
    if imp:
        if len(imp) != len(valued) or any(t.user_attrs["imported"] != source for t in imp):
            raise SystemExit(f"journal holds {len(imp)} imported trials, expected {len(valued)} from {source}")
        return len(imp)
    if own:
        raise SystemExit("journal already has trials of its own; import only into a new study")
    for r in valued:
        for k, (lo, hi, _log) in ranges.items():
            if not lo <= r["params"][k] <= hi:
                raise SystemExit(f"imported trial {r['number']}: {k} = {r['params'][k]} outside [{lo}, {hi}]")
    study.add_trials([optuna.trial.create_trial(
        params={k: float(r["params"][k]) for k in ranges}, distributions=dists, value=float(r["value"]),
        user_attrs={"imported": source, "src_number": r["number"]}) for r in valued])
    return len(valued)


def trial_records(study):
    """Every non-discarded trial: number, batch, state, params, value; for an
    imported trial also `imported` and `src_number`."""
    out = []
    for t in sorted(study.get_trials(deepcopy=False), key=lambda t: t.number):
        if t.user_attrs.get("discarded"):
            continue
        r = {"number": t.number, "batch": t.user_attrs.get("batch"), "state": t.state.name,
             "params": dict(t.params), "value": t.value,
             "failed_runs": bool(t.user_attrs.get("failed_runs"))}
        if t.user_attrs.get("imported") is not None:
            r.update(imported=t.user_attrs["imported"], src_number=t.user_attrs["src_number"])
        out.append(r)
    return out


def optuna_version():
    try:
        return _optuna().__version__
    except ImportError:
        return None
