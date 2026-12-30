/* Memory check at alpha = 1: how much of each neuron's potential is carried
 * over from earlier steps, and does the task use it? Exploration, not
 * calibration (technical_documents/fault_theoretical_analysis/
 * memory_check_note.md).
 *
 * At alpha = 1 and dt = 1 the GL coefficients are c_1 = -1 and c_k = 0 for
 * k >= 2 (neuron.c, compute_gl_coeffs), so SPIRES's FLIF_GL update
 * (flif_gl.c) is exactly
 *     Vpre = (-(V[n-1] - V_rest) / tau_m + I[n] + b) - (-V[n-1]),
 *     V[n] = V_reset if Vpre >= V_th (spike), else Vpre,
 * with V_rest = 0, I[n] the total synaptic input without the bias
 * (spires_read_input_currents), t_ref = 0. This tool splits it into
 *     present drive  D[n] = I[n] + b
 *     carried part   C[n] = (1 - 1/tau_m) V[n-1]   (the neuron's own memory)
 * and builds a memoryless twin fed the same currents: twin spike iff
 * D >= V_th, twin V = V_reset on a twin spike, else D. The twin is computed
 * open-loop from the logged currents; the network's recurrent input (from
 * the real spikes) is kept, only the neuron's own integration is removed.
 *
 * Guards (G2 rule, plan §5.2): refuses any config with alpha != 1, a neuron
 * other than flif_gl, t_ref != 0, a fixed lambda or readout_input. Never
 * runs or evaluates the test segment; only validation NRMSE is computed.
 *
 * Protocol, one (config, seed), streams as mg_run's: fresh reservoir,
 * reset, washout, training window (the same steps and reads as
 * mg_run_segment). At every step of washout and window: reconstruct Vpre
 * from the logged V[n-1], I[n] and b with the update above and compare with
 * SPIRES's V and spike (built-in check, reported; must be exactly 0).
 * Over the training window, per neuron:
 *     rate          spikes / steps
 *     carried_share sum|C| / (sum|C| + sum|D|) over steps without a spike
 *     mean_age      mean steps since the last reset (spike); a neuron that
 *                   never spiked counts from the run's first step
 *     r2_twin       1 - sum (V - Vtwin)^2 / sum (V - mean V)^2
 *     hit_frac      real spikes the twin also fires / real spikes
 *     extra_frac    twin spikes with no real spike / real spikes
 *     twin_rate     twin spikes / steps
 * (null where the denominator is 0). Readouts, as mg_run's lambda = auto:
 * fit on the first 80% of the window, validation NRMSE on the last 20% for
 * lambda 1e-14 .. 1e2 (or the grid lambda_lo / lambda_hi set, mg_task.h),
 * on three feature sets: "V" (post-reset V, the plan's
 * readout; equals mg_run's validation), "twin" (twin V), "drive" (D).
 *
 * Usage: mg_memcheck <config> <seed> <out.json>
 * Memory: three train x N double arrays, about 190 MB at the defaults.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "mg_task.h"

static void jnum(FILE *f, double x)
{
    if (!isfinite(x)) fprintf(f, "null");
    else fprintf(f, "%.10g", x);
}

static void jarr(FILE *f, const char *name, const double *x, size_t n, int last)
{
    fprintf(f, "    \"%s\": [", name);
    for (size_t j = 0; j < n; j++) { fprintf(f, j ? ", " : ""); jnum(f, x[j]); }
    fprintf(f, "]%s\n", last ? "" : ",");
}

/* Validation NRMSE per lambda, as mg_run's lambda = auto. */
static int validation(const double *X, size_t T, size_t F, const double *y, const double *lam,
                      int nlam, double *val)
{
    const size_t Tfit = T * 8 / 10, Tval = T - Tfit;
    double *Wp = malloc(sizeof(double) * (size_t)nlam * F), bp[MG_MAXLAM], *pred = malloc(sizeof(double) * Tval);
    int rc = -1;
    if (!Wp || !pred || hr_ridge_path(X, Tfit, F, y, 1, lam, (size_t)nlam, Wp, bp)) goto out;
    for (int i = 0; i < nlam; i++) {
        hr_predict(X + Tfit * F, Tval, F, Wp + (size_t)i * F, &bp[i], 1, pred);
        val[i] = hr_nrmse(pred, y + Tfit, Tval);
    }
    rc = 0;
out:
    free(Wp);
    free(pred);
    return rc;
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, "usage: %s config seed out.json\n", argv[0]);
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
    if (c.alpha != 1.0) {
        fprintf(stderr, "mg_memcheck runs at alpha = 1 only (G2 rule; the update split assumes it); alpha = %g\n", c.alpha);
        return 2;
    }
    if (c.neuron != SPIRES_NEURON_FLIF_GL) { fprintf(stderr, "mg_memcheck needs neuron = flif_gl\n"); return 2; }
    if (c.t_ref != 0.0) { fprintf(stderr, "mg_memcheck needs t_ref = 0 (no refractory hold)\n"); return 2; }
    if (!tk.lam_auto) { fprintf(stderr, "mg_memcheck needs lambda = auto\n"); return 2; }
    if (tk.with_u) { fprintf(stderr, "mg_memcheck uses states only (readout_input = 0)\n"); return 2; }

    const uint64_t s_w = hr_stream(seed, "weights"), s_t = hr_stream(seed, "task");
    if (mg_task_series(&tk, s_t)) return 1;
    const size_t N = c.N, wash = tk.wash, Ttr = tk.Ttr, nstep = wash + Ttr;
    const double lam_leak = 1.0 - 1.0 / c.tau_m, Vth = c.V_th, Vres = c.V_reset, b = c.bias;

    double *XV = malloc(sizeof(double) * Ttr * N), *XT = malloc(sizeof(double) * Ttr * N),
           *XD = malloc(sizeof(double) * Ttr * N);
    double *V = malloc(sizeof(double) * N), *Vp = calloc(N, sizeof(double)), *S = malloc(sizeof(double) * N),
           *I = malloc(sizeof(double) * N);
    double *sC = calloc(N, sizeof(double)), *sD = calloc(N, sizeof(double)), *age_sum = calloc(N, sizeof(double)),
           *nsp = calloc(N, sizeof(double)), *ntw = calloc(N, sizeof(double)), *nhit = calloc(N, sizeof(double)),
           *nextra = calloc(N, sizeof(double)), *last = malloc(sizeof(double) * N);
    if (!XV || !XT || !XD || !V || !Vp || !S || !I || !sC || !sD || !age_sum || !nsp || !ntw || !nhit
        || !nextra || !last) {
        fprintf(stderr, "alloc failed\n");
        return 1;
    }

    hr_res h;
    if (hr_build(&c, s_w, &h)) return 1;
    if (spires_reservoir_reset(h.r) != SPIRES_OK) { fprintf(stderr, "reset failed\n"); return 1; }
    /* After the reset every V is V_rest = 0, which Vp holds (calloc). */
    for (size_t j = 0; j < N; j++) last[j] = -1.0;   /* step of the last spike; -1: none yet */
    double recon_max = 0.0;
    size_t recon_spike_bad = 0;
    for (size_t n = 0; n < nstep; n++) {
        if (hr_step(&h, &tk.u_tr[n])
            || spires_read_reservoir_state(h.r, V) != SPIRES_OK
            || spires_read_spike_state(h.r, S) != SPIRES_OK
            || spires_read_input_currents(h.r, I, sizeof(double) * N) != SPIRES_OK) {
            fprintf(stderr, "step %zu failed\n", n);
            return 1;
        }
        const int in_win = n >= wash;
        const size_t t = n - wash;
        for (size_t j = 0; j < N; j++) {
            /* Reconstruction, in flif_gl.c's operation order (pow(1, 1) = 1). */
            const double rhs = (-(Vp[j] - 0.0) / c.tau_m) + I[j] + b;
            const double vpre = 1.0 * rhs - (-1.0 * Vp[j]);
            const int spk = vpre >= Vth;
            const double vrec = spk ? Vres : vpre;
            const double d = fabs(vrec - V[j]);
            if (d > recon_max || isnan(d)) recon_max = isnan(d) ? INFINITY : d;
            recon_spike_bad += spk != (S[j] == 1.0);
            if (in_win) {
                const double D = I[j] + b, C = lam_leak * Vp[j];
                const int tsp = D >= Vth;
                const int rsp = S[j] == 1.0;
                XV[t * N + j] = V[j];
                XT[t * N + j] = tsp ? Vres : D;
                XD[t * N + j] = D;
                if (!rsp) { sC[j] += fabs(C); sD[j] += fabs(D); }
                nsp[j] += rsp;
                ntw[j] += tsp;
                nhit[j] += rsp && tsp;
                nextra[j] += tsp && !rsp;
            }
            if (S[j] == 1.0) last[j] = (double)n;
            if (in_win) age_sum[j] += (double)n - last[j];   /* -1 counts from step 0 as age n + 1 */
            Vp[j] = V[j];
        }
    }
    const uint64_t hash = h.hash, shape_hash = h.shape_hash;
    hr_destroy(&h);

    /* Per-neuron measures */
    double *rate = malloc(sizeof(double) * N), *share = malloc(sizeof(double) * N),
           *mage = malloc(sizeof(double) * N), *r2 = malloc(sizeof(double) * N),
           *hit = malloc(sizeof(double) * N), *extra = malloc(sizeof(double) * N),
           *trate = malloc(sizeof(double) * N);
    if (!rate || !share || !mage || !r2 || !hit || !extra || !trate) { fprintf(stderr, "alloc failed\n"); return 1; }
    for (size_t j = 0; j < N; j++) {
        rate[j] = nsp[j] / (double)Ttr;
        trate[j] = ntw[j] / (double)Ttr;
        share[j] = sC[j] + sD[j] > 0 ? sC[j] / (sC[j] + sD[j]) : NAN;
        mage[j] = age_sum[j] / (double)Ttr;
        hit[j] = nsp[j] > 0 ? nhit[j] / nsp[j] : NAN;
        extra[j] = nsp[j] > 0 ? nextra[j] / nsp[j] : NAN;
        double m = 0.0;
        for (size_t t = 0; t < Ttr; t++) m += XV[t * N + j];
        m /= (double)Ttr;
        double ss = 0.0, se = 0.0;
        for (size_t t = 0; t < Ttr; t++) {
            const double v = XV[t * N + j], e = v - XT[t * N + j];
            ss += (v - m) * (v - m);
            se += e * e;
        }
        r2[j] = ss > 0 ? 1.0 - se / ss : NAN;
    }

    /* Readouts: validation NRMSE only */
    double lam[MG_MAXLAM], valV[MG_MAXLAM], valT[MG_MAXLAM], valD[MG_MAXLAM];
    const int NLAM = mg_task_lambda_grid(&tk, lam);   /* 17 by default: 1e-14 .. 1e2, as mg_run */
    if (validation(XV, Ttr, N, tk.y_tr, lam, NLAM, valV) || validation(XT, Ttr, N, tk.y_tr, lam, NLAM, valT)
        || validation(XD, Ttr, N, tk.y_tr, lam, NLAM, valD)) {
        fprintf(stderr, "ridge failed\n");
        return 1;
    }

    FILE *f = fopen(argv[3], "w");
    if (!f) { perror(argv[3]); return 1; }
    fprintf(f, "{\n  ");
    hr_json_meta(f);
    fprintf(f, ",\n  \"task\": \"mackey_glass\", \"kind\": \"memcheck\", \"config_file\": \"%s\", \"seed\": %llu,\n",
            cfgpath, (unsigned long long)seed);
    fprintf(f, "  \"streams\": {\"weights\": %llu, \"task\": %llu},\n",
            (unsigned long long)s_w, (unsigned long long)s_t);
    fprintf(f, "  ");
    hr_config_json(f, &c);
    fprintf(f, ",\n  \"reservoir_hash\": \"%016llx\", \"reservoir_shape_hash\": \"%016llx\",\n  ",
            (unsigned long long)hash, (unsigned long long)shape_hash);
    mg_task_json(f, &tk);
    fprintf(f, ",\n  \"memcheck\": {\"leak_factor\": %.17g, \"window\": \"training\", \"steps\": %zu,\n"
               "    \"reconstruction\": {\"steps_checked\": %zu, \"max_abs_diff_V\": ",
            lam_leak, Ttr, nstep);
    jnum(f, recon_max);
    fprintf(f, ", \"spike_mismatches\": %zu},\n", recon_spike_bad);
    jarr(f, "rate", rate, N, 0);
    jarr(f, "carried_share", share, N, 0);
    jarr(f, "mean_age", mage, N, 0);
    jarr(f, "r2_twin", r2, N, 0);
    jarr(f, "hit_frac", hit, N, 0);
    jarr(f, "extra_frac", extra, N, 0);
    jarr(f, "twin_rate", trate, N, 0);
    fprintf(f, "    \"readouts\": {\"split\": \"fit first 80%% of the training window, validate last 20%%\"");
    if (mg_task_lambda_grid_custom(&tk))   /* absent at the default grid: JSON unchanged */
        fprintf(f, ", \"lambda_grid_exponents\": [%d, %d]", tk.lam_lo, tk.lam_hi);
    const char *nm[3] = {"V", "twin", "drive"};
    const double *vv[3] = {valV, valT, valD};
    for (int k = 0; k < 3; k++) {
        fprintf(f, ",\n      \"%s\": [", nm[k]);
        for (int i = 0; i < NLAM; i++)
            fprintf(f, "%s[%.0e, %.10g]", i ? ", " : "", lam[i], isfinite(vv[k][i]) ? vv[k][i] : -1.0);
        fprintf(f, "]");
    }
    fprintf(f, "}\n  },\n  \"wall_s\": %.3f\n}\n", hr_wall() - t_start);
    fclose(f);

    mg_task_free(&tk);
    free(XV); free(XT); free(XD); free(V); free(Vp); free(S); free(I);
    free(sC); free(sD); free(age_sum); free(nsp); free(ntw); free(nhit); free(nextra); free(last);
    free(rate); free(share); free(mage); free(r2); free(hit); free(extra); free(trate);
    return 0;
}
