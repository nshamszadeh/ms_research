/* A1 (spires_additions_A1_A2_A5.md): spires_read_input_currents returns the
 * total synaptic input each neuron consumed on the last step.
 *
 *   A1a  FLIF_GL, alpha = 0.5: the logged input equals an independent
 *        computation input_strength * (W_in u) + W s_prev from
 *        spires_read_weights, spires_read_input_weights and the previous
 *        step's spikes; max |diff| <= 1e-12 * max |I| over 2000 steps
 *   A1b  the same at alpha = 1.0 and for FLIF_GL_LINEAR (previous outputs from
 *        spires_read_output_state)
 *   A1c  all NaN after creation and after spires_reservoir_reset; all finite
 *        after one step
 *   A1d  7 failed neurons read NaN; survivors finite and equal to the
 *        independent computation
 *   A1e  NULL handle, NULL buffer, wrong buffer_size -> SPIRES_ERR_INVALID_ARG,
 *        buffer untouched
 *   H3   replay identity: a standalone neuron (init_neuron/update_neuron, same
 *        parameters) fed the logged input reproduces every spike and V
 *        bitwise, 10^4 steps, alpha in {0.5, 1.0}
 *
 * Uses the internal neuron.h for the replay, so it needs -I$S/src.
 * Build and run from this folder:
 *   S=../../../../../spires-rl-1.0
 *   gcc -O2 -std=c11 -I$S/include -I$S/src t_a1_input_log.c $S/lib/libspires.a \
 *       -fopenmp -lopenblas -llapacke -lm -o t_a1 && ./t_a1
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"
#include "neuron.h"   /* internal: init_neuron, update_neuron (H3) */

#define N      60
#define NIN    3
#define VSZ    (N * sizeof(double))

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static double urand(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFFFF) / (double)0x1000000; }

/* FLIF_GL layout: V_th, V_reset, V_rest, tau_m, alpha, T_mem, bias, t_ref */
static double params[8] = {1.0, 0.0, 0.0, 10.0, 0.5, 65.0, 0.08, 0.0};
static const double IS = 0.5;

static spires_reservoir *make(spires_neuron_type type, double alpha, double rho)
{
    params[4] = alpha;
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = N; cfg.num_inputs = NIN; cfg.num_outputs = 1;
    cfg.spectral_radius = rho; cfg.ei_ratio = 0.6; cfg.input_strength = IS;
    cfg.connectivity = 0.2; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = type;
    cfg.neuron_params = params; cfg.seed = 11;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { printf("create failed\n"); exit(2); }
    return r;
}

static int all_nan(const double *x) { for (int i = 0; i < N; i++) if (!isnan(x[i])) return 0; return 1; }
static int all_finite(const double *x) { for (int i = 0; i < N; i++) if (!isfinite(x[i])) return 0; return 1; }

/* Independent input: input_strength * (W_in u), then + W y_prev, as two sums
 * (SPIRES groups it the same way; only the order inside each sum differs). */
static void expected_input(const double *W, const double *Win, const double *u,
                           const double *yprev, double *I)
{
    for (int i = 0; i < N; i++) {
        double ext = 0.0, rec = 0.0;
        for (int k = 0; k < NIN; k++) ext += Win[i * NIN + k] * u[k];
        for (int j = 0; j < N; j++) rec += W[i * N + j] * yprev[j];
        I[i] = IS * ext + rec;
    }
}

/* A1a, A1b, A1d: compare the log with expected_input over nsteps; the faulted
 * run fails 7 neurons after step 100. Returns the max relative error. */
static double run_compare(spires_neuron_type type, double alpha, double rho, int fault, const char *tag)
{
    spires_reservoir *r = make(type, alpha, rho);
    if (type == SPIRES_NEURON_FLIF_GL_LINEAR) {
        double g[N], o[N]; unsigned s = 7;
        for (int i = 0; i < N; i++) { g[i] = 0.1 + 0.2 * urand(&s); o[i] = 0.1 * (urand(&s) - 0.5); }
        spires_set_linear_output(r, g, o);
    }
    spires_fault_system *fs = NULL;
    if (fault) spires_create_fault_system(r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs);

    static double W[N * N], Win[N * NIN];
    spires_read_input_weights(r, Win, sizeof Win);

    double yprev[N] = {0}, I[N], Iexp[N], u[NIN];
    unsigned seed = 2024;
    double maxerr = 0.0, maxI = 0.0;
    long spikes = 0;
    int nan_ok = 1, finite_ok = 1;
    const int failed[7] = {3, 9, 17, 22, 40, 41, 58};
    /* A linear neuron transmits gain*V + offset = offset before its first
       step, so the first recurrent input is W*offset, not 0. */
    if (type == SPIRES_NEURON_FLIF_GL_LINEAR) spires_read_output_state(r, yprev);

    for (int n = 1; n <= 2000; n++) {
        if (fault && n == 101)
            for (int k = 0; k < 7; k++) spires_fault_neuron(r, fs, failed[k]);
        spires_read_weights(r, W);   /* after faults: failed rows/columns are 0 */
        for (int k = 0; k < NIN; k++) u[k] = urand(&seed);
        spires_step(r, u);
        spires_read_input_currents(r, I, VSZ);
        expected_input(W, Win, u, yprev, Iexp);
        for (int i = 0; i < N; i++) {
            int dead = fault && n > 100 && (i == 3 || i == 9 || i == 17 || i == 22 || i == 40 || i == 41 || i == 58);
            if (dead) { if (!isnan(I[i])) nan_ok = 0; continue; }
            if (!isfinite(I[i])) { finite_ok = 0; continue; }
            double d = fabs(I[i] - Iexp[i]);
            if (d > maxerr) maxerr = d;
            if (fabs(Iexp[i]) > maxI) maxI = fabs(Iexp[i]);
        }
        if (type == SPIRES_NEURON_FLIF_GL_LINEAR) spires_read_output_state(r, yprev);
        else spires_read_spike_state(r, yprev);
        for (int i = 0; i < N; i++) spikes += (yprev[i] != 0.0);
    }
    double rel = maxerr / maxI;
    printf("%s: max |diff| / max |I| = %.2e (max |I| = %.3f, nonzero outputs per step %.1f)\n",
           tag, rel, maxI, spikes / 2000.0);
    CHECK(rel <= 1e-12, "%s logged input differs from independent computation (%.2e)", tag, rel);
    CHECK(finite_ok, "%s a surviving neuron logged a non-finite input", tag);
    if (fault) CHECK(nan_ok, "%s a failed neuron logged a non-NaN input", tag);
    if (fs) spires_destroy_fault_system(fs);
    spires_reservoir_destroy(r);
    return rel;
}

