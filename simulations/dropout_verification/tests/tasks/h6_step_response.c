/* H6 (simulation_plan.md, Phase 0): the scalar step response.
 *
 * Plan: "A linear neuron with constant input 1 settles at G_DC and reproduces
 * T_1% of Appendix A exactly." Done as T3 on 2026-12-01 in a scratchpad
 * program for one row; this file keeps it and covers every row of the table.
 *
 * Appendix A: x_n = (-x_{n-1}/tau_m + 1) - sum_{k=1}^{L} c_k x_{n-k}, zero
 * history; T_1% is the smallest m after which |x - x_inf| <= 0.01 |x_inf|
 * holds for good; x_inf = G_DC = (1/tau_m + eps_L)^-1.
 *
 * SPIRES side: a one-neuron FLIF_GL_LINEAR reservoir built by the harness
 * (V_rest = 0, dt = 1), with bias = 1 and zero input, so the drive is exactly
 * the constant 1 (no input-weight rounding). The test checks that the
 * reservoir has no recurrent weight (W = 0).
 *
 * Per row:
 *   a  SPIRES's V equals an independent implementation of the recursion
 *      above, every step for M steps: max relative difference <= 1e-13
 *   b  V_M = G_DC to 1e-9 relative (settled), G_DC from the test's own sum
 *   c  eps_L and G_DC round to the table's printed digits (4 and 3 decimals)
 *   d  T_1% from SPIRES's trajectory equals the table exactly
 * M = 40 T_1% + 2L steps (at least 20,000); the "for good" in T_1% is judged
 * over those M steps, and b shows the trajectory has settled by then.
 *
 * Usage: h6_step_response      Build: make (in the folder root)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "harness.h"

typedef struct { double tau, alpha; int L; double eps, gdc; long t1; } row;

static const row TABLE[] = {
    {10, 0.3, 64, 0.2209, 3.117, 131},
    {10, 0.5, 64, 0.0704, 5.869, 159},
    {10, 0.7, 64, 0.0182, 8.463, 133},
    {10, 1.0, 64, 0.0, 10.000, 44},
    {10, 0.5, 1024, 0.0176, 8.501, 1268},
    {100, 0.9, 64, 0.0025, 80.079, 538},
};

/* T_1% of x[0..M-1], where x[n] is the value after step n + 1. */
static long t1pct(const double *x, long M, double xinf)
{
    long last_out = -1;
    for (long n = 0; n < M; n++)
        if (fabs(x[n] - xinf) > 0.01 * fabs(xinf)) last_out = n;
    return last_out + 2;   /* steps are counted from 1 */
}

int main(void)
{
    int fails = 0;
    const int nrow = (int)(sizeof TABLE / sizeof TABLE[0]);
    for (int i = 0; i < nrow; i++) {
        const row t = TABLE[i];
        const long M = (40 * t.t1 + 2 * t.L > 20000) ? 40 * t.t1 + 2 * t.L : 20000;

        /* Independent reference: c_k, eps_L, G_DC and the recursion. */
        double *c = malloc(sizeof(double) * (t.L + 1));
        double *xr = calloc((size_t)(M + t.L), sizeof(double));   /* L zeros of history first */
        double *xs = malloc(sizeof(double) * M);
        if (!c || !xr || !xs) return 1;
        c[0] = 1.0;
        double eps = 1.0;
        for (int k = 1; k <= t.L; k++) { c[k] = c[k - 1] * (1.0 - (t.alpha + 1.0) / k); eps += c[k]; }
        const double gdc = 1.0 / (1.0 / t.tau + eps);
        for (long n = 0; n < M; n++) {
            double *x = xr + t.L + n;          /* x[0] is the new value, x[-k] the k-th previous */
            double v = -x[-1] / t.tau + 1.0;
            for (int k = 1; k <= t.L; k++) v -= c[k] * x[-k];
            x[0] = v;
        }

        /* SPIRES */
        hr_config cf = {0};
        cf.neuron = SPIRES_NEURON_FLIF_GL_LINEAR; cf.N = 1; cf.num_inputs = 1; cf.L = t.L;
        cf.alpha = t.alpha; cf.tau_m = t.tau; cf.V_th = 1.0; cf.V_reset = 0.0; cf.bias = 1.0;
        cf.t_ref = 0.0; cf.spectral_radius = 0.5; cf.input_strength = 1.0; cf.connectivity = 0.1;
        cf.ei_ratio = 0.5;
        hr_res h;
        if (hr_build(&cf, 1, &h)) return 1;
        double w;
        spires_read_weights(h.r, &w);
        for (long n = 0; n < M; n++) {
            if (hr_step(&h, NULL)) return 1;   /* zero input; the drive is the bias */
            spires_read_reservoir_state(h.r, &xs[n]);
        }
        hr_destroy(&h);

        double dev = 0.0;
        for (long n = 0; n < M; n++) {
            double d = fabs(xs[n] - xr[t.L + n]) / fabs(xr[t.L + n]);
            if (d > dev) dev = d;
        }
        const double settle = fabs(xs[M - 1] - gdc) / gdc;
        const long t1 = t1pct(xs, M, gdc);
        const int ok_a = w == 0.0 && dev <= 1e-13;
        const int ok_b = settle <= 1e-9;
        const int ok_c = fabs(eps - t.eps) <= 0.5e-4 && fabs(gdc - t.gdc) <= 0.5e-3;
        const int ok_d = t1 == t.t1;
        const int ok = ok_a && ok_b && ok_c && ok_d;
        fails += !ok;
        printf("H6 tau_m %3g L %4d alpha %.1f: W %g, SPIRES vs recursion %.1e; V_%ld vs G_DC %.1e;"
               " eps_L %.4f (table %.4f), G_DC %.3f (table %.3f); T_1%% %ld (table %ld)  %s\n",
               t.tau, t.L, t.alpha, w, dev, M, settle, eps, t.eps, gdc, t.gdc, t1, t.t1,
               ok ? "pass" : "FAIL");
        if (!ok)
            printf("   failed parts:%s%s%s%s\n", ok_a ? "" : " a (trajectory or W)", ok_b ? "" : " b (settling)",
                   ok_c ? "" : " c (eps_L or G_DC digits)", ok_d ? "" : " d (T_1%)");
        free(c); free(xr); free(xs);
    }
    printf(fails ? "H6: %d of %d rows FAILED\n" : "H6: all %d rows passed\n", fails ? fails : nrow, nrow);
    return fails != 0;
}
