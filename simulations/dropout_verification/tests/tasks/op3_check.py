"""Independent recomputation of OP3 (harness/op3.h) on op3_unit's spikes.

Same definition, written separately with numpy: window [n0, steps), two halves
of floor(T/2) steps, nb batches of floor(T/2 / nb) steps per half, batch-means
standard errors with the n - 1 variance, agreement if
|r2 - r1| <= 3 sqrt(se1^2 + se2^2); active = any spike in the window.
Pass: the three counts (active, agreeing active, agreeing all) equal the C
results exactly.

Usage: op3_check.py <spikes.bin>
"""
import sys

import numpy as np


def main(path):
    with open(path, "rb") as f:
        steps, N, n0, nb = np.fromfile(f, dtype=np.int64, count=4)
        c_active, c_agree_act, c_agree_all = np.fromfile(f, dtype=np.int64, count=3)
        S = np.fromfile(f, dtype=np.float64, count=steps * N).reshape(steps, N)
    W = S[n0:]
    T = W.shape[0]
    half = T // 2
    bl = half // nb
    stats = []
    for h in range(2):
        B = W[h * half: h * half + nb * bl].reshape(nb, bl, N).mean(axis=1)   # nb x N batch rates
        stats.append((B.mean(axis=0), B.var(axis=0, ddof=1) / nb))
    d = np.abs(stats[1][0] - stats[0][0])
    se = np.sqrt(stats[0][1] + stats[1][1])
    agree = d <= 3 * se
    active = W.sum(axis=0) > 0
    py = (int(active.sum()), int((agree & active).sum()), int(agree.sum()))
    c = (int(c_active), int(c_agree_act), int(c_agree_all))
    ok = py == c
    print(f"OP3 numpy recomputation: active, agreeing active, agreeing all = {py}; C {c}  {'pass' if ok else 'FAIL'}")
    return ok


if __name__ == "__main__":
    sys.exit(0 if main(sys.argv[1]) else 1)
