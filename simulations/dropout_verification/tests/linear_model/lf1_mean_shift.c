/* LF1 (simulation_plan.md, Phase 1), SPIRES side: measure the survivors'
 * steady-state mean shift in a FLIF_GL_LINEAR reservoir after dropping nested
 * sets, and dump what lf1_check.py needs to compare it with
 *
 *     delta*_L(S) = (A_UU - eps_L Id)^{-1} W_US r_S     (experiment_metrics.tex)
 *
 * Operating point (synthetic until OP2 exists): each neuron is active with
 * probability 0.75, with gamma ~ U[0.05, 0.3] and r ~ U[0.02, 0.2]; inactive
 * neurons have gamma = r = 0. The input is constant, so every run settles to
 * a fixed point and the late-window mean is that fixed point.
 *
 * The golden point is made exact: Vbar = G_DC (W r + input_strength W_in u + b)
 * and offset = r - gamma .* Vbar. Then x = Vbar is the golden fixed point and
 * every neuron's mean transmitted value is exactly r.
 *
 * Gain modes:
 *   matched  spectral_radius chosen per alpha so that g0 * G_DC(alpha, L) = 0.8
 *            (decision D1, matched operating point)
 *   fixed    one spectral_radius for every alpha, g0 * 10 = 0.8 (G_DC at
 *            alpha = 1); W is the same at every alpha, so delta* depends on
 *            alpha only through eps_L
 *
 * Runs: golden, then f in {0.05, 0.2, 0.4} (k = round(f N)), each on a fresh
 * reservoir built from (config, seed); its W and W_in hash must equal the
 * golden run's (plan pitfall 11). Faults are injected before the first step.
 *
 * File layout (little-endian doubles; "hash" is a uint64 in a double slot):
 *   header[16] = N, NIN, L, STEPS, alpha, tau_m, bias, input_strength,
 *                spectral_radius, g0 (LAPACK), G_DC, NRUNS, WIN, mode (0 matched,
 *                1 fixed), 0, 0
 *   u[NIN], gamma[N], r[N], Vbar[N], offset[N], perm[N], W[N*N], W_in[N*NIN] (raw)
 *   then per run: k, hash, Vmean_last[N], Vmean_prev[N], out_mean_last[N]
 *   (means over the last WIN steps and the WIN steps before them)
 *
 * Usage: lf1_dump <alpha> <L> <steps> <matched|fixed> <out.bin>
 * Build and run: ./run_lf1.sh
 */
#include <lapacke.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"

#define N     400
#define NIN   3
#define NRUNS 4
#define WIN   1000

static const double FRAC[NRUNS] = {0.0, 0.05, 0.2, 0.4};
static const double U[NIN] = {0.3, -0.2, 0.1};
static const double TAU = 10.0, BIAS = 0.02, IS = 0.5, TARGET = 0.8;

static uint64_t sm_next(uint64_t *s)
{
    uint64_t z = (*s += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
static double sm_unif(uint64_t *s) { return (sm_next(s) >> 11) * 0x1.0p-53; }

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = p;
    for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 0x100000001B3ull; }
    return h;
}

static double gdc(double alpha, int L)
{
    double c = 1.0, eps = 1.0;
    for (int k = 1; k <= L; k++) { c *= 1.0 - (alpha + 1.0) / k; eps += c; }
    return 1.0 / (1.0 / TAU + eps);
}

/* rho(W diag(gamma)) with LAPACK dgeev. */
static double gain_radius(const double *W, const double *gamma)
{
    double *a = malloc(sizeof(double) * N * N), wr[N], wi[N], m = 0.0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) a[i * N + j] = W[i * N + j] * gamma[j];
    if (LAPACKE_dgeev(LAPACK_ROW_MAJOR, 'N', 'N', N, a, N, wr, wi, NULL, 1, NULL, 1) != 0) {
        fprintf(stderr, "dgeev failed\n"); exit(1);
    }
    for (int i = 0; i < N; i++) m = fmax(m, hypot(wr[i], wi[i]));
    free(a);
    return m;
}

static spires_reservoir *build(double alpha, int L, double rho)
{
    static double params[8];
    double p[8] = {1.0, 0.0, 0.0, TAU, alpha, (double)(L + 1), BIAS, 0.0};
    memcpy(params, p, sizeof p);
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = N; cfg.num_inputs = NIN; cfg.num_outputs = 1;
    cfg.spectral_radius = rho; cfg.ei_ratio = 0.5; cfg.input_strength = IS;
    cfg.connectivity = 0.1; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = SPIRES_NEURON_FLIF_GL_LINEAR;
    cfg.neuron_params = params; cfg.seed = 31;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { fprintf(stderr, "create failed\n"); exit(1); }
    return r;
}

