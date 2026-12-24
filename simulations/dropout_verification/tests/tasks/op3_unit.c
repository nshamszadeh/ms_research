/* OP3 stationarity (harness/op3.h), on synthetic spike trains with a known
 * answer; the spikes are dumped for op3_check.py, which recomputes the counts
 * independently with numpy.
 *
 * 520 neurons, window of 10,000 steps after 100 washout steps, Bernoulli
 * spikes from hr_rng:
 *   0..399    stationary, rate 0.02..0.15 (spread over the neurons)
 *   400..499  rate p in the first half of the window, 2p in the second
 *             (p = 0.02..0.07): must all disagree
 *   500..519  silent: agree trivially, not counted as active
 * Checks (10 batches per half):
 *   OP3a  every stepped neuron disagrees
 *   OP3b  at least 97% of the stationary neurons agree (3 standard errors:
 *         about 0.3% expected to disagree by chance with a normal batch-means
 *         statistic, more with only 10 batches; 97% leaves room for that)
 *   OP3c  n_active = 500, and the agreeing counts add up
 *
 * Usage: op3_unit <spikes.bin>     Build: make; run: ./run_op2.sh
 */
#include <stdio.h>
#include <stdlib.h>
#include "harness.h"
#include "op3.h"

enum { NN = 520, N0 = 100, TW = 10000, STEPS = N0 + TW };

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: %s spikes.bin\n", argv[0]); return 2; }
    double *S = calloc((size_t)STEPS * NN, sizeof(double));
    if (!S) return 1;
    hr_rng g = {12345};
    for (int j = 0; j < NN; j++) {
        double p1, p2;
        if (j < 400) { p1 = p2 = 0.02 + 0.13 * j / 399.0; }
        else if (j < 500) { p1 = 0.02 + 0.05 * (j - 400) / 99.0; p2 = 2 * p1; }
        else { p1 = p2 = 0.0; }
        for (int n = 0; n < STEPS; n++) {
            const double p = n < N0 + TW / 2 ? p1 : p2;
            S[(size_t)n * NN + j] = hr_unif(&g) < p ? 1.0 : 0.0;
        }
    }
    /* Per-group results: run op3 on column subsets by copying. */
    int fails = 0;
    op3_result all;
    if (op3_stationarity(S, STEPS, NN, N0, 10, &all)) return 1;
    double *Sub = malloc(sizeof(double) * STEPS * 400);
    if (!Sub) return 1;
    op3_result st, sp;
    for (int n = 0; n < STEPS; n++)
        for (int j = 0; j < 400; j++) Sub[(size_t)n * 400 + j] = S[(size_t)n * NN + j];
    op3_stationarity(Sub, STEPS, 400, N0, 10, &st);
    for (int n = 0; n < STEPS; n++)
        for (int j = 0; j < 100; j++) Sub[(size_t)n * 100 + j] = S[(size_t)n * NN + 400 + j];
    op3_stationarity(Sub, STEPS, 100, N0, 10, &sp);

    const int a = sp.n_agree_active == 0 && sp.n_active == 100;
    const int b = st.frac_active >= 0.97;
    const int c = all.n_active == 500 && all.n_agree_active == st.n_agree_active + sp.n_agree_active
                  && all.n_agree_all == all.n_agree_active + 20;
    fails += !a + !b + !c;
    printf("OP3a stepped neurons (rate doubles halfway): %zu of 100 agree (want 0)  %s\n",
           sp.n_agree_active, a ? "pass" : "FAIL");
    printf("OP3b stationary neurons: %zu of 400 agree (%.1f%%, want >= 97%%), max |z| %.2f  %s\n",
           st.n_agree_active, 100 * st.frac_active, st.max_abs_z, b ? "pass" : "FAIL");
    printf("OP3c all 520: active %zu (want 500), agree active %zu, agree all %zu (silent 20 agree)  %s\n",
           all.n_active, all.n_agree_active, all.n_agree_all, c ? "pass" : "FAIL");
    printf("   whole set: %.1f%% of active neurons agree, pass flag %s (expected false: 100 of 500 stepped)\n",
           100 * all.frac_active, all.pass ? "true" : "false");

    FILE *f = fopen(argv[1], "wb");
    if (!f) { perror(argv[1]); return 1; }
    const int64_t hdr[4] = {STEPS, NN, N0, 10};
    const int64_t res[3] = {(int64_t)all.n_active, (int64_t)all.n_agree_active, (int64_t)all.n_agree_all};
    fwrite(hdr, sizeof hdr, 1, f);
    fwrite(res, sizeof res, 1, f);
    fwrite(S, sizeof(double), (size_t)STEPS * NN, f);
    fclose(f);
    free(S); free(Sub);
    printf(fails ? "OP3 unit: %d FAILURE(S)\n" : "OP3 unit: all checks passed\n", fails);
    return fails != 0;
}
