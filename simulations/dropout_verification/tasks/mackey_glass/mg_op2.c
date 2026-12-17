/* OP2 for Mackey-Glass (simulation_plan.md §5.6): the golden operating point
 * of one (config, seed).
 *
 * The golden run is exactly mg_run's training segment: the same series
 * (mg_task.h), a fresh reservoir from the same streams, reset, washout, then
 * the training window. Every step's input currents (A1) and spikes are
 * logged; op2_measure (harness/op2.h) gives rates, mean inputs, Vbar, gamma by
 * replay, g0 * G_DC and the mean-input identity.
 *
 * Accepts mg_run's config files unchanged (fault_fracs, lambda and
 * readout_input are read and ignored here).
 *
 * Usage: mg_op2 <config> <seed> <out.json> [tol]
 *   tol: relative agreement of the gamma step sizes (default 0.10, plan §5.6)
 * Memory: two (washout + train) x N double logs, about 100 MB at the defaults.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "mg_task.h"
#include "op2.h"

int main(int argc, char **argv)
{
    if (argc != 4 && argc != 5) {
        fprintf(stderr, "usage: %s config seed out.json [tol]\n", argv[0]);
        return 2;
    }
    const double t_start = hr_wall();
    const char *cfgpath = argv[1];
    const uint64_t seed = strtoull(argv[2], NULL, 10);
    const double tol = argc == 5 ? atof(argv[4]) : 0.10;

    hr_kv kv;
    hr_config c;
    mg_task tk;
    if (hr_kv_load(cfgpath, &kv) || hr_config_read(&kv, &c) || mg_task_read(&kv, &c, &tk)
        || hr_kv_check_unused(&kv, cfgpath))
        return 2;
    if (c.neuron != SPIRES_NEURON_FLIF_GL) { fprintf(stderr, "OP2 is for flif_gl reservoirs\n"); return 2; }

    const uint64_t s_w = hr_stream(seed, "weights"), s_t = hr_stream(seed, "task");
    if (mg_task_series(&tk, s_t)) return 1;

    hr_res h;
    if (hr_build(&c, s_w, &h)) return 1;
    const size_t N = c.N, steps = tk.wash + tk.Ttr;
    double *W = malloc(sizeof(double) * N * N), *Win = malloc(sizeof(double) * N);
    double *Ilog = malloc(sizeof(double) * steps * N), *S = malloc(sizeof(double) * steps * N);
    if (!W || !Win || !Ilog || !S) { fprintf(stderr, "alloc failed\n"); return 1; }
    spires_read_weights(h.r, W);
    spires_read_input_weights(h.r, Win, sizeof(double) * N);
    for (size_t j = 0; j < N; j++) Win[j] *= c.input_strength;   /* effective input weights */

    /* Golden run: mg_run's training segment, with A1 logging. */
    if (spires_reservoir_reset(h.r) != SPIRES_OK) return 1;
    for (size_t n = 0; n < steps; n++) {
        if (hr_step(&h, &tk.u_tr[n])
            || spires_read_input_currents(h.r, &Ilog[n * N], sizeof(double) * N) != SPIRES_OK
            || spires_read_spike_state(h.r, &S[n * N]) != SPIRES_OK) {
            fprintf(stderr, "golden run failed at step %zu\n", n);
            return 1;
        }
    }

    op2_result r;
    if (op2_measure(&c, W, Win, Ilog, S, tk.u_tr, steps, tk.wash, tol, &r)) { fprintf(stderr, "op2 failed\n"); return 1; }

    FILE *f = fopen(argv[3], "w");
    if (!f) { perror(argv[3]); return 1; }
    fprintf(f, "{\n  ");
    hr_json_meta(f);
    fprintf(f, ",\n  \"task\": \"mackey_glass\", \"kind\": \"op2\", \"config_file\": \"%s\", \"seed\": %llu,\n",
            cfgpath, (unsigned long long)seed);
    fprintf(f, "  \"streams\": {\"weights\": %llu, \"task\": %llu},\n",
            (unsigned long long)s_w, (unsigned long long)s_t);
    fprintf(f, "  ");
    hr_config_json(f, &c);
    fprintf(f, ",\n  \"reservoir_hash\": \"%016llx\",\n  ", (unsigned long long)h.hash);
    mg_task_json(f, &tk);
    fprintf(f, ",\n  ");
    op2_json(f, &r, 1);
    fprintf(f, ",\n  \"wall_s\": %.3f\n}\n", hr_wall() - t_start);
    fclose(f);

    printf("OP2 %s seed %llu: g0*G_DC %.4f, gamma ok %zu/%zu active,"
           " replay mismatches %ld, mean-input rel err %.1e\n", cfgpath, (unsigned long long)seed,
           r.g0 * r.G_DC, r.n_active - r.n_flag1 - r.n_flag2, r.n_active, r.replay_mismatch,
           r.mean_input_err);
    op2_free(&r);
    hr_destroy(&h);
    mg_task_free(&tk);
    free(W); free(Win); free(Ilog); free(S);
    return 0;
}
