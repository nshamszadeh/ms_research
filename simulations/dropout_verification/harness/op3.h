/* OP3: stationarity of the golden run's firing rates
 * (simulation_plan.md Phase 2; DEBT.md TD17).
 *
 * Plan: "each neuron's rate in the two halves of the measurement window agree
 * within 3 batch-means standard errors for >= 90% of neurons" (Mackey-Glass
 * and cart-pole; N-MNIST report only).
 *
 * The plan leaves three details open. Provisional choices (DEBT.md TD18),
 * all reported so they can be changed without rerunning:
 *   - Window [n0, steps), cut into two halves of floor(T/2) steps; each half
 *     into nb equal batches of floor(T/2 / nb) steps (left-over steps at the
 *     end of each half unused). Judged at nb = 10: 500-step batches at the
 *     Mackey-Glass defaults (10,000-step window), about half of L = 1024, so
 *     correlations longer than a batch may make the error estimate too small.
 *     nb = 5 gives batches of about L but an error estimate from only 5
 *     values. mg_op2 reports nb = 5 and 20 as well.
 *   - Per neuron and half: rate = mean of the batch rates, standard error =
 *     sd(batch rates, n - 1) / sqrt(nb). The halves agree if
 *     |r2 - r1| <= 3 sqrt(se1^2 + se2^2). A neuron silent in the whole window
 *     agrees trivially (0 <= 0).
 *   - The 90% is judged over the neurons with r > 0 in the window (the same
 *     "active" as OP2's, still open as DEBT.md TD1); the fraction over all N
 *     is reported too.
 */
#ifndef OP3_H
#define OP3_H

#include <stddef.h>
#include <stdio.h>

typedef struct {
    size_t N, T, nb, batch_len;
    size_t n_active, n_agree_active, n_agree_all;
    double frac_active, frac_all;   /* agreeing fraction of active / all neurons */
    double max_abs_z;               /* max over active neurons with nonzero SE */
    int pass;                       /* frac_active >= 0.9 */
} op3_result;

/* S: steps x N spikes (0/1), window [n0, steps). Returns 0 or -1 (window too
 * short for nb batches per half). */
int op3_stationarity(const double *S, size_t steps, size_t N, size_t n0, size_t nb, op3_result *r);
/* Writes {...} for one result (no key, no trailing comma). */
void op3_json(FILE *f, const op3_result *r);

#endif
