/* WO1: washout convergence for Mackey-Glass (simulation_plan.md §5.2, Stage 2
 * step 5 and Stage 4; DEBT.md TD5).
 *
 * Two copies of one (config, seed), both fresh reservoirs built from the same
 * weight stream (pitfall 11; nothing is restored):
 *   A  reset, then the common segment: mg_run's training run input, i.e. the
 *      washout followed by the training window (wash + train steps), exactly
 *      as every run starts (V = 0).
 *   B  reset, then a prefix of `prefix` steps of a different Mackey-Glass
 *      segment, then the same common segment, without a reset in between. B
 *      therefore enters the common segment from an input-driven state.
 * The prefix series has its own constant pre-history, drawn as the first
 * value of the stream hr_stream(seed, "wo1_prefix"), uniform on
 * [mg_x_lo, mg_x_hi) like the task's, with the task's integration step and
 * discard. That stream is separate from the task stream ("task"), which gives
 * the common segment.
 *
 * Readout: fitted on A's training window with the config's fixed lambda,
 * exactly as mg_run does with a fixed lambda (same states, same hr_ridge), and
 * applied to both copies at every step of the common segment. The JSON
 * records its bias and weight norm, which must equal mg_run's for the same
 * (config, seed) (op1 tests).
 *
 * Measures, per window of `window` steps of the common segment (the last,
 * partial window is dropped and its length reported):
 *   rate  mean_j |r_j^A - r_j^B| / mean_j (r_j^A + r_j^B)/2
 *   V     mean_j |Vbar_j^A - Vbar_j^B| / mean_j |(Vbar_j^A + Vbar_j^B)/2|,
 *         Vbar the window mean of the post-reset V (the readout state, D11)
 *   y     RMS_n (y^A_n - y^B_n) / sigma_y, sigma_y the std (1/T) of the
 *         target over the training window
 * A measure whose denominator is 0 is written as null (0/0) or 1e300.
 * T_conv and the plateau are computed from these by analysis/op1_lib.py
 * (tolerance, plateau length and the window are options there and here).
 *
 * Usage: mg_wo1 <config> <seed> <out.json> [window [prefix]]
 *   window  default 512 (proposed, plan D4)
 *   prefix  default the config's washout (5120 at L = 1024); 0 makes B an
 *           exact copy of A (known-answer test: every measure 0)
 * The config must set a fixed lambda (Stage 2, step 2). fault_fracs and
 * readout_input are read and ignored (no faults; states only).
 * Memory: two (wash + train) x N double logs, about 160 MB at the defaults.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "mg.h"
#include "mg_task.h"

/* Reset, optionally feed `npre` prefix inputs, then the `n` common inputs,
 * logging post-reset V (n x N) and spikes (n x N) for the common steps. */
static int drive(hr_res *h, const double *pre, size_t npre, const double *u, size_t n,
                 double *V, double *S)
{
    if (spires_reservoir_reset(h->r) != SPIRES_OK) return -1;
    for (size_t k = 0; k < npre; k++)
        if (hr_step(h, &pre[k])) return -1;
    for (size_t k = 0; k < n; k++) {
        if (hr_step(h, &u[k])
            || spires_read_reservoir_state(h->r, &V[k * h->N]) != SPIRES_OK
            || spires_read_spike_state(h->r, &S[k * h->N]) != SPIRES_OK)
            return -1;
    }
    return 0;
}

static void jnum(FILE *f, double x)
{
    if (isnan(x)) fprintf(f, "null");
    else fprintf(f, "%.10g", x);
}

