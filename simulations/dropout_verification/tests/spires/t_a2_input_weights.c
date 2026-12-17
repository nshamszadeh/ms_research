/* A2 (spires_additions_A1_A2_A5.md): spires_read_input_weights returns the raw
 * W_in, without input_strength.
 *
 *   A2a  the reservoir really applies input_strength * W_in: a FLIF_GL_LINEAR
 *        reservoir with gain 0, offset 0, V_rest 0 and bias 0, stepped once from
 *        reset with the unit input e_k, has V_i = input_strength * W_in[i,k]
 *        bitwise (no recurrent term, no leak, no history on the first step)
 *   A2b  same config and seed -> identical buffers; another seed -> different
 *   A2c  faulting 10 neurons, then restoring, leaves the buffer unchanged
 *   A2d  entries have magnitude in [0, 1); positive fraction vs ei_ratio
 *        (reported, not judged)
 *   A2e  NULL handle, NULL buffer, wrong buffer_size -> SPIRES_ERR_INVALID_ARG,
 *        buffer untouched
 *
 * Build and run from this folder:
 *   S=../../../../../spires-rl-1.0
 *   gcc -O2 -std=c11 -I$S/include t_a2_input_weights.c $S/lib/libspires.a \
 *       -fopenmp -lopenblas -llapacke -lm -o t_a2 && ./t_a2
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"

#define N    60
#define NIN  5
#define SZ   (N * NIN * sizeof(double))

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

/* FLIF_GL layout: V_th, V_reset, V_rest, tau_m, alpha, T_mem, bias, t_ref */
static double params[8] = {1.0, 0.0, 0.0, 10.0, 0.5, 65.0, 0.0, 0.0};

static spires_reservoir *make(spires_neuron_type type, size_t n, size_t nin,
                              double input_strength, double ei_ratio, uint64_t seed)
{
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = n; cfg.num_inputs = nin; cfg.num_outputs = 1;
    cfg.spectral_radius = 0.5; cfg.ei_ratio = ei_ratio; cfg.input_strength = input_strength;
    cfg.connectivity = 0.2; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = type;
    cfg.neuron_params = params; cfg.seed = seed;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { printf("create failed\n"); exit(2); }
    return r;
}

int main(void)
{
    const double is = 0.37;
    static double Win[N * NIN], Win2[N * NIN];

    /* A2a */
    {
        spires_reservoir *r = make(SPIRES_NEURON_FLIF_GL_LINEAR, N, NIN, is, 0.5, 11);
        double zero[N] = {0};
        spires_set_linear_output(r, zero, zero);
        CHECK(spires_read_input_weights(r, Win, SZ) == SPIRES_OK, "A2a read failed");
        int bad = 0;
        for (int k = 0; k < NIN; k++) {
            double u[NIN] = {0}, V[N];
            u[k] = 1.0;
            spires_reservoir_reset(r);
            spires_step(r, u);
            spires_read_reservoir_state(r, V);
            for (int i = 0; i < N; i++)
                if (V[i] != is * Win[i * NIN + k]) {
                    if (bad < 3) printf("  A2a i=%d k=%d V=%.17g expected=%.17g\n", i, k, V[i], is * Win[i * NIN + k]);
                    bad++;
                }
        }
        CHECK(bad == 0, "A2a %d entries differ from input_strength * W_in", bad);
        spires_reservoir_destroy(r);
    }

    /* A2b */
    {
        spires_reservoir *a = make(SPIRES_NEURON_FLIF_GL, N, NIN, is, 0.5, 11);
        spires_reservoir *b = make(SPIRES_NEURON_FLIF_GL, N, NIN, is, 0.5, 11);
        spires_reservoir *c = make(SPIRES_NEURON_FLIF_GL, N, NIN, is, 0.5, 12);
        spires_read_input_weights(a, Win, SZ);
        spires_read_input_weights(b, Win2, SZ);
        CHECK(memcmp(Win, Win2, SZ) == 0, "A2b same seed gives different W_in");
        spires_read_input_weights(c, Win2, SZ);
        CHECK(memcmp(Win, Win2, SZ) != 0, "A2b different seed gives identical W_in");

        /* A2c */
        spires_fault_system *fs = NULL;
        CHECK(spires_create_fault_system(a, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs) == SPIRES_OK, "A2c fault system");
        for (size_t j = 0; j < 10; j++) spires_fault_neuron(a, fs, 3 * j + 1);
        spires_read_input_weights(a, Win2, SZ);
        CHECK(memcmp(Win, Win2, SZ) == 0, "A2c W_in changed by faults");
        spires_restore_reservoir(a, fs);
        spires_read_input_weights(a, Win2, SZ);
        CHECK(memcmp(Win, Win2, SZ) == 0, "A2c W_in changed by restore");

        /* A2e */
        for (size_t i = 0; i < N * NIN; i++) Win2[i] = -7.0;
        CHECK(spires_read_input_weights(NULL, Win2, SZ) == SPIRES_ERR_INVALID_ARG, "A2e NULL handle");
        CHECK(spires_read_input_weights(a, NULL, SZ) == SPIRES_ERR_INVALID_ARG, "A2e NULL buffer");
        CHECK(spires_read_input_weights(a, Win2, SZ - sizeof(double)) == SPIRES_ERR_INVALID_ARG, "A2e short size");
        CHECK(spires_read_input_weights(a, Win2, SZ + sizeof(double)) == SPIRES_ERR_INVALID_ARG, "A2e long size");
        CHECK(spires_read_input_weights(a, Win2, NIN * sizeof(double)) == SPIRES_ERR_INVALID_ARG, "A2e one-row size");
        int touched = 0;
        for (size_t i = 0; i < N * NIN; i++) if (Win2[i] != -7.0) touched = 1;
        CHECK(!touched, "A2e buffer written on error");

        spires_destroy_fault_system(fs);
        spires_reservoir_destroy(a); spires_reservoir_destroy(b); spires_reservoir_destroy(c);
    }

    /* A2d */
    {
        const size_t n = 400, nin = 8;
        const double ei = 0.8;
        spires_reservoir *r = make(SPIRES_NEURON_FLIF_GL, n, nin, is, ei, 5);
        double *w = malloc(n * nin * sizeof(double));
        CHECK(spires_read_input_weights(r, w, n * nin * sizeof(double)) == SPIRES_OK, "A2d read");
        size_t pos = 0, out = 0;
        for (size_t i = 0; i < n * nin; i++) {
            if (w[i] > 0) pos++;
            if (!(fabs(w[i]) < 1.0)) out++;
        }
        CHECK(out == 0, "A2d %zu entries with |w| >= 1", out);
        printf("A2d positive fraction %.4f (ei_ratio %.2f, %zu entries)\n",
               (double)pos / (double)(n * nin), ei, n * nin);
        free(w);
        spires_reservoir_destroy(r);
    }

    printf(failures ? "A2: %d FAILURE(S)\n" : "A2: all checks passed\n", failures);
    return failures != 0;
}
