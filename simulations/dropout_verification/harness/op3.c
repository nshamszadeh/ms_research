/* OP3 stationarity; see op3.h. */
#include "op3.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

int op3_stationarity(const double *S, size_t steps, size_t N, size_t n0, size_t nb, op3_result *r)
{
    memset(r, 0, sizeof *r);
    if (n0 >= steps || nb < 2) return -1;
    const size_t T = steps - n0, half = T / 2, bl = half / nb;
    if (bl < 1) return -1;
    r->N = N; r->T = T; r->nb = nb; r->batch_len = bl;
    double *br = malloc(sizeof(double) * 2 * nb);
    if (!br) return -1;
    for (size_t j = 0; j < N; j++) {
        double total = 0.0;
        for (size_t n = n0; n < steps; n++) total += S[n * N + j];
        const int active = total > 0.0;
        double m[2], se2[2];
        for (int hf = 0; hf < 2; hf++) {
            const size_t start = n0 + (size_t)hf * half;
            double sum = 0.0;
            for (size_t b = 0; b < nb; b++) {
                double c = 0.0;
                for (size_t n = start + b * bl; n < start + (b + 1) * bl; n++) c += S[n * N + j];
                br[hf * nb + b] = c / (double)bl;
                sum += br[hf * nb + b];
            }
            m[hf] = sum / (double)nb;
            double v = 0.0;
            for (size_t b = 0; b < nb; b++) v += (br[hf * nb + b] - m[hf]) * (br[hf * nb + b] - m[hf]);
            se2[hf] = v / (double)(nb - 1) / (double)nb;
        }
        const double d = fabs(m[1] - m[0]), se = sqrt(se2[0] + se2[1]);
        const int agree = d <= 3.0 * se;
        r->n_agree_all += agree;
        if (active) {
            r->n_active++;
            r->n_agree_active += agree;
            if (se > 0.0 && d / se > r->max_abs_z) r->max_abs_z = d / se;
        }
    }
    free(br);
    r->frac_all = (double)r->n_agree_all / (double)N;
    r->frac_active = r->n_active ? (double)r->n_agree_active / (double)r->n_active : 1.0;
    r->pass = r->frac_active >= 0.9;
    return 0;
}

void op3_json(FILE *f, const op3_result *r)
{
    fprintf(f, "{\"batches_per_half\": %zu, \"batch_len\": %zu, \"window\": %zu, \"n_active\": %zu,"
               " \"agree_active\": %zu, \"frac_active\": %.4f, \"agree_all\": %zu, \"frac_all\": %.4f,"
               " \"max_abs_z\": %.3f, \"pass\": %s}",
            r->nb, r->batch_len, r->T, r->n_active, r->n_agree_active, r->frac_active, r->n_agree_all,
            r->frac_all, r->max_abs_z, r->pass ? "true" : "false");
}
