/* Mackey-Glass task setup; see mg_task.h. */
#include "mg_task.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mg.h"

static int parse_fracs(const char *s, double *f, int *nf)
{
    char buf[256];
    snprintf(buf, sizeof buf, "%s", s);
    *nf = 0;
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        if (*nf == MG_MAXF) return -1;
        char *end;
        f[*nf] = strtod(tok, &end);
        if (end == tok || f[*nf] < 0 || f[*nf] > 1 || (*nf && f[*nf] <= f[*nf - 1])) return -1;
        (*nf)++;
    }
    return *nf ? 0 : -1;
}

int mg_task_read(hr_kv *kv, const hr_config *c, mg_task *t)
{
    memset(t, 0, sizeof *t);
    if (c->num_inputs != 1) { fprintf(stderr, "Mackey-Glass needs num_inputs = 1\n"); return -1; }
    const size_t def_wash = (size_t)(5 * c->L > 5000 ? 5 * c->L : 5000);
    t->wash = (size_t)hr_kv_num(kv, "washout", (double)def_wash);
    t->Ttr = (size_t)hr_kv_num(kv, "train", 10000);
    t->Tte = (size_t)hr_kv_num(kv, "test", 5000);
    t->hz = (size_t)hr_kv_num(kv, "horizon", 1);
    t->lam_s = hr_kv_str(kv, "lambda", "auto");
    /* Opt-in, not used in the experiments (user decision 2026-12-17: the
     * plan's readout, states only). */
    t->with_u = (int)hr_kv_num(kv, "readout_input", 0) != 0;
    t->mg_h = hr_kv_num(kv, "mg_h", 0.01);
    t->discard = (size_t)hr_kv_num(kv, "mg_discard", 1000);
    t->x_lo = hr_kv_num(kv, "mg_x_lo", 0.5);
    t->x_hi = hr_kv_num(kv, "mg_x_hi", 1.3);
    if (parse_fracs(hr_kv_str(kv, "fault_fracs", "0"), t->fr, &t->nf) || t->fr[0] != 0.0) {
        fprintf(stderr, "fault_fracs: ascending list in [0, 1] starting with 0\n");
        return -1;
    }
    t->lam_auto = !strcmp(t->lam_s, "auto");
    if (!t->lam_auto) {
        char *end;
        t->lam_fixed = strtod(t->lam_s, &end);
        if (end == t->lam_s || *end || !(t->lam_fixed >= 0)) { fprintf(stderr, "lambda: auto or a number >= 0\n"); return -1; }
    }
    if (t->Ttr < 10 || t->Tte < 2 || t->hz < 1) { fprintf(stderr, "train, test or horizon too small\n"); return -1; }
    return 0;
}

int mg_task_series(mg_task *t, uint64_t task_seed)
{
    hr_rng tg = {task_seed};
    t->x_hist = t->x_lo + (t->x_hi - t->x_lo) * hr_unif(&tg);
    t->len = t->wash + t->Ttr + t->wash + t->Tte + t->hz;
    t->x = malloc(sizeof(double) * t->len);
    const mg_params mp = MG_STANDARD;
    if (!t->x || mg_generate(&mp, t->x_hist, t->mg_h, t->discard, t->len, t->x)) {
        fprintf(stderr, "series failed\n");
        return -1;
    }
    t->u_tr = t->x;
    t->y_tr = t->x + t->wash + t->hz;
    t->u_te = t->x + t->wash + t->Ttr;
    t->y_te = t->x + t->wash + t->Ttr + t->wash + t->hz;
    return 0;
}

void mg_task_free(mg_task *t)
{
    free(t->x);
    t->x = NULL;
}

void mg_task_json(FILE *f, const mg_task *t)
{
    fprintf(f, "\"mg\": {\"a\": 0.2, \"b\": 0.1, \"tau\": 17, \"p\": 10, \"h\": %g, \"discard\": %zu,"
               " \"x_hist\": %.17g},\n", t->mg_h, t->discard, t->x_hist);
    fprintf(f, "  \"lengths\": {\"washout\": %zu, \"train\": %zu, \"test\": %zu, \"horizon\": %zu}",
            t->wash, t->Ttr, t->Tte, t->hz);
}
