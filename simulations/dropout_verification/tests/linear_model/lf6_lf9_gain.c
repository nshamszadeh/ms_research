/* LF6 and LF9 (simulation_plan.md, Phase 1), SPIRES-style matrices.
 *
 * LF6 (gain shrinkage): after deleting the nested set S (CLAMP_LOW), compare
 *     g(S) = rho(W_UU diag(gamma_U))   with   g0 sqrt(1 - f_act),
 * f_act = fraction of active neurons (gamma > 0) removed (eq:geff;
 * experiment_metrics.tex, "Effective recurrent gain").
 * LF9 (rescaling restores the gain): scale with A5 by c = g0 / g(S), read W
 * back and check rho(W_c diag(gamma)) = g0 to 1e-10. Also checks that A5 gave
 * exactly c * W_S, bitwise.
 *
 * Matrices: SPIRES_CONN_RANDOM, p = 0.1, ei_ratio = 0.5 (per synapse),
 * spectral_radius = 1, N in {400, 1000}, cfg.seed = 1..10.
 * gamma: "homog" (0.15 everywhere) and "het" (synthetic stand-in for OP2:
 * active with probability 0.75, gamma ~ U[0.05, 0.3], else 0; drawn per seed).
 * Fault order: one random permutation per seed; S(f) is its first round(fN)
 * entries, f in {0.1, 0.2, 0.4}, nested.
 * Every (gamma, f) case runs on a fresh reservoir whose W and W_in hash must
 * equal the probe build's (plan pitfall 11). The fault-free reference W0 is
 * from the probe build. Eigenvalues: LAPACKE_dgeev.
 *
 * Output: one line per case on stdout (see the header line it prints).
 * With a dump directory, also writes lf6_dump_N<N>.bin for seed 1:
 *   W0[N*N], gamma_het[N], perm[N] (doubles), for lf6_check.py's cross-check.
 *
 * Usage: lf6_lf9 <N> [dumpdir]
 * Build and run: ./run_lf6_lf9.sh
 */
#include <lapacke.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"

#define NSEEDS 10
#define NF 3
static const double FRAC[NF] = {0.1, 0.2, 0.4};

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

static double gain_radius(int n, const double *W, const double *gamma, double *work)
{
    double *wr = malloc(sizeof(double) * n), *wi = malloc(sizeof(double) * n), m = 0.0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) work[(size_t)i * n + j] = W[(size_t)i * n + j] * gamma[j];
    if (LAPACKE_dgeev(LAPACK_ROW_MAJOR, 'N', 'N', n, work, n, wr, wi, NULL, 1, NULL, 1) != 0) {
        fprintf(stderr, "dgeev failed\n"); exit(1);
    }
    for (int i = 0; i < n; i++) m = fmax(m, hypot(wr[i], wi[i]));
    free(wr); free(wi);
    return m;
}

