#!/usr/bin/env python3
"""Known-answer tests for analysis/op1_search.py (plan §5.2, "Known-answer
tests"): Stage 1's search on a synthetic objective, no simulations. Needs
Optuna, so it runs on ORCA (orca/op1_tests.sbatch); on the laptop it reports
that Optuna is missing and exits 2.

Objective: a quadratic bowl in (ln sr, ln input, bias), each scaled to its
range width, minimum at sr 0.9, input 1.2, bias 0.05 (inside the ranges, away
from the enqueued probe point). Points with bias > 0.27 return None (a failed
trial) so the failed-trial path is exercised in every search.

Checks (every search in its own interpreter, parameters compared as exact
floats):
  minimum   the full 12 x 20 search finds the minimum: best trial within 0.05
            of the optimum in every knob, in units of the range width (log
            width for log knobs)
  enqueued  trial 0 is the probe point
  failed    failed trials are FAIL with failed_runs, never values
  replay    two searches with the same seed ask identical parameters
  resume    stopped after k = 1..4 batches and restarted: identical
  killed in the runs     the process dies after asking batch 2, before any
            tell: the restart evaluates the asked trials and tells them
  killed between tells   dies after 7 of batch 2's 20 tells
  killed while asking    only 7 of batch 2's trials asked: discarded, batch
            re-asked; the non-discarded trials equal the uninterrupted search
  control   another seed asks different parameters
The resume checks use 5 batches (100 trials).
"""
import math
import os
import subprocess
import sys
import tempfile

SIM = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(SIM, "analysis"))

OPT = {"spectral_radius": 0.9, "input_strength": 1.2, "bias": 0.05}


def ranges():
    import op1_lib as L
    return L.RANGES


def objective(p):
    f = 0.0
    for k, (lo, hi, log) in ranges().items():
        x, x0, w = ((math.log(p[k]), math.log(OPT[k]), math.log(hi / lo)) if log
                    else (p[k], OPT[k], hi - lo))
        f += ((x - x0) / w) ** 2
    return None if p["bias"] > 0.27 else f


def run(journal, n_batches, seed, crash, stop_after):
    import op1_lib as L
    import op1_search as S
    mode, *arg = crash.split(":") if crash != "none" else ["none"]
    if mode == "partial_ask":
        b, k = int(arg[0]), int(arg[1])
        S.search(journal, "t", L.RANGES, lambda bb, pl: [objective(p) for p in pl], seed=seed,
                 n_batches=n_batches, enqueue=L.PROBE_POINT, stop_after=b)
        study = S.open_study(journal, "t")
        study.sampler = S.sampler(seed + b)
        dists = S.distributions(L.RANGES)
        for _ in range(k):
            study.ask(dists).set_user_attr("batch", b)
        os._exit(17)
    if mode == "eval":
        def ev(bb, pl):
            if bb == int(arg[0]):
                os._exit(17)
            return [objective(p) for p in pl]
    else:
        ev = lambda bb, pl: [objective(p) for p in pl]   # noqa: E731
    if mode == "tell":
        b, k = int(arg[0]), int(arg[1])
        real, n = S._tell, {"c": 0}
        state = {"b": None}

        def ev2(bb, pl):
            state["b"] = bb
            return ev(bb, pl)

        def tell(study, t, v):
            if state["b"] == b:
                if n["c"] == k:
                    os._exit(17)
                n["c"] += 1
            real(study, t, v)
        S._tell = tell
        S.search(journal, "t", L.RANGES, ev2, seed=seed, n_batches=n_batches, enqueue=L.PROBE_POINT,
                 stop_after=stop_after)
        return
    S.search(journal, "t", L.RANGES, ev, seed=seed, n_batches=n_batches, enqueue=L.PROBE_POINT,
             stop_after=stop_after)


def sub(journal, n_batches, seed=20261222, crash="none", stop_after=None):
    r = subprocess.run([sys.executable, "-I", os.path.abspath(__file__), "run", journal, str(n_batches),
                        str(seed), crash, str(stop_after)], capture_output=True, text=True)
    return r.returncode, r.stderr[-2000:]


def seq(journal):
    import op1_search as S
    st = S.open_study(journal, "t")
    return [[r["batch"], r["state"], {k: float(v).hex() for k, v in sorted(r["params"].items())},
             None if r["value"] is None else float(r["value"]).hex(), r["failed_runs"]]
            for r in S.trial_records(st)]


