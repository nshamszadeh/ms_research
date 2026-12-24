/* Firing-regime descriptors; see regime.h. */
#include "regime.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

const size_t REGIME_BINS[REGIME_NBIN] = {1, 2, 5, 10};

static int cmp_d(const void *a, const void *b)
{
    const double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int regime_measure(const double *S, size_t steps, size_t N, size_t n0, regime_result *r)
{
    memset(r, 0, sizeof *r);
    if (n0 >= steps) return -1;
    const size_t T = steps - n0;
    r->N = N; r->T = T;
    double *cv = malloc(sizeof(double) * N);
    size_t nbmax = T;   /* bins at b = 1 */
    double *z = malloc(sizeof(double) * N * nbmax);
    int *use = malloc(sizeof(int) * N);
    if (!cv || !z || !use) { free(cv); free(z); free(use); return -1; }

    /* Irregularity */
    for (size_t j = 0; j < N; j++) {
        double s = 0.0, s2 = 0.0;
        size_t n = 0;
        long last = -1;
        for (size_t t = n0; t < steps; t++) {
            if (S[t * N + j] != 0.0) {
                if (last >= 0) { const double d = (double)((long)t - last); s += d; s2 += d * d; n++; }
                last = (long)t;
            }
        }
        if (n >= REGIME_MIN_ISI) {
            const double m = s / (double)n, v = s2 / (double)n - m * m;
            const double c = sqrt(fmax(v, 0.0)) / m;
            cv[r->n_cv++] = c;
            r->cv_mean += c;
            r->cv2_mean += c * c;
        }
    }
    if (r->n_cv) {
        r->cv_mean /= (double)r->n_cv;
        r->cv2_mean /= (double)r->n_cv;
        qsort(cv, r->n_cv, sizeof(double), cmp_d);
        const size_t h = r->n_cv / 2;
        r->cv_median = r->n_cv % 2 ? cv[h] : 0.5 * (cv[h - 1] + cv[h]);
    }

    /* Synchrony: centred, unit-norm count vectors; correlation = dot product */
    for (int ib = 0; ib < REGIME_NBIN; ib++) {
        const size_t b = REGIME_BINS[ib], nb = T / b;
        if (nb < 2) continue;
        for (size_t j = 0; j < N; j++) {
            double *zj = &z[j * nbmax], m = 0.0, ss = 0.0;
            for (size_t k = 0; k < nb; k++) {
                double c = 0.0;
                for (size_t q = 0; q < b; q++) c += S[(n0 + k * b + q) * N + j];
                zj[k] = c;
                m += c;
            }
            m /= (double)nb;
            for (size_t k = 0; k < nb; k++) { zj[k] -= m; ss += zj[k] * zj[k]; }
            use[j] = ss > 0.0;
            if (use[j]) { const double sc = 1.0 / sqrt(ss); for (size_t k = 0; k < nb; k++) zj[k] *= sc; }
        }
        double sum = 0.0;
        size_t np = 0;
        for (size_t i = 0; i < N; i++) {
            if (!use[i]) continue;
            for (size_t j = i + 1; j < N; j++) {
                if (!use[j]) continue;
                const double *a = &z[i * nbmax], *c = &z[j * nbmax];
                double d = 0.0;
                for (size_t k = 0; k < nb; k++) d += a[k] * c[k];
                sum += d;
                np++;
            }
        }
        r->n_pairs[ib] = np;
        r->corr_mean[ib] = np ? sum / (double)np : 0.0;
    }
    free(cv); free(z); free(use);
    return 0;
}

void regime_json(FILE *f, const regime_result *r)
{
    fprintf(f, "{\"window_steps\": %zu, \"min_isi\": %d, \"n_cv\": %zu, \"cv_mean\": %.6g, \"cv2_mean\": %.6g,"
               " \"cv_median\": %.6g, \"corr_mean_by_bin\": {",
            r->T, REGIME_MIN_ISI, r->n_cv, r->cv_mean, r->cv2_mean, r->cv_median);
    for (int ib = 0; ib < REGIME_NBIN; ib++)
        fprintf(f, "%s\"%zu\": %.6g", ib ? ", " : "", REGIME_BINS[ib], r->corr_mean[ib]);
    fprintf(f, "}, \"n_pairs_by_bin\": {");
    for (int ib = 0; ib < REGIME_NBIN; ib++)
        fprintf(f, "%s\"%zu\": %zu", ib ? ", " : "", REGIME_BINS[ib], r->n_pairs[ib]);
    fprintf(f, "}}");
}
