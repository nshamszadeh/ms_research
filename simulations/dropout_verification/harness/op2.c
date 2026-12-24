/* OP2 operating-point measurement; see op2.h. */
#include "op2.h"

#include <lapacke.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "neuron.h"   /* SPIRES internal: init_neuron, update_neuron (needs -I$(SPIRES)/src) */

const double OP2_TOL_ALT[OP2_NTOL_ALT] = {0.2, 0.3, 0.5};

static double med3(double a, double b, double c)
{
    return fmax(fmin(a, b), fmin(fmax(a, b), c));
}

static int agrees(const double *sl, double tol)
{
    return sl[1] != 0.0 && fabs(sl[0] - sl[1]) <= tol * fabs(sl[1])
           && fabs(sl[2] - sl[1]) <= tol * fabs(sl[1]);
}

#define NSHIFT 7
/* Shifts in units of h: 0, -1/2, +1/2, -1, +1, -2, +2 */
static const double SHIFT[NSHIFT] = {0.0, -0.5, 0.5, -1.0, 1.0, -2.0, 2.0};

double op2_gain_radius(const double *W, const double *gamma, size_t N)
{
    double *a = malloc(sizeof(double) * N * N), *wr = malloc(sizeof(double) * N),
           *wi = malloc(sizeof(double) * N), m = -1.0;
    if (a && wr && wi) {
        for (size_t i = 0; i < N; i++)
            for (size_t j = 0; j < N; j++) a[i * N + j] = W[i * N + j] * gamma[j];
        if (LAPACKE_dgeev(LAPACK_ROW_MAJOR, 'N', 'N', (int)N, a, (int)N, wr, wi, NULL, 1, NULL, 1) == 0) {
            m = 0.0;
            for (size_t i = 0; i < N; i++) m = fmax(m, hypot(wr[i], wi[i]));
        }
    }
    free(a); free(wr); free(wi);
    return m;
}

void op2_free(op2_result *r)
{
    free(r->rate); free(r->I_mean); free(r->I_std); free(r->Vbar); free(r->gamma); free(r->h);
    free(r->slope); free(r->active); free(r->flag);
    memset(r, 0, sizeof *r);
}

