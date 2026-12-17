/* H1a and H1b (simulation_plan.md, Phase 0): construction and stepping are
 * deterministic.
 *
 *   H1a  Two reservoirs from the same config and seed have bitwise-identical
 *        W, W_in and initial V; a different seed gives different W.
 *        FLIF_GL and FLIF_GL_LINEAR, sparse and dense, alpha in {0.1, 0.5, 1.0},
 *        N = 400, p = 0.1, L = 1024.
 *   H1b  The same config, seed and input twice give bitwise-identical spikes,
 *        V and A1 input currents at every step over 10^4 steps, with the
 *        protocol's operations: 20 faults at step 3000, a reset at step 6000.
 *        FLIF_GL and FLIF_GL_LINEAR at alpha = 0.5, sparse.
 *
 * In-process checks compare two builds/runs made with the current thread
 * count. The program also prints one FNV-1a hash per case; run_h1.sh runs it
 * at 1 and 4 threads and compares the hashes, which is the cross-thread check.
 *
 * Build and run from this folder:
 *   S=../../../../../spires-rl-1.0
 *   gcc -O2 -std=c11 -I$S/include t_h1_determinism.c $S/lib/libspires.a \
 *       -fopenmp -lopenblas -llapacke -lm -o t_h1 && ./t_h1
 * or ./run_h1.sh for both thread counts.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"

#define N     400
#define NIN   8
#define L     1024
#define STEPS 10000
#define WSZ   ((size_t)N * N * sizeof(double))

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = p;
    for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ull; }
    return h;
}
#define FNV0 1469598103934665603ull

static double urand(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFFFF) / (double)0x1000000; }

static double params[8];

static spires_reservoir *make(spires_neuron_type type, spires_synapse_backend backend,
                              double alpha, uint64_t seed)
{
    double p[8] = {1.0, 0.0, 0.0, 10.0, alpha, (double)(L + 1), 0.08, 0.0};
    memcpy(params, p, sizeof p);
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = N; cfg.num_inputs = NIN; cfg.num_outputs = 1;
    cfg.spectral_radius = (type == SPIRES_NEURON_FLIF_GL_LINEAR) ? 0.05 : 0.9;
    cfg.ei_ratio = 0.5; cfg.input_strength = 0.5;
    cfg.connectivity = 0.1; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = type;
    cfg.synapse_backend = backend;
    cfg.neuron_params = params; cfg.seed = seed;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { printf("create failed\n"); exit(2); }
    if (type == SPIRES_NEURON_FLIF_GL_LINEAR) {
        static double g[N], o[N];
        unsigned s = 17;
        for (int i = 0; i < N; i++) { g[i] = 0.05 + 0.25 * urand(&s); o[i] = 0.1 * (urand(&s) - 0.5); }
        spires_set_linear_output(r, g, o);
    }
    return r;
}

/* Hash of W, W_in and V right after construction; W copied out for comparison. */
static uint64_t build_hash(spires_reservoir *r, double *W)
{
    static double Win[N * NIN], V[N];
    spires_read_weights(r, W);
    spires_read_input_weights(r, Win, sizeof Win);
    spires_read_reservoir_state(r, V);
    uint64_t h = fnv(FNV0, W, WSZ);
    h = fnv(h, Win, sizeof Win);
    return fnv(h, V, sizeof V);
}

/* H1b: run the protocol and hash spikes, V and I at every step. */
static uint64_t run_hash(spires_neuron_type type)
{
    spires_reservoir *r = make(type, SPIRES_SYNAPSE_SPARSE, 0.5, 42);
    spires_fault_system *fs = NULL;
    spires_create_fault_system(r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs);
    double u[NIN], s[N], V[N], I[N];
    unsigned seed = 2026;
    uint64_t h = FNV0;
    for (int n = 1; n <= STEPS; n++) {
        if (n == 3001) for (int k = 0; k < 20; k++) spires_fault_neuron(r, fs, (size_t)(19 * k + 3));
        if (n == 6001) spires_reservoir_reset(r);
        for (int k = 0; k < NIN; k++) u[k] = urand(&seed);
        spires_step(r, u);
        spires_read_spike_state(r, s);
        spires_read_reservoir_state(r, V);
        spires_read_input_currents(r, I, sizeof I);
        h = fnv(h, s, sizeof s); h = fnv(h, V, sizeof V); h = fnv(h, I, sizeof I);
    }
    spires_destroy_fault_system(fs);
    spires_reservoir_destroy(r);
    return h;
}

int main(void)
{
    double *Wa = malloc(WSZ), *Wb = malloc(WSZ);
    const double alphas[3] = {0.1, 0.5, 1.0};
    const spires_neuron_type types[2] = {SPIRES_NEURON_FLIF_GL, SPIRES_NEURON_FLIF_GL_LINEAR};
    const char *tn[2] = {"FLIF_GL", "FLIF_GL_LINEAR"}, *bn[2] = {"sparse", "dense"};

    /* H1a */
    for (int t = 0; t < 2; t++)
        for (int b = 0; b < 2; b++)
            for (int a = 0; a < 3; a++) {
                spires_reservoir *r1 = make(types[t], (spires_synapse_backend)b, alphas[a], 1234);
                spires_reservoir *r2 = make(types[t], (spires_synapse_backend)b, alphas[a], 1234);
                spires_reservoir *r3 = make(types[t], (spires_synapse_backend)b, alphas[a], 1235);
                uint64_t h1 = build_hash(r1, Wa), h2 = build_hash(r2, Wb);
                CHECK(h1 == h2 && memcmp(Wa, Wb, WSZ) == 0,
                      "H1a %s %s a=%.1f: two builds differ", tn[t], bn[b], alphas[a]);
                build_hash(r3, Wb);
                CHECK(memcmp(Wa, Wb, WSZ) != 0, "H1a %s %s a=%.1f: seed change gives same W", tn[t], bn[b], alphas[a]);
                printf("HASH H1a %s %s a=%.1f %016llx\n", tn[t], bn[b], alphas[a], (unsigned long long)h1);
                spires_reservoir_destroy(r1); spires_reservoir_destroy(r2); spires_reservoir_destroy(r3);
            }

    /* H1b */
    for (int t = 0; t < 2; t++) {
        uint64_t h1 = run_hash(types[t]), h2 = run_hash(types[t]);
        CHECK(h1 == h2, "H1b %s: two runs differ", tn[t]);
        printf("HASH H1b %s %016llx\n", tn[t], (unsigned long long)h1);
    }

    free(Wa); free(Wb);
    printf(failures ? "H1 determinism: %d FAILURE(S)\n" : "H1 determinism: all in-process checks passed\n", failures);
    return failures != 0;
}
