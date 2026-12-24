/* Ridge numerics at small lambda (DEBT.md TD7): the data for
 * ridge_numerics_check.py.
 *
 * Runs exactly mg_run's training run for one (config, seed) (same series,
 * reservoir and post-reset V features, via mg_run_segment) and mg_run's
 * selection step for every lambda of its grid (1e-14 .. 1e2): hr_ridge_path
 * on the first 80% of the training window, validation NRMSE on the last 20%.
 * Writes the features, the targets and every solution, so the check can
 * re-solve each case by SVD on the real feature matrix and compare.
 *
 * Output (native doubles, after three int64 header values T, F, NL):
 *   X (T x F, row-major), y (T),
 *   then per lambda: lambda, ok (1/0), validation NRMSE, W (F), b.
 *
 * Usage: ridge_numerics_dump <config> <seed> <out.bin>
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "harness.h"
#include "mg_task.h"

#define NLAM 17
#define LAM0 (-14)

int main(int argc, char **argv)
{
    if (argc != 4) { fprintf(stderr, "usage: %s config seed out.bin\n", argv[0]); return 2; }
    const uint64_t seed = strtoull(argv[2], NULL, 10);
    hr_kv kv;
    hr_config c;
    mg_task tk;
    if (hr_kv_load(argv[1], &kv) || hr_config_read(&kv, &c) || mg_task_read(&kv, &c, &tk)
        || hr_kv_check_unused(&kv, argv[1]))
        return 2;
    if (mg_task_series(&tk, hr_stream(seed, "task"))) return 1;
    hr_res h;
    if (hr_build(&c, hr_stream(seed, "weights"), &h)) return 1;
    const size_t N = c.N, FX = N + (tk.with_u ? 1 : 0), T = tk.Ttr;
    const size_t Tfit = T * 8 / 10, Tval = T - Tfit;
    double *X = malloc(sizeof(double) * T * FX), *W = malloc(sizeof(double) * NLAM * FX);
    double *pred = malloc(sizeof(double) * Tval);
    if (!X || !W || !pred) return 1;
    if (mg_run_segment(&h, tk.u_tr, tk.wash, T, X, FX, NULL)) return 1;

    FILE *f = fopen(argv[3], "wb");
    if (!f) { perror(argv[3]); return 1; }
    const int64_t hdr[3] = {(int64_t)T, (int64_t)FX, NLAM};
    fwrite(hdr, sizeof hdr, 1, f);
    fwrite(X, sizeof(double), T * FX, f);
    fwrite(tk.y_tr, sizeof(double), T, f);
    double lams[NLAM], bp[NLAM];
    for (int i = 0; i < NLAM; i++) lams[i] = pow(10.0, LAM0 + i);
    const int ok_all = hr_ridge_path(X, Tfit, FX, tk.y_tr, 1, lams, NLAM, W, bp) == 0;
    for (int i = 0; i < NLAM; i++) {
        double val = NAN, ok = 0.0, b = NAN, *Wi = W + i * FX;
        if (ok_all) {
            b = bp[i];
            hr_predict(X + Tfit * FX, Tval, FX, Wi, &b, 1, pred);
            val = hr_nrmse(pred, tk.y_tr + Tfit, Tval);
            ok = 1.0;
        } else {
            for (size_t j = 0; j < FX; j++) Wi[j] = NAN;
        }
        const double rec[3] = {lams[i], ok, val};
        fwrite(rec, sizeof rec, 1, f);
        fwrite(Wi, sizeof(double), FX, f);
        fwrite(&b, sizeof b, 1, f);
    }
    fclose(f);
    hr_destroy(&h);
    mg_task_free(&tk);
    free(X); free(W); free(pred);
    return 0;
}
