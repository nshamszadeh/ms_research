/* H5 (simulation_plan.md, Phase 0): single-neuron reference, and a check of
 * OP2's gamma measurement (harness/op2.c) against independent code.
 *
 * Reference: technical_documents/fault_theoretical_analysis/
 * linearization_supplement_sim/neuron.c (alpha = 0.5, L = 64, tau_m = 10,
 * V_th = 1, V_rest = V_reset = b = 0, no refractory period, input
 * I_n = mu + sigma xi_n, mu = 0.22, sigma = 0.1, xi_n iid N(0,1) from its
 * xorshift generator and Box-Muller, 5000 burn-in steps, 4e6 measured steps).
 * Its numbers (plan Appendix A; rerun 2026-12-17): rate 0.0936 (stats mode),
 * gamma by replay 0.1756 / 0.1754 / 0.1748 at h = 0.01 / 0.02 / 0.04.
 *
 *   H5a  the reference's update rule, reimplemented here verbatim (step()),
 *        and SPIRES's FLIF_GL (via op2's d = 0 replay, which must match the
 *        spikes given to it) produce the same spike train, bitwise, on the
 *        same input
 *   H5b  op2_measure on that input (N = 1, W = 0): rate within 3% of 0.0936
 *        and gamma within 3% of 0.1754 (plan: within 3% unless bitwise)
 * Reported: gamma at the three step sizes, and the step-size flag.
 *
 * Build: make (folder root); run: ../../build/h5_single_neuron
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "op2.h"

#ifndef M_PI   /* hidden by -std=c11; glibc's value, as the reference build uses */
#define M_PI 3.14159265358979323846
#endif

#define LREF 64
#define BURN 5000L
#define NMEAS 4000000L

/* ---- verbatim from linearization_supplement_sim/neuron.c ---- */
static double A = 0.5, TAU = 10.0, VTH = 1.0;
static double c[LREF + 1];
static unsigned long long rng = 88172645463325252ULL;
static double unif(void) {
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return (rng >> 11) * (1.0 / 9007199254740992.0);
}
static double gauss(void) {
    double u = unif(), v = unif();
    if (u < 1e-300) u = 1e-300;
    return sqrt(-2 * log(u)) * cos(2 * M_PI * v);
}
typedef struct { double V[LREF + 1], Vf[LREF + 1]; } st_t;
static void push(double *h, double v) { memmove(h + 1, h, LREF * sizeof *h); h[0] = v; }
static double gl(const double *h) {
    double s = 0;
    for (int k = 1; k <= LREF; k++) s += c[k] * h[k - 1];
    return s;
}
static int step(st_t *s, double I, double *V, double *Vf) {
    double vf = (-s->Vf[0] / TAU + I) - gl(s->Vf);
    double v  = (-s->V[0]  / TAU + I) - gl(s->V);
    int sp = 0;
    if (v >= VTH) { v = 0.0; sp = 1; }
    push(s->Vf, vf); push(s->V, v);
    *V = v; *Vf = vf;
    return sp;
}
/* ---- end verbatim ---- */

int main(void)
{
    const double mu = 0.22, sigma = 0.1;
    const double RATE_REF = 0.0936, GAMMA_REF = 0.1754;
    c[0] = 1;
    for (int k = 1; k <= LREF; k++) c[k] = c[k - 1] * (1 - (A + 1) / k);

    const size_t steps = (size_t)(BURN + NMEAS);
    double *Ilog = malloc(sizeof(double) * steps), *S = malloc(sizeof(double) * steps);
    double *U = calloc(steps, sizeof(double));
    if (!Ilog || !S || !U) return 1;
    /* Input as in the reference's replay mode: xs = sigma * gauss(), I = mu + xs. */
    for (size_t n = 0; n < steps; n++) Ilog[n] = mu + sigma * gauss();
    /* Spikes of the reference neuron on that input. */
    st_t st;
    memset(&st, 0, sizeof st);
    double V, Vf;
    long cnt = 0;
    for (size_t n = 0; n < steps; n++) {
        S[n] = step(&st, Ilog[n], &V, &Vf);
        if ((long)n >= BURN) cnt += (long)S[n];
    }

    hr_config cf = {0};
    cf.neuron = SPIRES_NEURON_FLIF_GL; cf.N = 1; cf.num_inputs = 1; cf.L = LREF;
    cf.alpha = A; cf.tau_m = TAU; cf.V_th = VTH; cf.V_reset = 0; cf.bias = 0; cf.t_ref = 0;
    double W = 0.0, Win = 0.0;
    op2_result r;
    if (op2_measure(&cf, &W, &Win, Ilog, S, U, steps, (size_t)BURN, 0.10, &r)) { printf("op2 failed\n"); return 1; }

    int fails = 0;
    int a_ok = r.replay_mismatch == 0;
    fails += !a_ok;
    printf("H5a SPIRES FLIF_GL vs the reference neuron, same input, %zu steps: %ld spike mismatches"
           " (reference rate %.4f)  %s\n", steps, r.replay_mismatch, (double)cnt / NMEAS, a_ok ? "pass" : "FAIL");
    const double er = r.rate[0] / RATE_REF - 1, eg = r.gamma[0] / GAMMA_REF - 1;
    int b_ok = fabs(er) <= 0.03 && fabs(eg) <= 0.03;
    fails += !b_ok;
    printf("H5b op2: rate %.4f (ref %.4f, %+.1f%%), gamma %.4f (ref %.4f at h = 0.02, %+.1f%%),"
           " G_DC %.4f, h = %.5f  %s\n", r.rate[0], RATE_REF, 100 * er, r.gamma[0], GAMMA_REF, 100 * eg,
           r.G_DC, r.h[0], b_ok ? "pass" : "FAIL");
    printf("report: gamma at h/2, h, 2h = %.4f, %.4f, %.4f (reference 0.1756, 0.1754, 0.1748); flag %d;"
           " Vbar %.4f (reference mean Vf 1.2912)\n", r.slope[0] / r.G_DC, r.slope[1] / r.G_DC,
           r.slope[2] / r.G_DC, r.flag[0], r.Vbar[0]);
    printf(fails ? "H5: %d FAILURE(S)\n" : "H5: all checks passed\n", fails);
    op2_free(&r);
    free(Ilog); free(S); free(U);
    return fails != 0;
}
