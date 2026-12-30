/* Mackey-Glass task run (simulation_plan.md §5.3, §5.4): one (config, seed).
 *
 * Streams (plan §5.5), from the run seed:
 *   weights = hr_stream(seed, "weights")   -> cfg.seed of the reservoir
 *   task    = hr_stream(seed, "task")      -> the series' constant pre-history
 *   fault   = hr_stream(seed, "fault")     -> the permutation pi_s
 *
 * Series, segments and task config keys: mg_task.h (shared with mg_op2).
 *
 * Protocol:
 *   1. Fresh reservoir (hash recorded).
 *   2. Training run: washout, then record post-reset V (D11) for `train` steps.
 *   3. Readout: ridge with an unpenalized bias. lambda = auto: fit on the
 *      first 80% of the training window, pick the lambda of lowest NRMSE on
 *      the last 20% from 1e-14 .. 1e2 (factor 10; the keys lambda_lo and
 *      lambda_hi widen it, mg_task.h), refit on the whole window.
 *      Or a fixed number.
 *   4. For each f in fault_fracs (ascending; f = 0 first): fault the next
 *      neurons of pi_s up to round(f N), reset the neurons, run the washout
 *      segment, then the test segment with the frozen readout; NRMSE.
 *      Faults are present before the washout, so there is no recovery
 *      transient (plan §5.4).
 *   5. Destroy the reservoir.
 *
 * For the mean-shift prediction (analysis/mean_shift.py; DEBT.md TD17) the
 * JSON also holds the readout weights, each neuron's mean post-reset V over
 * the training window, the test target's mean and std, and per fault level
 * the mean prediction and each neuron's mean V over the test window.
 *
 * Usage: mg_run <config> <seed> <out.json> [pred.txt|- [W.bin]]
 *   pred.txt (optional; "-" for none): t, target, prediction for the f = 0
 *   test window.
 *   W.bin (optional): the fault-free recurrent weights W as SPIRES uses them,
 *   N x N doubles, row-major, little-endian, W[i*N + j] = weight from j to i,
 *   for analysis/mean_shift.py.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "mg_task.h"

#define MAXF MG_MAXF

int main(int argc, char **argv)
{
    if (argc < 4 || argc > 6) {
        fprintf(stderr, "usage: %s config seed out.json [pred.txt|- [W.bin]]\n", argv[0]);
        return 2;
    }
    const char *predpath = argc >= 5 && strcmp(argv[4], "-") ? argv[4] : NULL;
    const double t_start = hr_wall();
    const char *cfgpath = argv[1];
    const uint64_t seed = strtoull(argv[2], NULL, 10);

    hr_kv kv;
    hr_config c;
    mg_task tk;
    if (hr_kv_load(cfgpath, &kv) || hr_config_read(&kv, &c) || mg_task_read(&kv, &c, &tk)
        || hr_kv_check_unused(&kv, cfgpath))
        return 2;
    const size_t wash = tk.wash, Ttr = tk.Ttr, Tte = tk.Tte;
    const int lam_auto = tk.lam_auto, with_u = tk.with_u, nf = tk.nf;
    const double lam_fixed = tk.lam_fixed, *fr = tk.fr;

    const uint64_t s_w = hr_stream(seed, "weights"), s_t = hr_stream(seed, "task"),
                   s_f = hr_stream(seed, "fault");

    /* Series */
    if (mg_task_series(&tk, s_t)) return 1;
    const double *u_tr = tk.u_tr, *u_te = tk.u_te, *y_tr = tk.y_tr, *y_te = tk.y_te;

    /* Fresh reservoir */
    hr_res h;
    if (hr_build(&c, s_w, &h)) return 1;
    const size_t N = c.N;
    uint32_t *perm = malloc(sizeof(uint32_t) * N);
    const size_t FX = N + (with_u ? 1 : 0);                   /* readout features */
    double *Xtr = malloc(sizeof(double) * Ttr * FX), *Xte = malloc(sizeof(double) * Tte * FX);
    double *W = malloc(sizeof(double) * FX), *pred = malloc(sizeof(double) * (Ttr > Tte ? Ttr : Tte));
    if (!perm || !Xtr || !Xte || !W || !pred) { fprintf(stderr, "alloc failed\n"); return 1; }
    hr_permutation(s_f, N, perm);
    if (argc == 6) {   /* before any fault: the fault-free W */
        double *Wr = malloc(sizeof(double) * N * N);
        FILE *wf = fopen(argv[5], "wb");
        if (!Wr || !wf || spires_read_weights(h.r, Wr) != SPIRES_OK
            || fwrite(Wr, sizeof(double), N * N, wf) != N * N || fclose(wf)) {
            fprintf(stderr, "writing %s failed\n", argv[5]);
            return 1;
        }
        free(Wr);
    }

    /* Training run (fault-free) */
    double *cnt = calloc(N, sizeof(double));
    if (!cnt || mg_run_segment(&h, u_tr, wash, Ttr, Xtr, FX, cnt)) { fprintf(stderr, "training run failed\n"); return 1; }
    /* Activity over the training window (the OP1 target: >= 70% of neurons at
     * 0.02-0.15 spikes per step, plan §5.2). Always 0 for the linear neuron. */
    double *mVtr = calloc(N, sizeof(double)), *mVte = calloc((size_t)nf * N, sizeof(double)), mpred[MAXF];
    if (!mVtr || !mVte) { fprintf(stderr, "alloc failed\n"); return 1; }
    for (size_t t = 0; t < Ttr; t++)
        for (size_t j = 0; j < N; j++) mVtr[j] += Xtr[t * FX + j];
    for (size_t j = 0; j < N; j++) mVtr[j] /= (double)Ttr;
    double rate_mean = 0.0;
    size_t n_band = 0, n_silent = 0;
    for (size_t j = 0; j < N; j++) {
        double r = cnt[j] / (double)Ttr;
        rate_mean += r / (double)N;
        n_band += r >= 0.02 && r <= 0.15;
        n_silent += cnt[j] == 0;
    }

    /* Readout */
    double lam_grid[MG_MAXLAM], val[MG_MAXLAM], b;
    const int NLAM = mg_task_lambda_grid(&tk, lam_grid);   /* 17 by default: 1e-14 .. 1e2 */
    const size_t Tfit = Ttr * 8 / 10, Tval = Ttr - Tfit;
    double lambda = lam_fixed;
    int nl = 0;
    if (lam_auto) {
        double best = INFINITY, *Wp = malloc(sizeof(double) * NLAM * FX), bp[MG_MAXLAM];
        if (!Wp || hr_ridge_path(Xtr, Tfit, FX, y_tr, 1, lam_grid, (size_t)NLAM, Wp, bp)) {
            fprintf(stderr, "ridge failed\n");
            return 1;
        }
        for (int i = 0; i < NLAM; i++) {
            hr_predict(Xtr + Tfit * FX, Tval, FX, Wp + i * FX, &bp[i], 1, pred);
            val[i] = hr_nrmse(pred, y_tr + Tfit, Tval);
            if (val[i] < best) { best = val[i]; lambda = lam_grid[i]; }
        }
        free(Wp);
        nl = NLAM;
        if (!isfinite(best)) { fprintf(stderr, "no lambda worked\n"); return 1; }
    }
    if (hr_ridge(Xtr, Ttr, FX, y_tr, 1, lambda, W, &b)) { fprintf(stderr, "ridge failed\n"); return 1; }
    hr_predict(Xtr, Ttr, FX, W, &b, 1, pred);
    const double nrmse_train = hr_nrmse(pred, y_tr, Ttr);
    double wnorm = 0.0;
    for (size_t j = 0; j < N; j++) wnorm += W[j] * W[j];

    /* Evaluations */
    double perf[MAXF];
    size_t kf[MAXF], silent0 = 0;
    for (int i = 0; i < nf; i++) {
        kf[i] = hr_nfail(fr[i], N);
        if (hr_fault_upto(&h, perm, kf[i]) || mg_run_segment(&h, u_te, wash, Tte, Xte, FX, NULL)) {
            fprintf(stderr, "evaluation at f = %g failed\n", fr[i]);
            return 1;
        }
        hr_predict(Xte, Tte, FX, W, &b, 1, pred);
        perf[i] = hr_nrmse(pred, y_te, Tte);
        mpred[i] = 0.0;
        for (size_t t = 0; t < Tte; t++) {
            mpred[i] += pred[t];
            for (size_t j = 0; j < N; j++) mVte[(size_t)i * N + j] += Xte[t * FX + j];
        }
        mpred[i] /= (double)Tte;
        for (size_t j = 0; j < N; j++) mVte[(size_t)i * N + j] /= (double)Tte;
        if (i == 0) {
            for (size_t j = 0; j < N; j++) {
                int zero = 1;
                for (size_t t = 0; t < Tte && zero; t++) zero = Xte[t * FX + j] == 0.0;
                silent0 += zero;
            }
            if (predpath) {
                FILE *pf = fopen(predpath, "w");
                if (!pf) { perror(predpath); return 1; }
                fprintf(pf, "# t target prediction (f = 0, test window)\n");
                for (size_t t = 0; t < Tte; t++) fprintf(pf, "%zu %.10f %.10f\n", t, y_te[t], pred[t]);
                fclose(pf);
            }
        }
    }

    /* Constant-prediction control (TK1b): ybar of the test target. */
    double ybar = 0.0;
    for (size_t t = 0; t < Tte; t++) ybar += y_te[t];
    ybar /= (double)Tte;
    double ysd = 0.0;
    for (size_t t = 0; t < Tte; t++) ysd += (y_te[t] - ybar) * (y_te[t] - ybar);
    ysd = sqrt(ysd / (double)Tte);   /* the NRMSE denominator (metrics doc) */
    for (size_t t = 0; t < Tte; t++) pred[t] = ybar;
    const double nrmse_const = hr_nrmse(pred, y_te, Tte);

    FILE *f = fopen(argv[3], "w");
    if (!f) { perror(argv[3]); return 1; }
    fprintf(f, "{\n  ");
    hr_json_meta(f);
    fprintf(f, ",\n  \"task\": \"mackey_glass\", \"config_file\": \"%s\", \"seed\": %llu,\n",
            cfgpath, (unsigned long long)seed);
    fprintf(f, "  \"streams\": {\"weights\": %llu, \"task\": %llu, \"fault\": %llu},\n",
            (unsigned long long)s_w, (unsigned long long)s_t, (unsigned long long)s_f);
    fprintf(f, "  ");
    hr_config_json(f, &c);
    fprintf(f, ",\n  \"reservoir_hash\": \"%016llx\", \"reservoir_shape_hash\": \"%016llx\",\n",
            (unsigned long long)h.hash, (unsigned long long)h.shape_hash);
    fprintf(f, "  ");
    mg_task_json(f, &tk);
    fprintf(f, ",\n");
    fprintf(f, "  \"readout\": {\"state\": \"post-reset V\", \"input_feature\": %s, \"lambda\": %.3g,"
               " \"lambda_mode\": \"%s\", \"nrmse_train\": %.10g, \"w_norm\": %.6g, \"bias\": %.17g",
            with_u ? "true" : "false", lambda, lam_auto ? "auto" : "fixed", nrmse_train, sqrt(wnorm), b);
    if (with_u) fprintf(f, ", \"w_input\": %.10g", W[N]);
    if (nl) {
        fprintf(f, ", \"validation\": [");
        for (int i = 0; i < nl; i++)
            fprintf(f, "%s[%.0e, %.10g]", i ? ", " : "", lam_grid[i], isfinite(val[i]) ? val[i] : -1.0);
        fprintf(f, "], \"lambda_at_grid_edge\": %s",
                lambda == lam_grid[0] || lambda == lam_grid[NLAM - 1] ? "true" : "false");
        if (mg_task_lambda_grid_custom(&tk))   /* absent at the default grid: JSON unchanged */
            fprintf(f, ", \"lambda_grid_exponents\": [%d, %d]", tk.lam_lo, tk.lam_hi);
    }
    fprintf(f, ",\n    \"w\": [");
    for (size_t j = 0; j < N; j++) fprintf(f, "%s%.17g", j ? ", " : "", W[j]);
    fprintf(f, "]},\n  \"activity_train\": {\"mean_rate\": %.6g, \"frac_in_band_0.02_0.15\": %.4f,"
               " \"frac_silent\": %.4f},\n", rate_mean, (double)n_band / N, (double)n_silent / N);
    fprintf(f, "  \"mean_V_train\": [");
    for (size_t j = 0; j < N; j++) fprintf(f, "%s%.17g", j ? ", " : "", mVtr[j]);
    fprintf(f, "],\n  \"y_test\": {\"mean\": %.17g, \"std\": %.17g},\n", ybar, ysd);
    fprintf(f, "  \"zero_V_neurons_f0_test\": %zu,\n  \"nrmse_constant_prediction\": %.17g,\n",
            silent0, nrmse_const);
    /* The dropped neurons in order: S(f) is the first k of these (plan §5.4). */
    fprintf(f, "  \"dropped_order\": [");
    for (size_t m = 0; m < kf[nf - 1]; m++) fprintf(f, "%s%u", m ? ", " : "", perm[m]);
    fprintf(f, "],\n");
    fprintf(f, "  \"results\": [");
    for (int i = 0; i < nf; i++) {
        fprintf(f, "%s\n    {\"f\": %g, \"k\": %zu, \"nrmse\": %.10g, \"mean_pred\": %.17g, \"mean_V\": [",
                i ? "," : "", fr[i], kf[i], perf[i], mpred[i]);
        for (size_t j = 0; j < N; j++) fprintf(f, "%s%.17g", j ? ", " : "", mVte[(size_t)i * N + j]);
        fprintf(f, "]}");
    }
    fprintf(f, "\n  ],\n  \"wall_s\": %.3f\n}\n", hr_wall() - t_start);
    fclose(f);

    hr_destroy(&h);
    mg_task_free(&tk); free(perm); free(Xtr); free(Xte); free(W); free(pred); free(cnt);
    free(mVtr); free(mVte);
    return 0;
}
