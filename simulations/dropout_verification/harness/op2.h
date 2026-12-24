/* OP2: the golden operating point of a fault-free spiking run
 * (simulation_plan.md §5.6, Phase 2), for any task.
 *
 * Input: the run's A1 log (total synaptic input I_{n,j} without the bias, as
 * consumed on step n), its spikes s_{n,j} and its inputs u_n, for all steps
 * since the reservoir's last reset, and the measurement window [n0, steps).
 *
 * Per neuron j, over the window:
 *   rate r_j, mean input Ibar_j, input std sigma_j (1/T normalization), and
 *   the mean free potential Vbar_j = G_DC (Ibar_j + b) (V_rest = 0; exact for
 *   time averages, plan §5.6).
 *   gamma_j by replay: the neuron alone (SPIRES's own init_neuron /
 *   update_neuron, same parameters) on its logged input shifted by d for every
 *   step since the reset, d in {0, +-h/2, +-h, +-2h}, h = 0.2 sigma_j. The
 *   window rate at each shift gives central-difference slopes of rate against
 *   input at h/2, h and 2h; gamma_j = slope(h) / G_DC (eq:fI). The d = 0
 *   replay must reproduce the logged spikes bitwise (H3, checked every run).
 *   Active: r_j > 0. An active neuron is flagged if slope(h) = 0 (flag 2) or
 *   if slope(h/2) or slope(2h) differs from slope(h) by more than tol
 *   relative (flag 1; plan tol = 10%). gamma_j is slope(h) / G_DC either way.
 * Network:
 *   g0 = rho(W diag(gamma)) (LAPACK), reported with g0 * G_DC; also g0 under
 *   the alternative gamma rules of DEBT TD9 (op2_result, below).
 *   Mean-input identity (plan, OP2 check): Ibar_j against
 *   sum_k W_jk r'_k + (W_in_eff ubar)_j, where r'_k is the rate over the window
 *   shifted back one step (the recurrent input on step n carries the spikes of
 *   step n-1; this is the "edge term") and ubar the window mean of u. Reported
 *   as max_j |difference| / max_j |Ibar_j|, also with the unshifted rates.
 *
 * Only for SPIRES_NEURON_FLIF_GL. Cost: 7 single-neuron replays per neuron,
 * about 7 reservoir runs of the same length.
 */
#ifndef OP2_H
#define OP2_H

#include <stddef.h>
#include <stdio.h>
#include "harness.h"

typedef struct {
    size_t N, T, n0, steps;
    double G_DC, eps_L, tol;
    double *rate, *I_mean, *I_std, *Vbar, *gamma, *h;
    double *slope;             /* N x 3: slopes at h/2, h, 2h (rate per unit input) */
    int *active, *flag;
    size_t n_active, n_flag1, n_flag2;
    long replay_mismatch;      /* d = 0 replay vs logged spikes, neuron-steps */
    double g0;
    double mean_input_err, mean_input_err_unshifted;
    /* DEBT TD9, reported only (g0 above keeps the current rule): g0 with
     * gamma_j taken as the median of the three slopes / G_DC, as slope(2h) / G_DC,
     * with flagged neurons' gamma set to 0, and with never-firing neurons'
     * gamma set to 0 (slope(h) otherwise); and the fraction of active neurons
     * whose step sizes agree at tolerances OP2_NTOL_ALT. */
    double g0_median, g0_2h, g0_flag_zero, g0_silent_zero;
    double frac_ok_alt[3];
} op2_result;

#define OP2_NTOL_ALT 3
extern const double OP2_TOL_ALT[OP2_NTOL_ALT];   /* 0.2, 0.3, 0.5 */

/* W: N x N row-major (W[i*N+j] from j to i); Win_eff: N x nin, already
 * multiplied by input_strength; Ilog, S: steps x N; U: steps x nin. n0 >= 1.
 * (Not named I: <complex.h>, which LAPACKE includes, defines I.)
 * Returns 0 or -1. */
int op2_measure(const hr_config *c, const double *W, const double *Win_eff,
                const double *Ilog, const double *S, const double *U,
                size_t steps, size_t n0, double tol, op2_result *out);
void op2_free(op2_result *r);
/* Writes "op2": {...} (no trailing comma); per-neuron arrays if arrays != 0. */
void op2_json(FILE *f, const op2_result *r, int arrays);
/* rho(W diag(gamma)) for an N x N row-major W, by LAPACK dgeev. -1 on error. */
double op2_gain_radius(const double *W, const double *gamma, size_t N);

#endif