int main(int argc, char **argv)
{
    if (argc != 6) { fprintf(stderr, "usage: %s alpha L steps matched|fixed out.bin\n", argv[0]); return 2; }
    const double alpha = atof(argv[1]);
    const int L = atoi(argv[2]), steps = atoi(argv[3]);
    const int fixed = strcmp(argv[4], "fixed") == 0;
    if (!fixed && strcmp(argv[4], "matched") != 0) { fprintf(stderr, "bad mode\n"); return 2; }
    if (steps < 2 * WIN) { fprintf(stderr, "steps < 2*WIN\n"); return 2; }

    /* Synthetic operating point and the fault order: the same for every alpha and L. */
    static double gamma[N], rr[N], perm[N], Vbar[N], off[N];
    uint64_t s = 7;
    for (int j = 0; j < N; j++) {
        int active = sm_unif(&s) < 0.75;
        double g = 0.05 + 0.25 * sm_unif(&s), rate = 0.02 + 0.18 * sm_unif(&s);
        gamma[j] = active ? g : 0.0;
        rr[j] = active ? rate : 0.0;
    }
    int idx[N];
    for (int j = 0; j < N; j++) idx[j] = j;
    uint64_t ps = 11;
    for (int j = N - 1; j > 0; j--) {   /* Fisher-Yates */
        int k = (int)(sm_next(&ps) % (uint64_t)(j + 1));
        int t = idx[j]; idx[j] = idx[k]; idx[k] = t;
    }
    for (int j = 0; j < N; j++) perm[j] = idx[j];

    /* spectral_radius: probe build at 1.0, then scale to the target g0. */
    const double G = gdc(alpha, L);
    static double W[N * N], Win[N * NIN];
    spires_reservoir *r = build(alpha, L, 1.0);
    spires_read_weights(r, W);
    spires_reservoir_destroy(r);
    const double g1 = gain_radius(W, gamma);
    const double rho = fixed ? TARGET / (g1 * 10.0) : TARGET / (g1 * G);

    FILE *f = fopen(argv[5], "wb");
    if (!f) { perror(argv[5]); return 1; }
    uint64_t golden_hash = 0;
    static double V[N], out[N], mlast[N], mprev[N], olast[N];

    for (int run = 0; run < NRUNS; run++) {
        r = build(alpha, L, rho);                       /* fresh reservoir per run */
        spires_read_weights(r, W);
        spires_read_input_weights(r, Win, sizeof Win);
        uint64_t h = fnv(fnv(0xCBF29CE484222325ull, W, sizeof W), Win, sizeof Win);
        if (run == 0) {
            golden_hash = h;
            for (int i = 0; i < N; i++) {
                double d = BIAS;
                for (int j = 0; j < N; j++) d += W[i * N + j] * rr[j];
                for (int k = 0; k < NIN; k++) d += IS * Win[i * NIN + k] * U[k];
                Vbar[i] = G * d;
                off[i] = rr[i] - gamma[i] * Vbar[i];
            }
            double g0 = gain_radius(W, gamma);
            double header[16] = {N, NIN, L, steps, alpha, TAU, BIAS, IS, rho, g0, G,
                                 NRUNS, WIN, fixed, 0, 0};
            fwrite(header, sizeof(double), 16, f);
            fwrite(U, sizeof(double), NIN, f);
            fwrite(gamma, sizeof(double), N, f); fwrite(rr, sizeof(double), N, f);
            fwrite(Vbar, sizeof(double), N, f); fwrite(off, sizeof(double), N, f);
            fwrite(perm, sizeof(double), N, f);
            fwrite(W, sizeof(double), N * N, f); fwrite(Win, sizeof(double), N * NIN, f);
        } else if (h != golden_hash) {
            fprintf(stderr, "run %d: W/W_in hash differs from the golden run\n", run);
            return 1;
        }
        spires_set_linear_output(r, gamma, off);

        const int k = (int)lround(FRAC[run] * N);
        spires_fault_system *fs = NULL;
        if (k > 0) {
            spires_create_fault_system(r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs);
            for (int m = 0; m < k; m++)
                if (spires_fault_neuron(r, fs, (size_t)idx[m]) != SPIRES_OK) { fprintf(stderr, "fault failed\n"); return 1; }
        }

        memset(mlast, 0, sizeof mlast); memset(mprev, 0, sizeof mprev); memset(olast, 0, sizeof olast);
        for (int t = 0; t < steps; t++) {
            spires_step(r, U);
            if (t >= steps - 2 * WIN) {
                spires_read_reservoir_state(r, V);
                double *acc = t >= steps - WIN ? mlast : mprev;
                for (int i = 0; i < N; i++) acc[i] += V[i];
                if (t >= steps - WIN) {
                    spires_read_output_state(r, out);
                    for (int i = 0; i < N; i++) olast[i] += out[i];
                }
            }
        }
        for (int i = 0; i < N; i++) { mlast[i] /= WIN; mprev[i] /= WIN; olast[i] /= WIN; }

        double kd = k, hd;
        memcpy(&hd, &h, sizeof hd);
        fwrite(&kd, sizeof(double), 1, f); fwrite(&hd, sizeof(double), 1, f);
        fwrite(mlast, sizeof(double), N, f); fwrite(mprev, sizeof(double), N, f);
        fwrite(olast, sizeof(double), N, f);

        if (fs) spires_destroy_fault_system(fs);
        spires_reservoir_destroy(r);
    }
    fclose(f);
    return 0;
}
