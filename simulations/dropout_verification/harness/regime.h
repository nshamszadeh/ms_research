/* Firing-regime descriptors of a golden run: irregularity and synchrony
 * (DEBT.md TD20; for an activity rule based on the asynchronous irregular
 * state of Brunel 2000, with the descriptors of Kumar, Schrader, Aertsen &
 * Rotter 2008, Neural Computation 20:1-43, §2.6). Reported only: no rule is
 * applied here.
 *
 * Over the window [n0, steps) of S (steps x N, 0/1):
 *   Irregularity, per neuron with at least REGIME_MIN_ISI interspike
 *   intervals inside the window: CV = sd(ISI) / mean(ISI) (population sd,
 *   1/n), and CV^2 (Kumar's CV2_ISI = Var[ISI] / E[ISI]^2). Reported: the
 *   number of such neurons, the mean CV, the mean CV^2 (Kumar's network
 *   measure is the average over neurons) and the median CV. CV = 1 for a
 *   Poisson train; for Bernoulli spikes with probability p per step the ISIs
 *   are geometric and CV = sqrt(1 - p).
 *   Synchrony, per bin width b in REGIME_BINS (steps): spike counts in
 *   floor(T / b) consecutive bins (left-over steps at the end unused); the
 *   Pearson correlation of the counts for every pair of neurons whose counts
 *   are not constant (all pairs, not Kumar's 250 sampled pairs, so no random
 *   choice is involved); reported as the mean over pairs and the number of
 *   pairs. Kumar uses 2 ms bins with a 15 ms membrane time constant (about
 *   0.13 tau_m); with tau_m = 10 steps, b = 1 is the nearest. Kumar warns that
 *   correlations "may strongly depend on the bin size", hence several b.
 * Provisional choices (Claude, 2026-12-18): REGIME_MIN_ISI, REGIME_BINS, all
 * pairs, population sd.
 */
#ifndef REGIME_H
#define REGIME_H

#include <stddef.h>
#include <stdio.h>

#define REGIME_MIN_ISI 10
#define REGIME_NBIN 4
extern const size_t REGIME_BINS[REGIME_NBIN];   /* 1, 2, 5, 10 steps */

typedef struct {
    size_t N, T;
    size_t n_cv;                    /* neurons with >= REGIME_MIN_ISI ISIs */
    double cv_mean, cv2_mean, cv_median;
    size_t n_pairs[REGIME_NBIN];
    double corr_mean[REGIME_NBIN];
} regime_result;

/* Returns 0, or -1 on allocation failure or n0 >= steps. */
int regime_measure(const double *S, size_t steps, size_t N, size_t n0, regime_result *r);
/* Writes {...} (no key, no trailing comma). */
void regime_json(FILE *f, const regime_result *r);

#endif
