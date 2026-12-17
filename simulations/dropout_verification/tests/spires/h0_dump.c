/* H0 (simulation_plan.md, Phase 0): the SPIRES additions are opt-in. This
 * program uses only API calls that exist in the baseline commit, so it builds
 * against both the baseline and the current SPIRES; run_h0.sh compares the
 * two outputs byte for byte.
 *
 * For FLIF_GL at alpha = 0.3 and 1.0 (N = 80, p = 0.2, 3 inputs, seed 21) it
 * writes: W after construction; V and spikes after each of 1000 steps, with
 * 5 neurons faulted (CLAMP_LOW) at step 400 and the reservoir restored at
 * step 700; W at the end.
 *
 * Usage: h0_dump <outfile>   (run single-threaded; see run_h0.sh)
 */
#include <stdio.h>
#include <stdlib.h>
#include "spires.h"

#define N   80
#define NIN 3

static double urand(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFFFF) / (double)0x1000000; }

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: %s <outfile>\n", argv[0]); return 2; }
    FILE *f = fopen(argv[1], "wb");
    if (!f) { perror(argv[1]); return 2; }
    const double alphas[2] = {0.3, 1.0};
    static double W[N * N];
    double V[N], s[N], u[NIN];

    for (int a = 0; a < 2; a++) {
        double p[8] = {1.0, 0.0, 0.0, 10.0, alphas[a], 65.0, 0.08, 0.0};
        spires_reservoir_config c = {0};
        c.num_neurons = N; c.num_inputs = NIN; c.num_outputs = 1;
        c.spectral_radius = 0.9; c.ei_ratio = 0.6; c.input_strength = 0.5;
        c.connectivity = 0.2; c.dt = 1.0; c.connectivity_type = SPIRES_CONN_RANDOM;
        c.neuron_type = SPIRES_NEURON_FLIF_GL; c.neuron_params = p; c.seed = 21;
        spires_reservoir *r = NULL;
        spires_fault_system *fs = NULL;
        if (spires_reservoir_create(&c, &r) != SPIRES_OK ||
            spires_create_fault_system(r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs) != SPIRES_OK) {
            fprintf(stderr, "setup failed\n");
            return 2;
        }
        spires_read_weights(r, W);
        fwrite(W, sizeof W, 1, f);
        unsigned seed = 5;
        for (int n = 0; n < 1000; n++) {
            if (n == 400) for (int j = 0; j < 5; j++) spires_fault_neuron(r, fs, (size_t)(7 * j + 2));
            if (n == 700) spires_restore_reservoir(r, fs);
            for (int k = 0; k < NIN; k++) u[k] = urand(&seed);
            spires_step(r, u);
            spires_read_reservoir_state(r, V);
            spires_read_spike_state(r, s);
            fwrite(V, sizeof V, 1, f);
            fwrite(s, sizeof s, 1, f);
        }
        spires_read_weights(r, W);
        fwrite(W, sizeof W, 1, f);
        spires_destroy_fault_system(fs);
        spires_reservoir_destroy(r);
    }
    fclose(f);
    return 0;
}
