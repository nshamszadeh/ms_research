#!/usr/bin/env python3
"""Known-answer tests for analysis/memcheck_summary.py (memory check at
alpha = 1; memory_check_note.md), on synthetic JSONs only: no simulation.

Run: /home/spacebar/venv/bin/python3 -I tests/analysis/test_memcheck_summary.py
Prints one line per check and exits nonzero if any fails.
"""
import math
import os
import sys

SIM = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(SIM, "analysis"))
import memcheck_summary as M   # noqa: E402

FAILS = []
GRID = [10.0 ** e for e in range(-14, 3)]


def check(ok, msg):
    print(f"{'pass' if ok else 'FAIL'}  {msg}")
    if not ok:
        FAILS.append(msg)


def close(a, b, tol=1e-12):
    return abs(a - b) <= tol * max(1.0, abs(b))


def curve(best, at):
    """Validation curve: `best` at grid index `at`, 2 * best elsewhere."""
    return [[g, best if i == at else 2.0 * best] for i, g in enumerate(GRID)]


def run(seed, cfg="p.cfg", inp=20.0, vals=(0.1, 0.2, 0.3), at=5):
    # 5 neurons; neuron 4 silent (rate 0) and must be ignored by every measure,
    # even though its values would move the medians.
    return {"kind": "memcheck", "seed": seed, "config_file": cfg,
            "reservoir": {"spectral_radius": 3.0, "input_strength": inp, "bias": 0.1},
            "memcheck": {
                "reconstruction": {"steps_checked": 10, "max_abs_diff_V": 0, "spike_mismatches": 0},
                "rate": [0.1, 0.2, 0.3, 0.4, 0.0],
                "twin_rate": [0.1, 0.1, 0.1, 0.1, 0.5],
                "carried_share": [0.1, 0.2, 0.3, 0.4, 99.0],
                "mean_age": [1, 2, 3, 4, 999],
                "r2_twin": [0.9, None, 0.7, 0.6, -5.0],
                "hit_frac": [1, 1, 1, 1, None],
                "extra_frac": [0, 0, 0, 0, None],
                "readouts": {"V": curve(vals[0], at), "twin": curve(vals[1], at), "drive": curve(vals[2], at)}}}


def main():
    pts = M.summarize([run(2), run(1, vals=(0.3, 0.4, 0.5), at=5), run(1, cfg="q.cfg", inp=2.0)])
    check([p["config_file"] for p in pts] == ["q.cfg", "p.cfg"], "points grouped by config, sorted by input_strength")
    p = pts[1]
    check([s["seed"] for s in p["seeds"]] == [1, 2], "seeds sorted")
    s = p["seeds"][1]
    check(s["n_active"] == 4 and s["n_neurons"] == 5, "active = rate > 0 (4 of 5)")
    check(close(s["mean_rate"], 0.2) and close(s["twin_mean_rate"], 0.18), "mean rates over all neurons")
    cs = s["carried_share"]
    check(close(cs["median"], 0.25) and close(cs["q1"], 0.175) and close(cs["q3"], 0.325) and cs["n"] == 4,
          "carried share quartiles over active neurons only (silent neuron's 99 ignored)")
    r2 = s["r2_twin"]
    check(r2["n"] == 3 and close(r2["median"], 0.7), "null values dropped (R2 over 3 active neurons)")
    check(close(s["val_V_own_min"], 0.1) and close(s["val_twin_own_min"], 0.2), "own minimum validation per seed")
    # Pooled at index 5: sqrt(mean(0.1^2, 0.3^2)) for V, sqrt(mean(0.2^2, 0.4^2)) for twin.
    pv = math.sqrt((0.1 ** 2 + 0.3 ** 2) / 2)
    pt = math.sqrt((0.2 ** 2 + 0.4 ** 2) / 2)
    check(close(p["pooled"]["V"]["value"], pv) and p["pooled"]["V"]["lambda"] == GRID[5],
          f"pooled V = {pv:.6f} at lambda 1e-9 (Stage 1's pooling)")
    check(close(p["pooled_ratio_twin_over_V"], pt / pv), "twin/V ratio of pooled values")
    try:
        M.summarize([dict(run(1), kind="wo1")])
        check(False, "a non-memcheck JSON is refused")
    except ValueError:
        check(True, "a non-memcheck JSON is refused")
    try:
        M.summarize([run(1), run(1)])
        check(False, "duplicate seeds in one point are refused")
    except ValueError:
        check(True, "duplicate seeds in one point are refused")
    print(f"\n{len(FAILS)} failed" if FAILS else "\nall pass")
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
