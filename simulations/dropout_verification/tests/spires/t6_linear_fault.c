/* T6 (linear_model_spires_architecture.md §7): CLAMP_LOW on a FLIF_GL_LINEAR
 * reservoir agrees with the linear fault recursion of simulation_plan.md §5.8.
 *
 * A golden and a faulty reservoir (same config, seed, gains, offsets, input)
 * run in lockstep; neuron J fails in the faulty one after step N0.
 *
 *   T6a  steps 1..N0: V and output state bitwise identical
 *   T6b  after the fault: neuron J outputs 0 and reads state 0
 *   T6c  survivors: delta = V_faulty - V_golden equals the recursion
 *          delta_n = dt^a (A' delta_{n-1} - q_J phi_{n-1}) - sum_{k=1}^{L} c_k delta_{n-k}
 *        with A' = -I/tau_m + W' diag(gain) over the survivors, q_J = W[survivors, J],
 *        phi = y_J from the golden run; max error <= 1e-10 * max |delta|
 *   T6d  restore: W bitwise equal to before the fault; V_J equals its value at the fault
 *   T6e  FLIF_GL (spiking): fault and restore still succeed, W bitwise restored
 *
 * Build and run from this folder:
 *   S=../../../../../spires-rl-1.0
 *   gcc -O2 -std=c11 -I$S/include t6_linear_fault.c $S/lib/libspires.a \
 *       -fopenmp -lopenblas -llapacke -lm -o t6 && ./t6
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spires.h"

#define N      60
#define NIN    3
#define N0     200      /* steps before the fault (> L, so the history window is full) */
#define NPOST  2000     /* steps after the fault */
#define J      17       /* the failed neuron */
#define TOL    1e-10

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static double urand(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFFFF) / (double)0x1000000; }

/* FLIF_GL layout: V_th, V_reset, V_rest, tau_m, alpha, T_mem, bias, t_ref */
static double params[8] = {1.0, 0.0, 0.2, 10.0, 0.5, 65.0, 0.05, 0.0};

static spires_reservoir *make(spires_neuron_type type, double rho)
{
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = N; cfg.num_inputs = NIN; cfg.num_outputs = 1;
    cfg.spectral_radius = rho; cfg.ei_ratio = 0.8; cfg.input_strength = 0.5;
    cfg.connectivity = 0.2; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = type;
    cfg.neuron_params = params; cfg.seed = 11;
    spires_reservoir *r = NULL;
    if (spires_reservoir_create(&cfg, &r) != SPIRES_OK) { printf("create failed\n"); exit(2); }
    return r;
}

static spires_fault_system *make_fs(spires_reservoir *r)
{
    spires_fault_system *fs = NULL;
    if (spires_create_fault_system(r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &fs) != SPIRES_OK) {
        printf("fault system failed\n"); exit(2);
    }
    return fs;
}