def main():
    try:
        import optuna
    except ImportError:
        print("Optuna is not installed here; run on ORCA (orca/op1_tests.sbatch)")
        return 2
    import op1_lib as L
    fails = []

    def check(ok, msg):
        print(f"{'pass' if ok else 'FAIL'}  {msg}", flush=True)
        if not ok:
            fails.append(msg)
    print(f"optuna {optuna.__version__}")
    d = tempfile.mkdtemp(prefix="op1_search_test_")
    J = lambda n: os.path.join(d, n + ".journal")   # noqa: E731

    rc, err = sub(J("full"), 12)
    full = seq(J("full"))
    best = min((t for t in full if t[3] is not None), key=lambda t: float.fromhex(t[3]))
    bp = {k: float.fromhex(v) for k, v in best[2].items()}
    dev = {}
    for k, (lo, hi, log) in L.RANGES.items():
        dev[k] = abs(math.log(bp[k] / OPT[k]) / math.log(hi / lo)) if log else abs(bp[k] - OPT[k]) / (hi - lo)
    check(rc == 0 and len(full) == 240 and max(dev.values()) <= 0.05,
          f"minimum: 240 trials; best {', '.join(f'{k} {bp[k]:.4g}' for k in bp)}; "
          f"distance from the optimum in range widths {', '.join(f'{v:.3f}' for v in dev.values())} (<= 0.05)")
    check(full[0][2] == {k: float(v).hex() for k, v in sorted(L.PROBE_POINT.items())}, "enqueued: trial 0 is the probe point")
    nf = [t for t in full if t[1] == "FAIL"]
    check(nf and all(t[4] and t[3] is None and float.fromhex(t[2]["bias"]) > 0.27 for t in nf)
          and all(t[1] == "COMPLETE" for t in full if t not in nf),
          f"failed: {len(nf)} trials with bias > 0.27 told FAIL (failed_runs), no value; the rest COMPLETE")

    sub(J("a"), 5)
    a = seq(J("a"))
    sub(J("b"), 5)
    check(a == seq(J("b")) and len(a) == 100, "replay: two searches, same seed, identical 100 trials")
    check(a == full[:100], "replay: the 5-batch search equals the first 100 trials of the 12-batch one")
    for k in range(1, 5):
        sub(J(f"r{k}"), 5, stop_after=k)
        sub(J(f"r{k}"), 5)
        check(seq(J(f"r{k}")) == a, f"resume after {k} complete batches: identical")
    rc1, _ = sub(J("ke"), 5, crash="eval:2")
    mid = seq(J("ke"))
    running = sum(t[1] == "RUNNING" for t in mid)
    sub(J("ke"), 5)
    check(rc1 == 17 and running == 20 and seq(J("ke")) == a,
          f"killed in the runs (20 trials asked, none told): restart identical")
    rc2, _ = sub(J("kt"), 5, crash="tell:2:7")
    mid = seq(J("kt"))
    told = sum(t[0] == 2 and t[1] != "RUNNING" for t in mid)
    sub(J("kt"), 5)
    check(rc2 == 17 and told == 7 and seq(J("kt")) == a, f"killed after 7 of 20 tells: restart identical")
    rc3, _ = sub(J("ka"), 5, crash="partial_ask:2:7")
    sub(J("ka"), 5)
    import op1_search as S
    st = S.open_study(J("ka"), "t")
    disc = [t for t in st.get_trials(deepcopy=False) if t.user_attrs.get("discarded")]
    check(rc3 == 17 and len(disc) == 7 and all(t.state.name == "FAIL" for t in disc) and seq(J("ka")) == a,
          "killed while asking (7 of 20 asked): discarded as FAIL, batch re-asked, the rest identical")
    sub(J("c"), 5, seed=20261222 + 1000)
    c = seq(J("c"))
    same = sum(x[2] == y[2] for x, y in zip(a[1:], c[1:]))
    check(same == 0, f"control: another seed shares {same} of 99 non-enqueued trials (want 0)")
    print(f"\njournals in {d}")
    print(f"{len(fails)} failed" if fails else "all pass")
    return 1 if fails else 0


if __name__ == "__main__":
    if len(sys.argv) == 7 and sys.argv[1] == "run":
        sa = None if sys.argv[6] == "None" else int(sys.argv[6])
        run(sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), sys.argv[5], sa)
        sys.exit(0)
    sys.exit(main())