int op2_measure(const hr_config *c, const double *W, const double *Win_eff,
                const double *Ilog, const double *S, const double *U,
                size_t steps, size_t n0, double tol, op2_result *r)
{
    memset(r, 0, sizeof *r);
    if (c->neuron != SPIRES_NEURON_FLIF_GL || n0 < 1 || n0 >= steps) {
        fprintf(stderr, "op2: FLIF_GL only, and 1 <= n0 < steps\n");
        return -1;
    }
    const size_t N = c->N, nin = c->num_inputs, T = steps - n0;
    r->N = N; r->T = T; r->n0 = n0; r->steps = steps; r->tol = tol;
    r->G_DC = hr_gdc(c, &r->eps_L);
    r->rate = calloc(N, sizeof(double)); r->I_mean = calloc(N, sizeof(double));
    r->I_std = calloc(N, sizeof(double)); r->Vbar = calloc(N, sizeof(double));
    r->gamma = calloc(N, sizeof(double)); r->h = calloc(N, sizeof(double));
    r->slope = calloc(3 * N, sizeof(double));
    r->active = calloc(N, sizeof(int)); r->flag = calloc(N, sizeof(int));
    double *Ij = malloc(sizeof(double) * steps), *rprev = calloc(N, sizeof(double));
    double *ubar = calloc(nin, sizeof(double));
    if (!r->rate || !r->I_mean || !r->I_std || !r->Vbar || !r->gamma || !r->h || !r->slope
        || !r->active || !r->flag || !Ij || !rprev || !ubar) {
        free(Ij); free(rprev); free(ubar); op2_free(r);
        return -1;
    }

    double params[8];
    hr_neuron_params(c, params);
    void *shared = NULL;   /* GL coefficients, computed on the first init_neuron */
    int rc = 0;

    for (size_t j = 0; j < N && rc == 0; j++) {
        /* Window statistics */
        double m = 0.0, v = 0.0, cnt = 0.0, cprev = 0.0;
        for (size_t n = 0; n < steps; n++) Ij[n] = Ilog[n * N + j];
        for (size_t n = n0; n < steps; n++) { m += Ij[n]; cnt += S[n * N + j]; cprev += S[(n - 1) * N + j]; }
        m /= (double)T;
        for (size_t n = n0; n < steps; n++) v += (Ij[n] - m) * (Ij[n] - m);
        r->I_mean[j] = m;
        r->I_std[j] = sqrt(v / (double)T);
        r->rate[j] = cnt / (double)T;
        rprev[j] = cprev / (double)T;
        r->Vbar[j] = r->G_DC * (m + c->bias);
        r->active[j] = cnt > 0;
        r->n_active += r->active[j];
        if (!isfinite(m)) { fprintf(stderr, "op2: neuron %zu has a non-finite input log\n", j); rc = -1; break; }

        /* Replays */
        const double h = 0.2 * r->I_std[j];
        r->h[j] = h;
        double rr[NSHIFT];
        for (int k = 0; k < NSHIFT; k++) {
            if (k > 0 && h == 0.0) { rr[k] = r->rate[j]; continue; }
            const double d = SHIFT[k] * h;
            void *nrn = init_neuron(FLIF_GL, params, 1.0, &shared);
            if (!nrn) { rc = -1; break; }
            double sc = 0.0;
            for (size_t n = 0; n < steps; n++) {
                update_neuron(nrn, FLIF_GL, Ij[n] + d, 1.0);
                const double sp = get_neuron_spike(nrn, FLIF_GL);
                if (n >= n0) sc += sp;
                if (k == 0 && sp != S[n * N + j]) r->replay_mismatch++;
            }
            free_neuron(nrn, FLIF_GL);
            rr[k] = sc / (double)T;
        }
        if (rc) break;
        double *sl = &r->slope[3 * j];
        if (h > 0.0) {
            sl[0] = (rr[2] - rr[1]) / h;           /* +-h/2 */
            sl[1] = (rr[4] - rr[3]) / (2.0 * h);   /* +-h */
            sl[2] = (rr[6] - rr[5]) / (4.0 * h);   /* +-2h */
        }
        r->gamma[j] = sl[1] / r->G_DC;
        if (r->active[j]) {
            if (sl[1] == 0.0) { r->flag[j] = 2; r->n_flag2++; }
            else if (fabs(sl[0] - sl[1]) > tol * fabs(sl[1]) || fabs(sl[2] - sl[1]) > tol * fabs(sl[1])) {
                r->flag[j] = 1; r->n_flag1++;
            }
        }
    }
    free(shared);

    if (rc == 0) {
        /* Mean-input identity */
        for (size_t n = n0; n < steps; n++)
            for (size_t q = 0; q < nin; q++) ubar[q] += U[n * nin + q];
        for (size_t q = 0; q < nin; q++) ubar[q] /= (double)T;
        double emax = 0.0, e2max = 0.0, imax = 0.0;
        for (size_t i = 0; i < N; i++) {
            double ext = 0.0, rec = 0.0, rec2 = 0.0;
            for (size_t q = 0; q < nin; q++) ext += Win_eff[i * nin + q] * ubar[q];
            for (size_t k = 0; k < N; k++) { rec += W[i * N + k] * rprev[k]; rec2 += W[i * N + k] * r->rate[k]; }
            emax = fmax(emax, fabs(r->I_mean[i] - (ext + rec)));
            e2max = fmax(e2max, fabs(r->I_mean[i] - (ext + rec2)));
            imax = fmax(imax, fabs(r->I_mean[i]));
        }
        r->mean_input_err = emax / imax;
        r->mean_input_err_unshifted = e2max / imax;
        r->g0 = op2_gain_radius(W, r->gamma, N);
        if (r->g0 < 0) rc = -1;
    }
    if (rc == 0) {
        /* DEBT TD9 alternatives, reported only */
        double *ga = malloc(sizeof(double) * N);
        double *out[4] = {&r->g0_median, &r->g0_2h, &r->g0_flag_zero, &r->g0_silent_zero};
        if (!ga) rc = -1;
        for (int v = 0; v < 4 && rc == 0; v++) {
            for (size_t j = 0; j < N; j++) {
                const double *sl = &r->slope[3 * j];
                ga[j] = v == 0 ? med3(sl[0], sl[1], sl[2]) / r->G_DC
                      : v == 1 ? sl[2] / r->G_DC
                      : v == 2 ? (r->flag[j] ? 0.0 : r->gamma[j])
                      :          (r->active[j] ? r->gamma[j] : 0.0);
            }
            *out[v] = op2_gain_radius(W, ga, N);
            if (*out[v] < 0) rc = -1;
        }
        free(ga);
        for (int t = 0; t < OP2_NTOL_ALT; t++) {
            size_t ok = 0;
            for (size_t j = 0; j < N; j++) ok += r->active[j] && agrees(&r->slope[3 * j], OP2_TOL_ALT[t]);
            r->frac_ok_alt[t] = r->n_active ? (double)ok / r->n_active : 0.0;
        }
    }
    free(Ij); free(rprev); free(ubar);
    if (rc) op2_free(r);
    return rc;
}

