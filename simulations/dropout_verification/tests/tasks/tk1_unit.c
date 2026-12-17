/* TK1b and the readout check (simulation_plan.md, TK1), C side.
 *
 *   TK1b  on a Mackey-Glass test window, the constant prediction ybar gives
 *         NRMSE = 1 (to 4 ulp), the target itself gives 0, and the training
 *         mean gives slightly more than 1 (metrics document, "Floor").
 *   ridge hr_ridge on random features (with one all-zero column and large
 *         column offsets, as post-reset V has) for lambda in {1e-6, 1, 100}:
 *         dumped for tk1_ridge_check.py, which solves the same problem with an
 *         independent formulation.
 *
 * Dump (little-endian doubles): T, F, K, NL, lambdas[NL], X[T*F], Y[T*K],
 * then per lambda W[F*K], b[K].
 *
 * Usage: tk1_unit <ridge.bin>      Build: make; run: ./run_tk1.sh
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "harness.h"
#include "mg.h"

#define T 600
#define F 40
#define K 2
#define NL 3

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: %s ridge.bin\n", argv[0]); return 2; }
    int fails = 0;

    /* TK1b */
    enum { TR = 10000, TE = 5000 };
    static double x[TR + TE + 1], p[TE];
    const mg_params mp = MG_STANDARD;
    if (mg_generate(&mp, 0.9, 0.01, 1000, TR + TE + 1, x)) { fprintf(stderr, "mg failed\n"); return 1; }
    const double *y = x + TR + 1;
    double ybar = 0, mtr = 0;
    for (int t = 0; t < TE; t++) ybar += y[t];
    ybar /= TE;
    for (int t = 0; t < TR; t++) mtr += x[t + 1];
    mtr /= TR;
    for (int t = 0; t < TE; t++) p[t] = ybar;
    double e_const = hr_nrmse(p, y, TE);
    double e_self = hr_nrmse(y, y, TE);
    for (int t = 0; t < TE; t++) p[t] = mtr;
    double e_train = hr_nrmse(p, y, TE);
    int ok = fabs(e_const - 1.0) <= 4 * 0x1p-52 && e_self == 0.0 && e_train > 1.0;
    fails += !ok;
    printf("TK1b: NRMSE(ybar) - 1 = %.1e, NRMSE(y) = %g, NRMSE(training mean) = %.10f  %s\n",
           e_const - 1.0, e_self, e_train, ok ? "pass" : "FAIL");

    /* Ridge dump */
    static double X[T * F], Y[T * K], W[NL][F * K], b[NL][K];
    const double lam[NL] = {1e-6, 1.0, 100.0};
    hr_rng g = {12345};
    for (int t = 0; t < T; t++) {
        for (int j = 0; j < F; j++)
            X[t * F + j] = j == 7 ? 0.0 : 5.0 * (j % 3) + (hr_unif(&g) - 0.5);
        for (int k = 0; k < K; k++) {
            double s = 0.3 * k + 0.05 * (hr_unif(&g) - 0.5);
            for (int j = 0; j < F; j++) s += 0.1 * ((j + k) % 5 - 2) * X[t * F + j];
            Y[t * K + k] = s;
        }
    }
    for (int i = 0; i < NL; i++)
        if (hr_ridge(X, T, F, Y, K, lam[i], W[i], b[i])) { printf("ridge failed at lambda %g\n", lam[i]); fails++; }

    FILE *f = fopen(argv[1], "wb");
    if (!f) { perror(argv[1]); return 1; }
    double hdr[4] = {T, F, K, NL};
    fwrite(hdr, sizeof(double), 4, f);
    fwrite(lam, sizeof(double), NL, f);
    fwrite(X, sizeof(double), T * F, f);
    fwrite(Y, sizeof(double), T * K, f);
    for (int i = 0; i < NL; i++) { fwrite(W[i], sizeof(double), F * K, f); fwrite(b[i], sizeof(double), K, f); }
    fclose(f);
    return fails != 0;
}
