/* T5 (linear_model_spires_architecture.md §7): spires_set_linear_output and
 * spires_read_output_state.
 *
 *   T5a  after stepping, output state == gain*V + offset for every neuron (bitwise)
 *   T5b  a NULL gain or NULL offset keeps the current values
 *   T5c  gains survive spires_reservoir_reset; right after it, output == gain*V_rest + offset
 *   T5d  a reset reservoir replays bitwise like a fresh one given the same gains
 *   T5e  FLIF_GL: set_linear_output is SPIRES_ERR_INVALID_ARG; output state == spike state
 *   T5f  NULL handle / NULL buffer are SPIRES_ERR_INVALID_ARG
 *
 * A failed neuron transmitting 0 through this call is checked with T6, once
 * fault.c handles FLIF_GL_LINEAR (step 6).
 *
 * Build and run from this folder:
 *   S=../../../../../spires-rl-1.0
 *   gcc -O2 -std=c11 -I$S/include t5_linear_output.c $S/lib/libspires.a \
 *       -fopenmp -lopenblas -llapacke -lm -o t5 && ./t5
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"

#define N      60
#define NIN    3
#define STEPS  300

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static double urand(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFFFF) / (double)0x1000000; }

static spires_reservoir *make(spires_neuron_type type, double *params)
{
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = N; cfg.num_inputs = NIN; cfg.num_outputs = 1;
    cfg.spectral_radius = 0.1;   /* below 1/G_DC = 0.170, so the linear net is stable */
    cfg.ei_ratio = 0.8; cfg.input_strength = 0.5; cfg.connectivity = 0.2; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = type;
    cfg.neuron_params = params; cfg.seed = 7;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { printf("create failed\n"); exit(2); }
    return r;
}

static void drive(spires_reservoir *r, unsigned seed, int steps)
{
    double u[NIN];
    for (int n = 0; n < steps; n++) {
        for (int k = 0; k < NIN; k++) u[k] = urand(&seed) - 0.5;
        spires_step(r, u);
    }
}

/* returns 1 if output == gain*V + offset bitwise for every neuron */
static int output_matches(spires_reservoir *r, const double *g, const double *o)
{
    double V[N], y[N];
    spires_read_reservoir_state(r, V);
    spires_read_output_state(r, y);
    for (int i = 0; i < N; i++)
        if (y[i] != g[i] * V[i] + o[i]) return 0;
    return 1;
}

int main(void)
{
    /* FLIF_GL layout: V_th, V_reset, V_rest, tau_m, alpha, T_mem, bias, t_ref */
    double params[8] = {1.0, 0.0, 0.2, 10.0, 0.5, 65.0, 0.05, 0.0};
    double g[N], o[N], g2[N], o2[N], ones[N], zeros[N];
    unsigned s = 12345;
    for (int i = 0; i < N; i++) {
        g[i] = 0.2 + urand(&s); o[i] = urand(&s) - 0.5;
        g2[i] = 0.2 + urand(&s); o2[i] = urand(&s) - 0.5;
        ones[i] = 1.0; zeros[i] = 0.0;
    }

    /* defaults: gain 1, offset 0 */
    spires_reservoir *r = make(SPIRES_NEURON_FLIF_GL_LINEAR, params);
    drive(r, 1, 50);
    CHECK(output_matches(r, ones, zeros), "defaults are not gain 1, offset 0");

    /* T5a */
    CHECK(spires_set_linear_output(r, g, o) == SPIRES_OK, "T5a set returned an error");
    drive(r, 2, STEPS);
    CHECK(output_matches(r, g, o), "T5a output != gain*V + offset");

    /* T5b */
    spires_set_linear_output(r, g2, NULL);
    CHECK(output_matches(r, g2, o), "T5b NULL offset did not keep the offsets");
    spires_set_linear_output(r, NULL, o2);
    CHECK(output_matches(r, g2, o2), "T5b NULL gain did not keep the gains");
    spires_set_linear_output(r, NULL, NULL);
    CHECK(output_matches(r, g2, o2), "T5b NULL, NULL changed something");

    /* T5c */
    CHECK(spires_reservoir_reset(r) == SPIRES_OK, "T5c reset failed");
    {
        double V[N], y[N];
        spires_read_reservoir_state(r, V);
        spires_read_output_state(r, y);
        for (int i = 0; i < N; i++) {
            CHECK(V[i] == params[2], "T5c V[%d] = %g after reset, expected V_rest", i, V[i]);
            CHECK(y[i] == g2[i] * params[2] + o2[i], "T5c output[%d] after reset", i);
        }
    }
    drive(r, 3, STEPS);
    CHECK(output_matches(r, g2, o2), "T5c output != gain*V + offset after reset and steps");

    /* T5d: reset reservoir vs fresh one, same gains, same input */
    spires_reservoir_reset(r);
    spires_reservoir *f = make(SPIRES_NEURON_FLIF_GL_LINEAR, params);
    spires_set_linear_output(f, g2, o2);
    {
        double y1[N], y2[N], u[NIN];
        unsigned seed = 4;
        int same = 1;
        for (int n = 0; n < STEPS; n++) {
            for (int k = 0; k < NIN; k++) u[k] = urand(&seed) - 0.5;
            spires_step(r, u); spires_step(f, u);
            spires_read_output_state(r, y1); spires_read_output_state(f, y2);
            if (memcmp(y1, y2, sizeof y1)) same = 0;
        }
        CHECK(same, "T5d reset reservoir diverges from a fresh one");
    }
    spires_reservoir_destroy(f);

    /* T5f */
    double buf[N];
    CHECK(spires_read_output_state(NULL, buf) == SPIRES_ERR_INVALID_ARG, "T5f NULL handle (read)");
    CHECK(spires_read_output_state(r, NULL) == SPIRES_ERR_INVALID_ARG, "T5f NULL buffer (read)");
    CHECK(spires_set_linear_output(NULL, g, o) == SPIRES_ERR_INVALID_ARG, "T5f NULL handle (set)");
    spires_reservoir_destroy(r);

    /* T5e */
    spires_reservoir *sp = make(SPIRES_NEURON_FLIF_GL, params);
    CHECK(spires_set_linear_output(sp, g, o) == SPIRES_ERR_INVALID_ARG, "T5e set accepted FLIF_GL");
    {
        double y[N], z[N];
        unsigned seed = 5;
        double u[NIN];
        int same = 1, spikes = 0;
        for (int n = 0; n < STEPS; n++) {
            for (int k = 0; k < NIN; k++) u[k] = 4.0 * urand(&seed);
            spires_step(sp, u);
            spires_read_output_state(sp, y); spires_read_spike_state(sp, z);
            if (memcmp(y, z, sizeof y)) same = 0;
            for (int i = 0; i < N; i++) spikes += z[i] != 0.0;
        }
        CHECK(same, "T5e FLIF_GL output state != spike state");
        CHECK(spikes > 0, "T5e no spikes, so the comparison was vacuous");
    }
    spires_reservoir_destroy(sp);

    printf(failures ? "T5: %d failure(s)\n" : "T5: all checks passed\n", failures);
    return failures != 0;
}