static void arr(FILE *f, const char *name, const double *x, size_t n, size_t stride)
{
    fprintf(f, ", \"%s\": [", name);
    for (size_t i = 0; i < n; i++) fprintf(f, "%s%.10g", i ? ", " : "", x[i * stride]);
    fprintf(f, "]");
}

void op2_json(FILE *f, const op2_result *r, int arrays)
{
    size_t band = 0, silent = 0;
    double mrate = 0.0;
    for (size_t j = 0; j < r->N; j++) {
        band += r->rate[j] >= 0.02 && r->rate[j] <= 0.15;
        silent += !r->active[j];
        mrate += r->rate[j] / (double)r->N;
    }
    const size_t flagged = r->n_flag1 + r->n_flag2;
    fprintf(f, "\"op2\": {\"window\": [%zu, %zu], \"G_DC\": %.17g, \"eps_L\": %.17g,"
               " \"g0\": %.10g, \"g0_GDC\": %.10g,"
               " \"mean_rate\": %.6g, \"frac_in_band_0.02_0.15\": %.4f, \"frac_silent\": %.4f,"
               " \"n_active\": %zu, \"gamma_tol\": %g, \"n_flag_disagree\": %zu, \"n_flag_zero_slope\": %zu,"
               " \"frac_active_gamma_ok\": %.4f, \"replay_mismatch\": %ld,"
               " \"mean_input_rel_err\": %.3e, \"mean_input_rel_err_unshifted\": %.3e",
            r->n0, r->steps, r->G_DC, r->eps_L, r->g0, r->g0 * r->G_DC, mrate, (double)band / r->N,
            (double)silent / r->N, r->n_active, r->tol, r->n_flag1, r->n_flag2,
            r->n_active ? 1.0 - (double)flagged / r->n_active : 0.0, r->replay_mismatch,
            r->mean_input_err, r->mean_input_err_unshifted);
    fprintf(f, ", \"td9_variants\": {\"g0_GDC_median\": %.10g, \"g0_GDC_slope_2h\": %.10g,"
               " \"g0_GDC_flagged_zero\": %.10g, \"g0_GDC_silent_zero\": %.10g, \"frac_active_gamma_ok_at_tol\": {",
            r->g0_median * r->G_DC, r->g0_2h * r->G_DC, r->g0_flag_zero * r->G_DC, r->g0_silent_zero * r->G_DC);
    for (int t = 0; t < OP2_NTOL_ALT; t++)
        fprintf(f, "%s\"%g\": %.4f", t ? ", " : "", OP2_TOL_ALT[t], r->frac_ok_alt[t]);
    fprintf(f, "}}");
    if (arrays) {
        arr(f, "rate", r->rate, r->N, 1);
        arr(f, "I_mean", r->I_mean, r->N, 1);
        arr(f, "I_std", r->I_std, r->N, 1);
        arr(f, "Vbar", r->Vbar, r->N, 1);
        arr(f, "gamma", r->gamma, r->N, 1);
        arr(f, "slope_h2", r->slope, r->N, 3);
        arr(f, "slope_h", r->slope + 1, r->N, 3);
        arr(f, "slope_2h", r->slope + 2, r->N, 3);
        fprintf(f, ", \"flag\": [");
        for (size_t j = 0; j < r->N; j++) fprintf(f, "%s%d", j ? ", " : "", r->flag[j]);
        fprintf(f, "]");
    }
    fprintf(f, "}");
}
