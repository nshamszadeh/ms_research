/* T4 (simulation_plan.md, Phase 0), C side: run a FLIF_GL_LINEAR reservoir and
 * dump everything t4_reference.py needs to recompute it from eq:linfor.
 *
 *   T4a  alpha in {0.3, 0.7, 1.0}, L = 64,   N = 60,  V_rest = 0
 *   T4b  alpha = 0.5,             L = 1024, N = 400, V_rest = 0
 *   T4c  alpha = 0.5, L = 64, N = 60, V_rest = 0, 12 neurons failed after step 2000
 *   T4d  alpha = 0.5, L = 64, N = 60, V_rest = 0.2 (reported only: the plan fixes
 *        V_rest = 0, and SPIRES's start-up differs from the zero-history
 *        convention when V_rest != 0)
 *
 * Gains U[0.05, 0.3], offsets U[-0.05, 0.05], bias 0.02, i.i.d. input
 * U[-0.5, 0.5], 10^4 steps. spectral_radius is set so that
 * rho(W diag(gain)) * G_DC is about 0.8 (stable; raw-V output would diverge, T7).
 *
 * File layout (all little-endian doubles):
 *   header[16] = N, NIN, L, STEPS, alpha, tau_m, V_rest, bias, input_strength,
 *                fault_step (0 = none), n_failed, spectral_radius, 0, 0, 0, 0
 *   failed[n_failed], W[N*N] (row-major, W[i*N+j] from j to i), W_in[N*NIN]
 *   (raw, A2), gain[N], offset[N], U[STEPS*NIN], V[STEPS*N] (V after each step)
 *
 * Usage: t4_dump <outdir>   (writes t4a_0.3.bin, ..., t4d.bin)
 * Build and run from this folder: ./run_t4.sh
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"

#define NIN   3
#define STEPS 10000

static double urand(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFFFF) / (double)0x1000000; }

static int dump(const char *path, size_t n, int L, double alpha, double vrest, int fault_step, int n_failed)
{
    const double tau = 10.0, bias = 0.02, is = 0.5;

    /* G_DC = (1/tau + eps_L)^-1, eps_L = sum_{k=0}^{L} c_k (Section 5.1) */
    double c = 1.0, eps = 1.0;
    for (int k = 1; k <= L; k++) { c *= 1.0 - (alpha + 1.0) / k; eps += c; }
    const double gdc = 1.0 / (1.0 / tau + eps);
    const double rho = 0.8 / (gdc * 0.1893);   /* 0.1893 = rms of U[0.05, 0.3] */

    double params[8] = {1.0, 0.0, vrest, tau, alpha, (double)(L + 1), bias, 0.0};
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = n; cfg.num_inputs = NIN; cfg.num_outputs = 1;
    cfg.spectral_radius = rho; cfg.ei_ratio = 0.5; cfg.input_strength = is;
    cfg.connectivity = 0.1; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = SPIRES_NEURON_FLIF_GL_LINEAR;
    cfg.neuron_params = params; cfg.seed = 31;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { fprintf(stderr, "create failed\n"); return 1; }

    double *g = malloc(n * sizeof(double)), *o = malloc(n * sizeof(double));
    unsigned s = 5;
    for (size_t i = 0; i < n; i++) { g[i] = 0.05 + 0.25 * urand(&s); o[i] = 0.1 * (urand(&s) - 0.5); }
    spires_set_linear_output(r, g, o);

    double *W = malloc(n * n * sizeof(double)), *Win = malloc(n * NIN * sizeof(double));
    double *U = malloc((size_t)STEPS * NIN * sizeof(double)), *V = malloc((size_t)STEPS * n * sizeof(double));
    double failed[12];
    spires_read_weights(r, W);   /* before any fault: the reference zeroes rows/columns itself */
    spires_read_input_weights(r, Win, n * NIN * sizeof(double));

    spires_fault_system *fs = NULL;
    if (fault_step) spires_create_fault_system(r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs);

    unsigned us = 77;
    for (int t = 0; t < STEPS; t++) {
        if (fault_step && t == fault_step)
            for (int k = 0; k < n_failed; k++) {
                failed[k] = (double)(5 * k + 2);
                spires_fault_neuron(r, fs, (size_t)(5 * k + 2));
            }
        for (int k = 0; k < NIN; k++) U[t * NIN + k] = urand(&us) - 0.5;
        spires_step(r, &U[t * NIN]);
        spires_read_reservoir_state(r, &V[(size_t)t * n]);
    }

    double header[16] = {(double)n, NIN, L, STEPS, alpha, tau, vrest, bias, is,
                         fault_step, n_failed, rho, 0, 0, 0, 0};
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return 1; }
    fwrite(header, sizeof(double), 16, f);
    fwrite(failed, sizeof(double), (size_t)n_failed, f);
    fwrite(W, sizeof(double), n * n, f);
    fwrite(Win, sizeof(double), n * NIN, f);
    fwrite(g, sizeof(double), n, f);
    fwrite(o, sizeof(double), n, f);
    fwrite(U, sizeof(double), (size_t)STEPS * NIN, f);
    fwrite(V, sizeof(double), (size_t)STEPS * n, f);
    fclose(f);

    if (fs) spires_destroy_fault_system(fs);
    spires_reservoir_destroy(r);
    free(g); free(o); free(W); free(Win); free(U); free(V);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: %s <outdir>\n", argv[0]); return 2; }
    char p[4096];
    const double a4a[3] = {0.3, 0.7, 1.0};
    int err = 0;
    for (int k = 0; k < 3; k++) {
        snprintf(p, sizeof p, "%s/t4a_%.1f.bin", argv[1], a4a[k]);
        err |= dump(p, 60, 64, a4a[k], 0.0, 0, 0);
    }
    snprintf(p, sizeof p, "%s/t4b.bin", argv[1]); err |= dump(p, 400, 1024, 0.5, 0.0, 0, 0);
    snprintf(p, sizeof p, "%s/t4c.bin", argv[1]); err |= dump(p, 60, 64, 0.5, 0.0, 2000, 12);
    snprintf(p, sizeof p, "%s/t4d.bin", argv[1]); err |= dump(p, 60, 64, 0.5, 0.2, 0, 0);
    return err;
}
