/* A5 (spires_additions_A1_A2_A5.md, small design): spires_scale_recurrent_weights
 * multiplies every recurrent weight by c; a scaled reservoir refuses restore.
 *
 *   A5a  sparse and dense: every entry of W becomes c * w bitwise; zeros stay 0
 *   A5b  after faulting 12 neurons: failed rows and columns still 0, survivors c * w
 *   A5c  after fault + scale: restore_reservoir and restore_neuron both refused;
 *        W, V and the fault state unchanged
 *   A5d  scale with no faults: restore_reservoir refused
 *   A5e  after scaling, stepping, a further fault and reset all still work;
 *        the new fault's row and column are 0
 *   A5f  c in {0, -1, NaN, +inf} and a NULL handle refused, W unchanged, and the
 *        reservoir can still be faulted and restored (flag not set)
 *   A5g  a reservoir with STDP plasticity is refused, W unchanged
 *   A5h  SPIRES_EI_PER_NEURON, c = 2: every nonzero keeps its sign
 *   A5i  build, fault, scale, destroy, rebuild from the same (config, seed):
 *        W and W_in bitwise equal to the first build's (the harness rule)
 *   A5j  FLIF_GL_LINEAR: one step after scaling, the survivors' recurrent input
 *        (A1) equals c times that of an unscaled twin, to 1e-14 relative
 *
 * Build and run from this folder:
 *   S=../../../../../spires-rl-1.0
 *   gcc -O2 -std=c11 -I$S/include t_a5_scale.c $S/lib/libspires.a \
 *       -fopenmp -lopenblas -llapacke -lm -o t_a5 && ./t_a5
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"

#define N    60
#define NIN  3
#define WSZ  (N * N * sizeof(double))
#define C    1.37

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static double urand(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFFFF) / (double)0x1000000; }

/* FLIF_GL layout: V_th, V_reset, V_rest, tau_m, alpha, T_mem, bias, t_ref */
static double params[8] = {1.0, 0.0, 0.0, 10.0, 0.5, 65.0, 0.08, 0.0};
/* STDP: tau_plus, tau_minus, lambda, alpha, mu_plus, mu_minus, tau_i, eta, rho_0, w_max */
static double stdp[10] = {20.0, 20.0, 0.01, 1.0, 0.0, 0.0, 20.0, 0.01, 0.05, 1.0};

static spires_reservoir *make_full(spires_neuron_type type, spires_synapse_backend backend,
                                   spires_ei_mode ei, spires_plasticity_type pl, uint64_t seed)
{
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = N; cfg.num_inputs = NIN; cfg.num_outputs = 1;
    cfg.spectral_radius = 0.9; cfg.ei_ratio = 0.6; cfg.input_strength = 0.5;
    cfg.connectivity = 0.2; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = type;
    cfg.synapse_backend = backend; cfg.ei_mode = ei;
    cfg.plasticity_type = pl; cfg.plasticity_params = (pl == SPIRES_PLASTICITY_NONE) ? NULL : stdp;
    cfg.neuron_params = params; cfg.seed = seed;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { printf("create failed\n"); exit(2); }
    return r;
}
static spires_reservoir *make(spires_synapse_backend backend)
{
    return make_full(SPIRES_NEURON_FLIF_GL, backend, SPIRES_EI_PER_SYNAPSE, SPIRES_PLASTICITY_NONE, 11);
}
static spires_fault_system *make_fs(spires_reservoir *r)
{
    spires_fault_system *fs = NULL;
    if (spires_create_fault_system(r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs) != SPIRES_OK) { printf("fs failed\n"); exit(2); }
    return fs;
}
static void run(spires_reservoir *r, int steps, unsigned seed)
{
    double u[NIN];
    for (int n = 0; n < steps; n++) {
        for (int k = 0; k < NIN; k++) u[k] = urand(&seed);
        spires_step(r, u);
    }
}

static const int failed[12] = {1, 4, 9, 13, 20, 22, 31, 38, 44, 50, 55, 59};
static int is_failed(int i) { for (int k = 0; k < 12; k++) if (failed[k] == i) return 1; return 0; }