/* H3: replay every neuron alone on its logged input. */
static void replay(double alpha)
{
    spires_reservoir *r = make(SPIRES_NEURON_FLIF_GL, alpha, 0.9);
    double p[8]; memcpy(p, params, sizeof p);   /* make() set p[4] = alpha */
    void *shared = NULL;
    void *copy[N];
    for (int i = 0; i < N; i++) copy[i] = init_neuron(FLIF_GL, p, 1.0, &shared);

    double I[N], V[N], s[N], u[NIN];
    unsigned seed = 77;
    long mism = 0, spikes = 0;
    for (int n = 1; n <= 10000; n++) {
        for (int k = 0; k < NIN; k++) u[k] = urand(&seed);
        spires_step(r, u);
        spires_read_input_currents(r, I, VSZ);
        spires_read_reservoir_state(r, V);
        spires_read_spike_state(r, s);
        for (int i = 0; i < N; i++) {
            update_neuron(copy[i], FLIF_GL, I[i], 1.0);
            double Vc = get_neuron_state(copy[i], FLIF_GL), sc = get_neuron_spike(copy[i], FLIF_GL);
            if (memcmp(&Vc, &V[i], sizeof Vc) || sc != s[i]) mism++;
            spikes += (s[i] != 0.0);
        }
    }
    printf("H3 alpha=%.1f: %ld mismatches over %d neuron-steps (spike rate %.3f)\n",
           alpha, mism, N * 10000, spikes / (double)(N * 10000));
    CHECK(mism == 0, "H3 alpha=%.1f replay mismatches: %ld", alpha, mism);
    for (int i = 0; i < N; i++) free_neuron(copy[i], FLIF_GL);
    free(shared);
    spires_reservoir_destroy(r);
}

int main(void)
{
    run_compare(SPIRES_NEURON_FLIF_GL, 0.5, 0.9, 0, "A1a FLIF_GL a=0.5");
    run_compare(SPIRES_NEURON_FLIF_GL, 1.0, 0.9, 0, "A1b FLIF_GL a=1.0");
    run_compare(SPIRES_NEURON_FLIF_GL_LINEAR, 0.5, 0.1, 0, "A1b FLIF_GL_LINEAR a=0.5");
    run_compare(SPIRES_NEURON_FLIF_GL, 0.5, 0.9, 1, "A1d FLIF_GL a=0.5, 7 faults");

    /* A1c */
    {
        spires_reservoir *r = make(SPIRES_NEURON_FLIF_GL, 0.5, 0.9);
        double I[N], u[NIN] = {0.3, 0.6, 0.9};
        CHECK(spires_read_input_currents(r, I, VSZ) == SPIRES_OK && all_nan(I), "A1c not all NaN after creation");
        spires_step(r, u);
        spires_read_input_currents(r, I, VSZ);
        CHECK(all_finite(I), "A1c not all finite after one step");
        spires_reservoir_reset(r);
        spires_read_input_currents(r, I, VSZ);
        CHECK(all_nan(I), "A1c not all NaN after reset");
        spires_step(r, u);
        spires_read_input_currents(r, I, VSZ);
        CHECK(all_finite(I), "A1c not all finite after a step following reset");

        /* A1e */
        double B[N + 1];
        for (int i = 0; i <= N; i++) B[i] = -7.0;
        CHECK(spires_read_input_currents(NULL, B, VSZ) == SPIRES_ERR_INVALID_ARG, "A1e NULL handle");
        CHECK(spires_read_input_currents(r, NULL, VSZ) == SPIRES_ERR_INVALID_ARG, "A1e NULL buffer");
        CHECK(spires_read_input_currents(r, B, VSZ - sizeof(double)) == SPIRES_ERR_INVALID_ARG, "A1e short size");
        CHECK(spires_read_input_currents(r, B, VSZ + sizeof(double)) == SPIRES_ERR_INVALID_ARG, "A1e long size");
        CHECK(spires_read_input_currents(r, B, 0) == SPIRES_ERR_INVALID_ARG, "A1e zero size");
        int touched = 0;
        for (int i = 0; i <= N; i++) if (B[i] != -7.0) touched = 1;
        CHECK(!touched, "A1e buffer written on error");
        spires_reservoir_destroy(r);
    }

    replay(0.5);
    replay(1.0);

    printf(failures ? "A1: %d FAILURE(S)\n" : "A1: all checks passed\n", failures);
    return failures != 0;
}
