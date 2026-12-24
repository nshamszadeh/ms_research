/* Firing-regime descriptors (harness/regime.h) on synthetic spike trains with
 * known answers; both spike sets and the C results are dumped for
 * regime_check.py, which recomputes everything independently with numpy.
 *
 * Window of 10,000 steps after 100 washout steps; Bernoulli spikes from hr_rng.
 * Set A, 160 neurons:
 *   0..99     independent, probability p = 0.02..0.15 per step: geometric
 *             ISIs, CV = sqrt(1 - p)
 *   100..149  regular, one spike every 10 steps (phase j mod 10): CV = 0, and
 *             their 10-step bin counts are constant (exactly 1)
 *   150..159  silent
 * Set B, 200 neurons, shared drive: at each step each neuron copies a master
 * Bernoulli(0.05) train with probability c = 0.5, otherwise draws its own
 * Bernoulli(0.05). Then Cov = c^2 p (1 - p) and Var = p (1 - p) per step, and
 * the bin counts are sums of independent steps, so the count correlation is
 * c^2 = 0.25 at every bin width.
 * Checks (fixed before running):
 *   R1  set A neurons 0..99: mean CV within 2% of the mean of sqrt(1 - p)
 *   R2  set A neurons 100..149: mean CV exactly 0, 50 neurons counted
 *   R3  set A whole: 150 neurons with CV (silent excluded); pairs 11175
 *       (C(150, 2)) at bins 1, 2, 5 and 4950 (C(100, 2)) at bin 10, where the
 *       regular neurons' counts are constant
 *   R4  set A neurons 0..99: |mean correlation| <= 0.003 at every bin (one
 *       pair's sampling sd is about 1/sqrt(bins) <= 0.032; the mean over 4950
 *       pairs is far smaller)
 *   R5  set B: mean correlation within 3 sd of 0.25 at every bin, sd being the
 *       spread of this mean over 40 independent replicates of the same model
 *       (numpy, 2026-12-18): 0.0056, 0.0063, 0.0081, 0.0104 at bins 1, 2, 5,
 *       10, so tolerances 0.017, 0.019, 0.025, 0.032. The pairs share one
 *       master train, so their sampling errors move together and do not
 *       average out over pairs. First written as +-0.01 at every bin, which
 *       failed at bin 5 (0.2349, 1.9 sd off): the tolerance was too tight, the
 *       code matched numpy to 1e-14 (RESULTS.md, "Firing-regime descriptors").
 *
 * Usage: regime_unit <out.bin>     Build: make; run: ./run_op2.sh
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "harness.h"
#include "regime.h"

enum { NA = 160, NB = 200, N0 = 100, TW = 10000, STEPS = N0 + TW };

static double *cols(const double *S, int N, int j0, int n)
{
    double *X = malloc(sizeof(double) * STEPS * (size_t)n);
    if (!X) exit(1);
    for (int t = 0; t < STEPS; t++)
        for (int j = 0; j < n; j++) X[(size_t)t * n + j] = S[(size_t)t * N + j0 + j];
    return X;
}

static void dump(FILE *f, const regime_result *r)
{
    const int64_t ni[1 + REGIME_NBIN] = {(int64_t)r->n_cv, (int64_t)r->n_pairs[0], (int64_t)r->n_pairs[1],
                                         (int64_t)r->n_pairs[2], (int64_t)r->n_pairs[3]};
    const double nd[3 + REGIME_NBIN] = {r->cv_mean, r->cv2_mean, r->cv_median, r->corr_mean[0],
                                        r->corr_mean[1], r->corr_mean[2], r->corr_mean[3]};
    fwrite(ni, sizeof ni, 1, f);
    fwrite(nd, sizeof nd, 1, f);
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: %s out.bin\n", argv[0]); return 2; }
    double *A = calloc((size_t)STEPS * NA, sizeof(double)), *B = calloc((size_t)STEPS * NB, sizeof(double));
    if (!A || !B) return 1;
    hr_rng g = {20261218};
    double expect_cv = 0.0;
    for (int j = 0; j < 100; j++) {
        const double p = 0.02 + 0.13 * j / 99.0;
        expect_cv += sqrt(1.0 - p) / 100.0;
        for (int t = 0; t < STEPS; t++) A[(size_t)t * NA + j] = hr_unif(&g) < p ? 1.0 : 0.0;
    }
    for (int j = 100; j < 150; j++)
        for (int t = 0; t < STEPS; t++) A[(size_t)t * NA + j] = (t % 10) == (j % 10) ? 1.0 : 0.0;
    for (int t = 0; t < STEPS; t++) {
        const double x = hr_unif(&g) < 0.05 ? 1.0 : 0.0;
        for (int j = 0; j < NB; j++) {
            const int copy = hr_unif(&g) < 0.5;
            const double y = hr_unif(&g) < 0.05 ? 1.0 : 0.0;
            B[(size_t)t * NB + j] = copy ? x : y;
        }
    }

    regime_result ra, rind, rreg, rb;
    double *Ai = cols(A, NA, 0, 100), *Ar = cols(A, NA, 100, 50);
    if (regime_measure(A, STEPS, NA, N0, &ra) || regime_measure(Ai, STEPS, 100, N0, &rind)
        || regime_measure(Ar, STEPS, 50, N0, &rreg) || regime_measure(B, STEPS, NB, N0, &rb)) {
        printf("regime_measure failed\n");
        return 1;
    }
    int fails = 0, ok;

    ok = fabs(rind.cv_mean / expect_cv - 1.0) <= 0.02 && rind.n_cv == 100;
    fails += !ok;
    printf("R1 independent Bernoulli: mean CV %.4f, expected %.4f (%+.2f%%, want within 2%%)  %s\n",
           rind.cv_mean, expect_cv, 100 * (rind.cv_mean / expect_cv - 1.0), ok ? "pass" : "FAIL");
    ok = rreg.cv_mean == 0.0 && rreg.n_cv == 50;
    fails += !ok;
    printf("R2 regular trains: mean CV %.3g over %zu neurons (want exactly 0 over 50)  %s\n",
           rreg.cv_mean, rreg.n_cv, ok ? "pass" : "FAIL");
    ok = ra.n_cv == 150 && ra.n_pairs[0] == 11175 && ra.n_pairs[1] == 11175 && ra.n_pairs[2] == 11175
         && ra.n_pairs[3] == 4950;
    fails += !ok;
    printf("R3 set A counts: n_cv %zu (want 150); pairs %zu %zu %zu %zu (want 11175 x3, 4950)  %s\n",
           ra.n_cv, ra.n_pairs[0], ra.n_pairs[1], ra.n_pairs[2], ra.n_pairs[3], ok ? "pass" : "FAIL");
    ok = 1;
    for (int i = 0; i < REGIME_NBIN; i++) ok &= fabs(rind.corr_mean[i]) <= 0.003;
    fails += !ok;
    printf("R4 independent: mean correlation %.5f %.5f %.5f %.5f at bins 1, 2, 5, 10 (want |.| <= 0.003)  %s\n",
           rind.corr_mean[0], rind.corr_mean[1], rind.corr_mean[2], rind.corr_mean[3], ok ? "pass" : "FAIL");
    static const double TOL5[REGIME_NBIN] = {0.017, 0.019, 0.025, 0.032};
    ok = 1;
    for (int i = 0; i < REGIME_NBIN; i++) ok &= fabs(rb.corr_mean[i] - 0.25) <= TOL5[i];
    fails += !ok;
    printf("R5 shared drive: mean correlation %.4f %.4f %.4f %.4f (want 0.25 within 0.017, 0.019, 0.025, 0.032)  %s\n",
           rb.corr_mean[0], rb.corr_mean[1], rb.corr_mean[2], rb.corr_mean[3], ok ? "pass" : "FAIL");

    FILE *f = fopen(argv[1], "wb");
    if (!f) { perror(argv[1]); return 1; }
    const int64_t hdr[5] = {STEPS, NA, NB, N0, REGIME_MIN_ISI};
    fwrite(hdr, sizeof hdr, 1, f);
    dump(f, &ra);
    dump(f, &rb);
    fwrite(A, sizeof(double), (size_t)STEPS * NA, f);
    fwrite(B, sizeof(double), (size_t)STEPS * NB, f);
    fclose(f);
    free(A); free(B); free(Ai); free(Ar);
    printf(fails ? "Regime unit: %d FAILURE(S)\n" : "Regime unit: all checks passed\n", fails);
    return fails ? 1 : 0;
}