static spires_reservoir *build(int n, uint64_t seed, double *W, double *Win, uint64_t *hash)
{
    static double params[8] = {1.0, 0.0, 0.0, 10.0, 0.5, 65.0, 0.0, 0.0};
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = (size_t)n; cfg.num_inputs = 1; cfg.num_outputs = 1;
    cfg.spectral_radius = 1.0; cfg.ei_ratio = 0.5; cfg.input_strength = 1.0;
    cfg.connectivity = 0.1; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = SPIRES_NEURON_FLIF_GL;
    cfg.neuron_params = params; cfg.seed = seed;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { fprintf(stderr, "create failed\n"); exit(1); }
    spires_read_weights(r, W);
    spires_read_input_weights(r, Win, sizeof(double) * (size_t)n);
    *hash = fnv(fnv(0xCBF29CE484222325ull, W, sizeof(double) * (size_t)n * n), Win, sizeof(double) * (size_t)n);
    return r;
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 3) { fprintf(stderr, "usage: %s N [dumpdir]\n", argv[0]); return 2; }
    const int n = atoi(argv[1]);
    const size_t nn = (size_t)n * n;
    double *W0 = malloc(sizeof(double) * nn), *WS = malloc(sizeof(double) * nn);
    double *Wc = malloc(sizeof(double) * nn), *work = malloc(sizeof(double) * nn);
    double *Win = malloc(sizeof(double) * n), *perm = malloc(sizeof(double) * n);
    double *gam[2] = {malloc(sizeof(double) * n), malloc(sizeof(double) * n)};
    int *idx = malloc(sizeof(int) * n);
    char *failed = malloc((size_t)n);
    const char *gname[2] = {"homog", "het"};
    int nbad = 0;

    printf("# matrix N seed gamma f k f_act g0 gS pred lf6_relerr c gc lf9_relerr bitwise\n");
    for (uint64_t seed = 1; seed <= NSEEDS; seed++) {
        uint64_t h0, h;
        spires_reservoir *r = build(n, seed, W0, Win, &h0);
        spires_reservoir_destroy(r);

        uint64_t gs = seed + 1000;
        for (int j = 0; j < n; j++) {
            gam[0][j] = 0.15;
            int active = sm_unif(&gs) < 0.75;
            double g = 0.05 + 0.25 * sm_unif(&gs);
            gam[1][j] = active ? g : 0.0;
        }
        uint64_t ps = seed;
        for (int j = 0; j < n; j++) idx[j] = j;
        for (int j = n - 1; j > 0; j--) {
            int k = (int)(sm_next(&ps) % (uint64_t)(j + 1));
            int t = idx[j]; idx[j] = idx[k]; idx[k] = t;
        }
        for (int j = 0; j < n; j++) perm[j] = idx[j];

        if (argc == 3 && seed == 1) {
            char p[4096];
            snprintf(p, sizeof p, "%s/lf6_dump_N%d.bin", argv[2], n);
            FILE *f = fopen(p, "wb");
            if (!f) { perror(p); return 1; }
            fwrite(W0, sizeof(double), nn, f);
            fwrite(gam[1], sizeof(double), (size_t)n, f);
            fwrite(perm, sizeof(double), (size_t)n, f);
            fclose(f);
        }

        for (int gk = 0; gk < 2; gk++) {
            const double *gamma = gam[gk];
            const double g0 = gain_radius(n, W0, gamma, work);
            int nact = 0;
            for (int j = 0; j < n; j++) nact += gamma[j] > 0;

            for (int fi = 0; fi < NF; fi++) {
                const int k = (int)lround(FRAC[fi] * n);
                r = build(n, seed, WS, Win, &h);     /* fresh reservoir per case */
                if (h != h0) { fprintf(stderr, "hash differs from probe build\n"); return 1; }
                spires_fault_system *fs = NULL;
                spires_create_fault_system(r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs);
                memset(failed, 0, (size_t)n);
                int kact = 0;
                for (int m = 0; m < k; m++) {
                    if (spires_fault_neuron(r, fs, (size_t)idx[m]) != SPIRES_OK) { fprintf(stderr, "fault failed\n"); return 1; }
                    failed[idx[m]] = 1;
                    kact += gamma[idx[m]] > 0;
                }
                spires_read_weights(r, WS);
                /* CLAMP_LOW must zero exactly the failed rows and columns. */
                for (int i = 0; i < n; i++)
                    for (int j = 0; j < n; j++) {
                        double want = (failed[i] || failed[j]) ? 0.0 : W0[(size_t)i * n + j];
                        if (WS[(size_t)i * n + j] != want) { fprintf(stderr, "W_S wrong at %d,%d\n", i, j); return 1; }
                    }
                const double gS = gain_radius(n, WS, gamma, work);
                const double f_act = (double)kact / nact;
                const double pred = g0 * sqrt(1.0 - f_act);

                const double c = g0 / gS;
                if (spires_scale_recurrent_weights(r, c) != SPIRES_OK) { fprintf(stderr, "A5 refused\n"); return 1; }
                spires_read_weights(r, Wc);
                int bitwise = 1;
                for (size_t q = 0; q < nn; q++) bitwise &= Wc[q] == c * WS[q];
                const double gc = gain_radius(n, Wc, gamma, work);
                const double e9 = fabs(gc / g0 - 1.0);
                nbad += e9 > 1e-10 || !bitwise;

                printf("spires %d %llu %s %.1f %d %.6f %.15e %.15e %.15e %+.6e %.15e %.15e %.3e %d\n",
                       n, (unsigned long long)seed, gname[gk], FRAC[fi], k, f_act, g0, gS, pred,
                       gS / pred - 1.0, c, gc, e9, bitwise);
                spires_destroy_fault_system(fs);
                spires_reservoir_destroy(r);
            }
        }
    }
    fprintf(stderr, "lf6_lf9 N=%d: %s\n", n, nbad ? "LF9 FAILURES" : "LF9 checks passed");
    free(W0); free(WS); free(Wc); free(work); free(Win); free(perm); free(gam[0]); free(gam[1]);
    free(idx); free(failed);
    return nbad != 0;
}