int main(void)
{
    static double W0[N * N], W1[N * N], W2[N * N];

    /* A5a, A5b, A5c on both backends */
    for (int b = 0; b < 2; b++) {
        const char *bn = b ? "dense" : "sparse";

        spires_reservoir *r = make((spires_synapse_backend)b);
        spires_read_weights(r, W0);
        CHECK(spires_scale_recurrent_weights(r, C) == SPIRES_OK, "A5a %s scale failed", bn);
        spires_read_weights(r, W1);
        int bad = 0, nz = 0;
        for (int k = 0; k < N * N; k++) {
            double e = C * W0[k];
            if (memcmp(&W1[k], &e, sizeof e)) bad++;
            if (W0[k] != 0.0) nz++;
        }
        CHECK(bad == 0, "A5a %s: %d entries differ from c*w", bn, bad);
        printf("A5a %s: %d nonzero weights scaled\n", bn, nz);
        spires_reservoir_destroy(r);

        /* A5b */
        r = make((spires_synapse_backend)b);
        spires_fault_system *fs = make_fs(r);
        run(r, 100, 5);
        for (int k = 0; k < 12; k++) spires_fault_neuron(r, fs, failed[k]);
        spires_read_weights(r, W0);
        spires_scale_recurrent_weights(r, C);
        spires_read_weights(r, W1);
        int nonzero_dead = 0; bad = 0;
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++) {
                double w = W1[i * N + j];
                if ((is_failed(i) || is_failed(j)) && w != 0.0) nonzero_dead++;
                double e = C * W0[i * N + j];
                if (memcmp(&w, &e, sizeof e)) bad++;
            }
        CHECK(nonzero_dead == 0, "A5b %s: %d nonzero entries in failed rows/columns", bn, nonzero_dead);
        CHECK(bad == 0, "A5b %s: %d entries differ from c*w", bn, bad);

        /* A5c */
        double V0[N], V1[N];
        spires_read_reservoir_state(r, V0);
        CHECK(spires_restore_reservoir(r, fs) == SPIRES_ERR_INVALID_ARG, "A5c %s restore_reservoir not refused", bn);
        CHECK(spires_restore_neuron(r, fs, failed[0]) == SPIRES_ERR_INVALID_ARG, "A5c %s restore_neuron not refused", bn);
        spires_read_weights(r, W2);
        spires_read_reservoir_state(r, V1);
        CHECK(memcmp(W1, W2, WSZ) == 0, "A5c %s W changed by refused restore", bn);
        CHECK(memcmp(V0, V1, sizeof V0) == 0, "A5c %s V changed by refused restore", bn);
        /* fault state unchanged: faulting an already-failed neuron is still refused */
        CHECK(spires_fault_neuron(r, fs, failed[0]) == SPIRES_ERR_INVALID_ARG, "A5c %s neuron %d no longer failed", bn, failed[0]);
        spires_destroy_fault_system(fs);
        spires_reservoir_destroy(r);
    }

    /* A5d */
    {
        spires_reservoir *r = make(SPIRES_SYNAPSE_SPARSE);
        spires_fault_system *fs = make_fs(r);
        spires_scale_recurrent_weights(r, C);
        CHECK(spires_restore_reservoir(r, fs) == SPIRES_ERR_INVALID_ARG, "A5d restore not refused without faults");
        spires_destroy_fault_system(fs);
        spires_reservoir_destroy(r);
    }

    /* A5e */
    {
        spires_reservoir *r = make(SPIRES_SYNAPSE_SPARSE);
        spires_fault_system *fs = make_fs(r);
        spires_scale_recurrent_weights(r, C);
        double u[NIN] = {0.2, 0.5, 0.8};
        CHECK(spires_step(r, u) == SPIRES_OK, "A5e step after scaling");
        CHECK(spires_fault_neuron(r, fs, 7) == SPIRES_OK, "A5e fault after scaling");
        spires_read_weights(r, W1);
        int nz = 0;
        for (int j = 0; j < N; j++) if (W1[7 * N + j] != 0.0 || W1[j * N + 7] != 0.0) nz++;
        CHECK(nz == 0, "A5e new fault's row/column not zero (%d)", nz);
        CHECK(spires_reservoir_reset(r) == SPIRES_OK, "A5e reset after scaling");
        CHECK(spires_step(r, u) == SPIRES_OK, "A5e step after reset");
        spires_destroy_fault_system(fs);
        spires_reservoir_destroy(r);
    }

    /* A5f */
    {
        spires_reservoir *r = make(SPIRES_SYNAPSE_SPARSE);
        spires_fault_system *fs = make_fs(r);
        spires_read_weights(r, W0);
        const double badc[4] = {0.0, -1.0, NAN, INFINITY};
        for (int k = 0; k < 4; k++)
            CHECK(spires_scale_recurrent_weights(r, badc[k]) == SPIRES_ERR_INVALID_ARG, "A5f c=%g not refused", badc[k]);
        CHECK(spires_scale_recurrent_weights(NULL, C) == SPIRES_ERR_INVALID_ARG, "A5f NULL handle");
        spires_read_weights(r, W1);
        CHECK(memcmp(W0, W1, WSZ) == 0, "A5f W changed by a refused scale");
        spires_fault_neuron(r, fs, 3);
        CHECK(spires_restore_reservoir(r, fs) == SPIRES_OK, "A5f restore refused although no scale succeeded");
        spires_read_weights(r, W1);
        CHECK(memcmp(W0, W1, WSZ) == 0, "A5f restore did not return the pristine W");
        spires_destroy_fault_system(fs);
        spires_reservoir_destroy(r);
    }

    /* A5g */
    {
        spires_reservoir *r = make_full(SPIRES_NEURON_FLIF_GL, SPIRES_SYNAPSE_SPARSE,
                                        SPIRES_EI_PER_NEURON, SPIRES_PLASTICITY_STDP, 11);
        spires_read_weights(r, W0);
        CHECK(spires_scale_recurrent_weights(r, C) == SPIRES_ERR_INVALID_ARG, "A5g plasticity not refused");
        spires_read_weights(r, W1);
        CHECK(memcmp(W0, W1, WSZ) == 0, "A5g W changed");
        spires_reservoir_destroy(r);
    }

    /* A5h */
    {
        spires_reservoir *r = make_full(SPIRES_NEURON_FLIF_GL, SPIRES_SYNAPSE_SPARSE,
                                        SPIRES_EI_PER_NEURON, SPIRES_PLASTICITY_NONE, 11);
        spires_read_weights(r, W0);
        spires_scale_recurrent_weights(r, 2.0);
        spires_read_weights(r, W1);
        int flips = 0, bad = 0;
        for (int k = 0; k < N * N; k++) {
            if ((W0[k] > 0) != (W1[k] > 0) || (W0[k] < 0) != (W1[k] < 0)) flips++;
            if (W1[k] != 2.0 * W0[k]) bad++;
        }
        CHECK(flips == 0, "A5h %d signs changed", flips);
        CHECK(bad == 0, "A5h %d entries differ from 2w", bad);
        spires_reservoir_destroy(r);
    }

    /* A5i */
    {
        static double Win0[N * NIN], Win1[N * NIN];
        spires_reservoir *r = make(SPIRES_SYNAPSE_SPARSE);
        spires_read_weights(r, W0);
        spires_read_input_weights(r, Win0, sizeof Win0);
        spires_fault_system *fs = make_fs(r);
        run(r, 200, 9);
        for (int k = 0; k < 12; k++) spires_fault_neuron(r, fs, failed[k]);
        spires_scale_recurrent_weights(r, C);
        run(r, 200, 10);
        spires_destroy_fault_system(fs);
        spires_reservoir_destroy(r);

        r = make(SPIRES_SYNAPSE_SPARSE);
        spires_read_weights(r, W1);
        spires_read_input_weights(r, Win1, sizeof Win1);
        CHECK(memcmp(W0, W1, WSZ) == 0, "A5i rebuilt W differs from the first build");
        CHECK(memcmp(Win0, Win1, sizeof Win0) == 0, "A5i rebuilt W_in differs from the first build");
        spires_reservoir_destroy(r);
    }

    /* A5j */
    {
        double g[N], o[N]; unsigned s = 3;
        for (int i = 0; i < N; i++) { g[i] = 0.1 + 0.2 * urand(&s); o[i] = 0.1 * (urand(&s) - 0.5); }
        spires_reservoir *a = make_full(SPIRES_NEURON_FLIF_GL_LINEAR, SPIRES_SYNAPSE_SPARSE,
                                        SPIRES_EI_PER_SYNAPSE, SPIRES_PLASTICITY_NONE, 11);
        spires_reservoir *b = make_full(SPIRES_NEURON_FLIF_GL_LINEAR, SPIRES_SYNAPSE_SPARSE,
                                        SPIRES_EI_PER_SYNAPSE, SPIRES_PLASTICITY_NONE, 11);
        spires_set_linear_output(a, g, o); spires_set_linear_output(b, g, o);
        spires_fault_system *fa = make_fs(a), *fb = make_fs(b);
        run(a, 150, 21); run(b, 150, 21);
        for (int k = 0; k < 12; k++) { spires_fault_neuron(a, fa, failed[k]); spires_fault_neuron(b, fb, failed[k]); }
        spires_scale_recurrent_weights(b, C);
        double zero[NIN] = {0}, Ia[N], Ib[N];   /* zero input: the logged input is the recurrent term */
        spires_step(a, zero); spires_step(b, zero);
        spires_read_input_currents(a, Ia, sizeof Ia);
        spires_read_input_currents(b, Ib, sizeof Ib);
        double maxrel = 0.0, maxI = 0.0;
        for (int i = 0; i < N; i++) if (!is_failed(i) && fabs(Ia[i]) > maxI) maxI = fabs(Ia[i]);
        for (int i = 0; i < N; i++) {
            if (is_failed(i)) continue;
            double d = fabs(Ib[i] - C * Ia[i]) / (C * maxI);
            if (d > maxrel) maxrel = d;
        }
        printf("A5j: max |I_scaled - c I| / (c max|I|) = %.2e\n", maxrel);
        CHECK(maxrel <= 1e-14, "A5j scaled recurrent input is not c times the unscaled (%.2e)", maxrel);
        spires_destroy_fault_system(fa); spires_destroy_fault_system(fb);
        spires_reservoir_destroy(a); spires_reservoir_destroy(b);
    }

    printf(failures ? "A5: %d FAILURE(S)\n" : "A5: all checks passed\n", failures);
    return failures != 0;
}
