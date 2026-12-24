"""Choose the readout's lambda once per alpha (plan §5.3; DEBT.md TD6).

Plan §5.3: "lambda chosen once per alpha on the fault-free validation split,
then fixed". mg_run with `lambda = auto` chooses per run; this pools those
runs. Give it the JSON of the calibration seeds of ONE calibrated config, all
run with `lambda = auto`. For each lambda of the grid it takes the mean over
seeds of the squared validation NRMSE (the pooled normalized squared error on
the 80/20 split of each seed's training window) and picks the smallest. It
prints the per-seed table and the line to put in the calibrated config:

    lambda = <value>

The PL1 and MS1 runs then use that fixed value (mg_run reports
"lambda_mode": "fixed").

Refuses (exit 1) if the runs differ in anything but the seed (reservoir and
task settings, lambda grid), if any run used a fixed lambda, or if a seed
appears twice. Warns, without refusing, if the pooled choice is at the grid
edge, since the grid may then be too narrow (DEBT.md TD5, TD7).

Usage: mg_pick_lambda.py run_seed1.json run_seed2.json ...
"""
import json
import sys

import numpy as np


def main(paths):
    runs = [json.load(open(p)) for p in paths]
    ref = runs[0]
    seeds = [r["seed"] for r in runs]
    if len(set(seeds)) != len(seeds):
        sys.exit(f"duplicate seeds: {seeds}")
    for p, r in zip(paths, runs):
        if r["readout"]["lambda_mode"] != "auto" or "validation" not in r["readout"]:
            sys.exit(f"{p}: not a lambda = auto run")
        for key in ("reservoir", "lengths", "task"):
            if r[key] != ref[key]:
                sys.exit(f"{p}: '{key}' differs from {paths[0]}; give runs of one config only")
        strip = lambda m: {k: v for k, v in m.items() if k != "x_hist"}   # x_hist is per seed
        if strip(r["mg"]) != strip(ref["mg"]):
            sys.exit(f"{p}: Mackey-Glass settings differ from {paths[0]}")
        if [v[0] for v in r["readout"]["validation"]] != [v[0] for v in ref["readout"]["validation"]]:
            sys.exit(f"{p}: lambda grid differs")
    grid = [v[0] for v in ref["readout"]["validation"]]
    V = np.array([[v[1] for v in r["readout"]["validation"]] for r in runs])   # seeds x lambdas
    if np.any(V < 0):   # -1 marks a failed solve in older runs
        bad = [f"seed {seeds[i]} lambda {grid[j]:.0e}" for i, j in zip(*np.nonzero(V < 0))]
        sys.exit("failed solves in the input: " + ", ".join(bad))
    pooled = np.mean(V ** 2, axis=0)
    best = int(np.argmin(pooled))
    print(f"{len(runs)} seeds: {sorted(seeds)}; alpha {ref['reservoir']['alpha']}")
    print("lambda    pooled NRMSE^2   per-seed validation NRMSE (min, max)   seeds choosing it alone")
    own = [int(np.argmin(V[i])) for i in range(len(runs))]
    for j, lam in enumerate(grid):
        mark = " <-" if j == best else ""
        print(f"{lam:7.0e}   {pooled[j]:.6e}     {V[:, j].min():.6f}  {V[:, j].max():.6f}"
              f"                   {own.count(j)}{mark}")
    if best in (0, len(grid) - 1):
        print(f"WARNING: the pooled choice {grid[best]:.0e} is at the edge of the grid")
    print(f"\nlambda = {grid[best]:.0e}")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv[1:])