int main(int argc, char **argv)
{
    if (argc < 4 || argc > 6) {
        fprintf(stderr, "usage: %s config seed out.json [window [prefix]]\n", argv[0]);
        return 2;
    }
    const double t_start = hr_wall();
    const char *cfgpath = argv[1];
    const uint64_t seed = strtoull(argv[2], NULL, 10);

    hr_kv kv;
    hr_config c;
    mg_task tk;
    if (hr_kv_load(cfgpath, &kv) || hr_config_read(&kv, &c) || mg_task_read(&kv, &c, &tk)
        || hr_kv_check_unused(&kv, cfgpath))
        return 2;
    if (tk.lam_auto) { fprintf(stderr, "WO1 needs a fixed lambda in the config\n"); return 2; }
    if (tk.with_u) { fprintf(stderr, "WO1 uses the states-only readout (readout_input = 0)\n"); return 2; }
    const size_t win = argc >= 5 ? (size_t)strtoull(argv[4], NULL, 10) : 512;
    const size_t npre = argc >= 6 ? (size_t)strtoull(argv[5], NULL, 10) : tk.wash;
    const size_t ncom = tk.wash + tk.Ttr, N = c.N;
    if (win < 1 || win > ncom) { fprintf(stderr, "window must be in 1..%zu\n", ncom); return 2; }

    const uint64_t s_w = hr_stream(seed, "weights"), s_t = hr_stream(seed, "task"),
                   s_p = hr_stream(seed, "wo1_prefix");
    if (mg_task_series(&tk, s_t)) return 1;

    /* B's prefix: another Mackey-Glass segment from its own pre-history. */
    hr_rng pg = {s_p};
    const double xh_pre = tk.x_lo + (tk.x_hi - tk.x_lo) * hr_unif(&pg);
    double *xp = malloc(sizeof(double) * (npre ? npre : 1)), *up = malloc(sizeof(double) * (npre ? npre : 1));
    const mg_params mp = MG_STANDARD;
    if (!xp || !up || (npre && mg_generate(&mp, xh_pre, tk.mg_h, tk.discard, npre, xp))) {
        fprintf(stderr, "prefix series failed\n");
        return 1;
    }
    for (size_t k = 0; k < npre; k++) up[k] = tk.enc_tanh ? tanh(xp[k] - 1.0) : xp[k];

    double *VA = malloc(sizeof(double) * ncom * N), *VB = malloc(sizeof(double) * ncom * N);
    double *SA = malloc(sizeof(double) * ncom * N), *SB = malloc(sizeof(double) * ncom * N);
    if (!VA || !VB || !SA || !SB) { fprintf(stderr, "alloc failed\n"); return 1; }

    hr_res ha, hb;
    if (hr_build(&c, s_w, &ha)) return 1;
    if (drive(&ha, NULL, 0, tk.u_tr, ncom, VA, SA)) { fprintf(stderr, "copy A failed\n"); return 1; }
    const uint64_t hashA = ha.hash;
    hr_destroy(&ha);
    if (hr_build(&c, s_w, &hb)) return 1;
    if (drive(&hb, up, npre, tk.u_tr, ncom, VB, SB)) { fprintf(stderr, "copy B failed\n"); return 1; }
    const uint64_t hashB = hb.hash;
    hr_destroy(&hb);

    /* Readout from A's training window: rows wash .. wash + Ttr - 1 are the
     * states mg_run_segment records (same steps, same reads). */
    double *W = malloc(sizeof(double) * N), b;
    if (!W || hr_ridge(&VA[tk.wash * N], tk.Ttr, N, tk.y_tr, 1, tk.lam_fixed, W, &b)) {
        fprintf(stderr, "ridge failed\n");
        return 1;
    }
    double wnorm = 0.0;
    for (size_t j = 0; j < N; j++) wnorm += W[j] * W[j];
    double ym = 0.0, ys = 0.0;
    for (size_t t = 0; t < tk.Ttr; t++) ym += tk.y_tr[t];
    ym /= (double)tk.Ttr;
    for (size_t t = 0; t < tk.Ttr; t++) ys += (tk.y_tr[t] - ym) * (tk.y_tr[t] - ym);
    ys = sqrt(ys / (double)tk.Ttr);

    const size_t nw = ncom / win;
    double *mr = malloc(sizeof(double) * nw), *mv = malloc(sizeof(double) * nw), *my = malloc(sizeof(double) * nw);
    double *rateA = malloc(sizeof(double) * nw), *rateB = malloc(sizeof(double) * nw);
    double *ca = malloc(sizeof(double) * N), *cb = malloc(sizeof(double) * N);
    double *va = malloc(sizeof(double) * N), *vb = malloc(sizeof(double) * N);
    if (!mr || !mv || !my || !rateA || !rateB || !ca || !cb || !va || !vb) { fprintf(stderr, "alloc failed\n"); return 1; }
    for (size_t w = 0; w < nw; w++) {
        memset(ca, 0, sizeof(double) * N); memset(cb, 0, sizeof(double) * N);
        memset(va, 0, sizeof(double) * N); memset(vb, 0, sizeof(double) * N);
        double dy2 = 0.0;
        for (size_t k = w * win; k < (w + 1) * win; k++) {
            double yA = b, yB = b;
            for (size_t j = 0; j < N; j++) {
                ca[j] += SA[k * N + j]; cb[j] += SB[k * N + j];
                va[j] += VA[k * N + j]; vb[j] += VB[k * N + j];
                yA += W[j] * VA[k * N + j]; yB += W[j] * VB[k * N + j];
            }
            dy2 += (yA - yB) * (yA - yB);
        }
        double dr = 0, sr = 0, dv = 0, sv = 0;
        for (size_t j = 0; j < N; j++) {
            const double rA = ca[j] / (double)win, rB = cb[j] / (double)win;
            const double vA = va[j] / (double)win, vB = vb[j] / (double)win;
            dr += fabs(rA - rB); sr += 0.5 * (rA + rB);
            dv += fabs(vA - vB); sv += fabs(0.5 * (vA + vB));
        }
        mr[w] = sr > 0 ? dr / sr : (dr > 0 ? 1e300 : NAN);
        mv[w] = sv > 0 ? dv / sv : (dv > 0 ? 1e300 : NAN);
        my[w] = ys > 0 ? sqrt(dy2 / (double)win) / ys : NAN;
        double ta = 0, tb = 0;
        for (size_t j = 0; j < N; j++) { ta += ca[j]; tb += cb[j]; }
        rateA[w] = ta / ((double)win * N);
        rateB[w] = tb / ((double)win * N);
    }

    FILE *f = fopen(argv[3], "w");
    if (!f) { perror(argv[3]); return 1; }
    fprintf(f, "{\n  ");
    hr_json_meta(f);
    fprintf(f, ",\n  \"task\": \"mackey_glass\", \"kind\": \"wo1\", \"config_file\": \"%s\", \"seed\": %llu,\n",
            cfgpath, (unsigned long long)seed);
    fprintf(f, "  \"streams\": {\"weights\": %llu, \"task\": %llu, \"wo1_prefix\": %llu},\n",
            (unsigned long long)s_w, (unsigned long long)s_t, (unsigned long long)s_p);
    fprintf(f, "  ");
    hr_config_json(f, &c);
    fprintf(f, ",\n  \"reservoir_hash\": \"%016llx\", \"reservoir_hash_B\": \"%016llx\",\n  ",
            (unsigned long long)hashA, (unsigned long long)hashB);
    mg_task_json(f, &tk);
    fprintf(f, ",\n  \"wo1\": {\"window\": %zu, \"n_windows\": %zu, \"common_steps\": %zu,"
               " \"dropped_tail_steps\": %zu, \"prefix_steps\": %zu,\n"
               "    \"prefix_x_hist\": %.17g, \"prefix_stream\": \"hr_stream(seed, wo1_prefix), first uniform\",\n"
               "    \"readout\": {\"lambda\": %.3g, \"bias\": %.17g, \"w_norm\": %.6g, \"fit\": \"copy A, training window\"},\n"
               "    \"sigma_y\": %.17g,\n    \"rate\": [",
            win, nw, ncom, ncom - nw * win, npre, xh_pre, tk.lam_fixed, b, sqrt(wnorm), ys);
    for (size_t w = 0; w < nw; w++) { fprintf(f, w ? ", " : ""); jnum(f, mr[w]); }
    fprintf(f, "],\n    \"V\": [");
    for (size_t w = 0; w < nw; w++) { fprintf(f, w ? ", " : ""); jnum(f, mv[w]); }
    fprintf(f, "],\n    \"y\": [");
    for (size_t w = 0; w < nw; w++) { fprintf(f, w ? ", " : ""); jnum(f, my[w]); }
    fprintf(f, "],\n    \"mean_rate_A\": [");
    for (size_t w = 0; w < nw; w++) fprintf(f, "%s%.6g", w ? ", " : "", rateA[w]);
    fprintf(f, "],\n    \"mean_rate_B\": [");
    for (size_t w = 0; w < nw; w++) fprintf(f, "%s%.6g", w ? ", " : "", rateB[w]);
    fprintf(f, "]},\n  \"wall_s\": %.3f\n}\n", hr_wall() - t_start);
    fclose(f);

    mg_task_free(&tk);
    free(xp); free(up); free(VA); free(VB); free(SA); free(SB); free(W);
    free(mr); free(mv); free(my); free(rateA); free(rateB); free(ca); free(cb); free(va); free(vb);
    return 0;
}
