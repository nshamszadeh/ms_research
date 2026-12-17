/* H1c (simulation_plan.md, Phase 0): steps per second of a single-threaded
 * N = 400, p = 0.1 reservoir. A measurement, not a pass/fail test.
 *
 * Usage: b_h1 <spiking|linear> <L> <num_inputs> <reset_every>
 *   reset_every = 0: no resets; warm up L + 100 steps (untimed) so the history
 *   window is full, then time STEPS steps.
 *   reset_every = k > 0: reset every k steps (N-MNIST-like samples), so the
 *   history never exceeds k; time STEPS steps including the resets.
 * Prints one line: type L inputs reset steps/s ms/step (median of 3 repeats).
 * Run single-threaded: OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1. See run_h1.sh.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "spires.h"

#define N      400
#define STEPS  2000
#define REPS   3

static double urand(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFFFF) / (double)0x1000000; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + 1e-9 * t.tv_nsec; }
static int cmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

int main(int argc, char **argv)
{
    if (argc != 5) { fprintf(stderr, "usage: %s <spiking|linear> <L> <num_inputs> <reset_every>\n", argv[0]); return 2; }
    int linear = strcmp(argv[1], "linear") == 0;
    int L = atoi(argv[2]), nin = atoi(argv[3]), reset_every = atoi(argv[4]);

    double params[8] = {1.0, 0.0, 0.0, 10.0, 0.5, (double)(L + 1), 0.08, 0.0};
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = N; cfg.num_inputs = (size_t)nin; cfg.num_outputs = 1;
    cfg.spectral_radius = linear ? 0.05 : 0.9;
    cfg.ei_ratio = 0.5; cfg.input_strength = 0.5;
    cfg.connectivity = 0.1; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM;
    cfg.neuron_type = linear ? SPIRES_NEURON_FLIF_GL_LINEAR : SPIRES_NEURON_FLIF_GL;
    cfg.neuron_params = params; cfg.seed = 7;

    double *u = malloc((size_t)nin * sizeof(double));
    double t[REPS];
    unsigned seed = 1;
    for (int rep = 0; rep < REPS; rep++) {
        spires_reservoir *r = NULL;
        if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { fprintf(stderr, "create failed\n"); return 2; }
        if (linear) {
            double g[N], o[N];
            for (int i = 0; i < N; i++) { g[i] = 0.05 + 0.25 * urand(&seed); o[i] = 0.0; }
            spires_set_linear_output(r, g, o);
        }
        if (reset_every == 0)
            for (int n = 0; n < L + 100; n++) {
                for (int k = 0; k < nin; k++) u[k] = urand(&seed);
                spires_step(r, u);
            }
        double t0 = now();
        for (int n = 0; n < STEPS; n++) {
            if (reset_every > 0 && n % reset_every == 0) spires_reservoir_reset(r);
            for (int k = 0; k < nin; k++) u[k] = urand(&seed);
            spires_step(r, u);
        }
        t[rep] = now() - t0;
        spires_reservoir_destroy(r);
    }
    qsort(t, REPS, sizeof t[0], cmp);
    double sps = STEPS / t[REPS / 2];
    printf("  %-15s %5d %6d %8d %12.0f %10.3f\n", linear ? "linear" : "spiking", L, nin, reset_every, sps, 1e3 / sps);
    free(u);
    return 0;
}