int main(void)
{
    const double tau = params[3], alpha = params[4], dt = 1.0;
    const int mem_len = (int)(params[5] / dt);   /* as in SPIRES */
    const int L = mem_len - 1;                   /* history terms k = 1..L */

    /* GL coefficients, same recurrence and casts as compute_gl_coeffs in neuron.c */
    double c[mem_len];
    c[0] = 1.0;
    for (int k = 1; k < mem_len; k++) c[k] = c[k - 1] * (1.0 - (alpha + 1.0) / (float)k);

    double gain[N], offset[N];
    unsigned s = 999;
    for (int i = 0; i < N; i++) { gain[i] = 0.2 + urand(&s); offset[i] = urand(&s) - 0.5; }

    spires_reservoir *g = make(SPIRES_NEURON_FLIF_GL_LINEAR, 0.1);
    spires_reservoir *f = make(SPIRES_NEURON_FLIF_GL_LINEAR, 0.1);
    spires_set_linear_output(g, gain, offset);
    spires_set_linear_output(f, gain, offset);
    spires_fault_system *fs = make_fs(f);

    static double W[N * N], W_after[N * N];
    spires_read_weights(f, W);

    double Vg[N], Vf[N], yg[N], yf[N], u[NIN];
    unsigned seed = 2024;

    /* T6a */
    int same = 1;
    for (int n = 1; n <= N0; n++) {
        for (int k = 0; k < NIN; k++) u[k] = urand(&seed) - 0.5;
        spires_step(g, u); spires_step(f, u);
        spires_read_reservoir_state(g, Vg); spires_read_reservoir_state(f, Vf);
        spires_read_output_state(g, yg); spires_read_output_state(f, yf);
        if (memcmp(Vg, Vf, sizeof Vg) || memcmp(yg, yf, sizeof yg)) same = 0;
    }
    CHECK(same, "T6a golden and faulty differ before the fault");
    const double VJ_at_fault = Vf[J];

    CHECK(spires_fault_neuron(f, fs, J) == SPIRES_OK, "fault on a linear reservoir failed");

    /* history of delta (survivors) and phi = golden y_J; index = step number */
    const int T = N0 + NPOST + 1;
    double *delta = calloc((size_t)T * N, sizeof(double));   /* delta[n*N + i], zero for n <= N0 */
    double *phi = calloc((size_t)T, sizeof(double));
    phi[N0] = yg[J];

    double max_err = 0.0, max_delta = 0.0;
    int out_zero = 1;
    for (int n = N0 + 1; n <= N0 + NPOST; n++) {
        for (int k = 0; k < NIN; k++) u[k] = urand(&seed) - 0.5;
        spires_step(g, u); spires_step(f, u);
        spires_read_reservoir_state(g, Vg); spires_read_reservoir_state(f, Vf);
        spires_read_output_state(g, yg); spires_read_output_state(f, yf);
        phi[n] = yg[J];
        if (yf[J] != 0.0 || Vf[J] != 0.0) out_zero = 0;   /* T6b */

        /* T6c: reference recursion for each survivor */
        const double *dp = delta + (size_t)(n - 1) * N;
        for (int i = 0; i < N; i++) {
            if (i == J) continue;
            double Ad = -dp[i] / tau;
            for (int k = 0; k < N; k++)
                if (k != J) Ad += W[i * N + k] * gain[k] * dp[k];
            double rhs = Ad - W[i * N + J] * phi[n - 1];
            double hist = 0.0;
            for (int k = 1; k <= L && n - k > N0; k++)
                hist += c[k] * delta[(size_t)(n - k) * N + i];
            double pred = pow(dt, alpha) * rhs - hist;
            double meas = Vf[i] - Vg[i];
            delta[(size_t)n * N + i] = pred;
            if (fabs(meas - pred) > max_err) max_err = fabs(meas - pred);
            if (fabs(meas) > max_delta) max_delta = fabs(meas);
        }
    }
    CHECK(out_zero, "T6b failed neuron output or state is not 0");
    CHECK(max_delta > 1e-6, "T6c delta is ~0 (%g): the fault had no visible effect", max_delta);
    CHECK(max_err <= TOL * max_delta, "T6c recursion mismatch: max error %.3e, max |delta| %.3e",
          max_err, max_delta);
    printf("T6c: max |delta| = %.4e, max error = %.3e (relative %.2e)\n",
           max_delta, max_err, max_err / max_delta);

    /* T6d */
    CHECK(spires_restore_neuron(f, fs, J) == SPIRES_OK, "T6d restore failed");
    spires_read_weights(f, W_after);
    CHECK(memcmp(W, W_after, sizeof W) == 0, "T6d W not restored bitwise");
    spires_read_reservoir_state(f, Vf);
    CHECK(Vf[J] == VJ_at_fault, "T6d V_J = %g after restore, expected %g", Vf[J], VJ_at_fault);
    /* a zero vector, not NULL: spires_step(r, NULL) crashes in cblas_dgemv,
       although spires.h documents NULL as zero input (pre-existing bug) */
    for (int k = 0; k < NIN; k++) u[k] = 0.0;
    spires_step(f, u);
    spires_read_output_state(f, yf);
    spires_read_reservoir_state(f, Vf);
    CHECK(yf[J] == gain[J] * Vf[J] + offset[J], "T6d restored neuron does not transmit gain*V + offset");

    free(delta); free(phi);
    spires_destroy_fault_system(fs);
    spires_reservoir_destroy(g); spires_reservoir_destroy(f);

    /* T6e */
    spires_reservoir *sp = make(SPIRES_NEURON_FLIF_GL, 0.9);
    spires_fault_system *sfs = make_fs(sp);
    spires_read_weights(sp, W);
    for (int n = 0; n < 50; n++) { for (int k = 0; k < NIN; k++) u[k] = 4.0 * urand(&seed); spires_step(sp, u); }
    CHECK(spires_fault_neuron(sp, sfs, J) == SPIRES_OK, "T6e FLIF_GL fault failed");
    for (int n = 0; n < 50; n++) { for (int k = 0; k < NIN; k++) u[k] = 4.0 * urand(&seed); spires_step(sp, u); }
    CHECK(spires_restore_neuron(sp, sfs, J) == SPIRES_OK, "T6e FLIF_GL restore failed");
    spires_read_weights(sp, W_after);
    CHECK(memcmp(W, W_after, sizeof W) == 0, "T6e FLIF_GL W not restored bitwise");
    spires_destroy_fault_system(sfs);
    spires_reservoir_destroy(sp);

    printf(failures ? "T6: %d failure(s)\n" : "T6: all checks passed\n", failures);
    return failures != 0;
}
