/* Step 5 (linear_model_spires_architecture.md, D6): combinations that
 * FLIF_GL_LINEAR does not support are rejected, and nothing else changes.
 *
 *   S5a  FLIF_GL_LINEAR + STDP (otherwise valid) -> SPIRES_ERR_INVALID_ARG, no reservoir
 *   S5b  the same config with FLIF_GL -> SPIRES_OK (the type is the reason)
 *   S5c  FLIF_GL_LINEAR without plasticity -> SPIRES_OK, SIMPLE and PSC synapses
 *   S5d  spires_coarse_grain on FLIF_GL_LINEAR -> SPIRES_ERR_INVALID_ARG, no reservoir
 *   S5e  spires_coarse_grain on FLIF_GL -> SPIRES_OK (still works)
 *
 * The error messages printed to stderr are expected.
 *
 * Build and run from this folder:
 *   S=../../../../../spires-rl-1.0
 *   gcc -O2 -std=c11 -I$S/include t_step5_unsupported.c $S/lib/libspires.a \
 *       -fopenmp -lopenblas -llapacke -lm -o s5 && ./s5
 */
#include <stdio.h>
#include "spires.h"

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

/* FLIF_GL layout: V_th, V_reset, V_rest, tau_m, alpha, T_mem, bias, t_ref */
static double neuron_params[8] = {1.0, 0.0, 0.0, 10.0, 0.5, 65.0, 0.05, 0.0};
/* STDP: tau_plus, tau_minus, lambda, alpha, mu_plus, mu_minus, tau, eta, rho_0, w_max */
static double stdp_params[10] = {20.0, 20.0, 0.01, 1.05, 0.0, 1.0, 20.0, 0.01, 0.1, 1.0};
static double psc_params[1] = {5.0};

static spires_reservoir_config base(spires_neuron_type type)
{
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = 50; cfg.num_inputs = 2; cfg.num_outputs = 1;
    cfg.spectral_radius = 0.1; cfg.ei_ratio = 0.8; cfg.input_strength = 0.5;
    cfg.connectivity = 0.2; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = type;
    cfg.neuron_params = neuron_params; cfg.seed = 3;
    return cfg;
}

static spires_reservoir_config with_stdp(spires_neuron_type type)
{
    spires_reservoir_config cfg = base(type);
    cfg.ei_mode = SPIRES_EI_PER_NEURON;
    cfg.plasticity_type = SPIRES_PLASTICITY_STDP;
    cfg.plasticity_params = stdp_params;
    return cfg;
}

int main(void)
{
    spires_reservoir *r;
    spires_reservoir_config cfg;

    /* S5a */
    r = NULL;
    cfg = with_stdp(SPIRES_NEURON_FLIF_GL_LINEAR);
    CHECK(spires_reservoir_create(&cfg, &r) == SPIRES_ERR_INVALID_ARG, "S5a linear + STDP accepted");
    CHECK(r == NULL, "S5a a reservoir was returned");
    spires_reservoir_destroy(r);

    /* S5b */
    r = NULL;
    cfg = with_stdp(SPIRES_NEURON_FLIF_GL);
    CHECK(spires_reservoir_create(&cfg, &r) == SPIRES_OK && r, "S5b FLIF_GL + STDP rejected");
    spires_reservoir_destroy(r);

    /* S5c */
    r = NULL;
    cfg = base(SPIRES_NEURON_FLIF_GL_LINEAR);
    CHECK(spires_reservoir_create(&cfg, &r) == SPIRES_OK && r, "S5c linear + SIMPLE rejected");
    spires_reservoir_destroy(r);

    r = NULL;
    cfg = base(SPIRES_NEURON_FLIF_GL_LINEAR);
    cfg.synapse_type = SPIRES_SYNAPSE_PSC_HOMOGENEOUS;
    cfg.synapse_params = psc_params;
    CHECK(spires_reservoir_create(&cfg, &r) == SPIRES_OK && r, "S5c linear + PSC rejected");
    spires_reservoir_destroy(r);

    /* S5d */
    r = NULL;
    cfg = base(SPIRES_NEURON_FLIF_GL_LINEAR);
    spires_reservoir_create(&cfg, &r);
    {
        spires_reservoir *cg = NULL;
        CHECK(spires_coarse_grain(r, 0.0, &cg) == SPIRES_ERR_INVALID_ARG,
              "S5d coarse-graining a linear reservoir was accepted");
        CHECK(cg == NULL, "S5d a coarse-grained reservoir was returned");
        spires_reservoir_destroy(cg);
    }
    spires_reservoir_destroy(r);

    /* S5e */
    r = NULL;
    cfg = base(SPIRES_NEURON_FLIF_GL);
    spires_reservoir_create(&cfg, &r);
    {
        spires_reservoir *cg = NULL;
        CHECK(spires_coarse_grain(r, 0.0, &cg) == SPIRES_OK && cg,
              "S5e coarse-graining FLIF_GL failed");
        spires_reservoir_destroy(cg);
    }
    spires_reservoir_destroy(r);

    printf(failures ? "Step 5: %d failure(s)\n" : "Step 5: all checks passed\n", failures);
    return failures != 0;
}
