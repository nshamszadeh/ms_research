"""Resumable parallel runner for OP1 (plan §5.2, "Code"; after
analysis/op1_probe.py's runner, which exits on the first failure).

Differences from op1_probe.py's runner, both required by the plan's
known-answer tests:
  - a run that crashes (nonzero exit, no or unreadable JSON) or whose JSON
    fails the caller's check (e.g. a non-finite NRMSE) is retried once; if it
    fails again it is recorded as failed (a `<out>.failed` file holding both
    attempts' messages) and returned as None, never as a value;
  - runs execute with the results folder as working directory and the config
    given relative to it, so every JSON's `config_file` is relative and
    analysis/score_activity_rules.py can join it to the results folder on any
    machine.
Resumable: a JSON that exists and passes the check is reused; a `.failed`
marker is respected (runs are deterministic, so rerunning it would fail the
same way; delete the marker to force a rerun).
Every process runs single-threaded (OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1).
"""
import json
import os
import subprocess
from concurrent.futures import ThreadPoolExecutor

from op1_lib import BadRun


class Runner:
    def __init__(self, root, build, jobs=60):
        self.root = os.path.abspath(root)
        self.build = os.path.abspath(build)
        self.jobs = jobs
        self.env = dict(os.environ, OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1")
        self.n_started = 0
        self.failures = []

    def _abs(self, rel):
        return os.path.join(self.root, rel)

    def _attempt(self, cmd, out, check):
        try:
            r = subprocess.run(cmd, cwd=self.root, env=self.env, capture_output=True, text=True)
        except OSError as e:
            return None, f"could not start: {e}"
        if r.returncode:
            return None, f"exit {r.returncode}: {r.stderr.strip()[-400:]}"
        try:
            with open(out) as f:
                d = json.load(f)
            if check:
                check(d)
            return d, None
        except (OSError, ValueError, BadRun, KeyError) as e:
            return None, f"bad output: {e}"

    def one(self, prog, cfg_rel, seed, out_rel, extra=(), check=None):
        """Run build/<prog> <cfg> <seed> <out> [extra...]; returns the JSON
        dict or None (failed twice)."""
        out = self._abs(out_rel)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        if os.path.exists(out + ".failed"):
            return None
        if os.path.exists(out):
            try:
                with open(out) as f:
                    d = json.load(f)
                if check:
                    check(d)
                return d
            except (OSError, ValueError, BadRun, KeyError):
                os.remove(out)
        cmd = [os.path.join(self.build, prog), cfg_rel, str(seed), out_rel, *map(str, extra)]
        msgs = []
        for _ in range(2):                       # first try, then one retry
            self.n_started += 1
            d, msg = self._attempt(cmd, out, check)
            if d is not None:
                return d
            msgs.append(msg)
            if os.path.exists(out):
                os.remove(out)
        with open(out + ".failed", "w") as f:
            json.dump({"cmd": cmd, "attempts": msgs}, f, indent=1)
        self.failures.append({"out": out_rel, "attempts": msgs})
        return None

    def many(self, jobs):
        """jobs: list of dicts with the arguments of one(). Results in order."""
        with ThreadPoolExecutor(self.jobs) as pool:
            return list(pool.map(lambda j: self.one(**j), jobs))
