/* Mackey-Glass task setup shared by mg_run (performance under faults) and
 * mg_op2 (operating point), so both use the same series and segments.
 *
 * Config keys (besides the reservoir's, harness.h): washout (default
 * max(5L, 5000)), train (20000; 10000 before 2026-12-27), test (5000),
 * horizon (6), lambda (auto),
 * input_encoding (tanh_shift), mg_h (0.01), mg_discard (1000),
 * mg_x_lo (0.5), mg_x_hi (1.3), fault_fracs (comma list, default "0"),
 * readout_input (0).
 *
 * Series: pre-history x_hist ~ U[mg_x_lo, mg_x_hi] from the task stream,
 * step mg_h, the first mg_discard time units dropped, one sample per time
 * unit. Layout: [washout | train | washout | test] plus `horizon` samples.
 * Input u_n = tanh(x_n - 1) (input_encoding = tanh_shift; Jaeger 2001,
 * GMD Report 148, Sec. 6.1) or u_n = x_n (raw); target y_n = x_{n+horizon},
 * never transformed. User decisions 2026-12-17: tanh_shift, horizon 6
 * (DEBT.md TD5).
 */
#ifndef MG_TASK_H
#define MG_TASK_H

#include <stddef.h>
#include <stdint.h>
#include "harness.h"

#define MG_MAXF 32

typedef struct {
    size_t wash, Ttr, Tte, hz;
    const char *lam_s;            /* "auto" or a number */
    int lam_auto;
    double lam_fixed;
    int with_u;                   /* readout_input */
    int enc_tanh;                 /* input_encoding: 1 tanh_shift, 0 raw */
    double fr[MG_MAXF];
    int nf;
    double mg_h, x_lo, x_hi, x_hist;
    size_t discard;
    double *x;                    /* the series, length len */
    double *u;                    /* the encoded input, length len */
    size_t len;
    const double *u_tr, *y_tr, *u_te, *y_te;   /* segment starts (u in u, y in x) */
} mg_task;

/* Reads the task keys (marking them used). Returns 0 or -1 with a message. */
int mg_task_read(hr_kv *kv, const hr_config *c, mg_task *t);
/* Generates the series from the task stream seed and sets the segment
 * pointers. Returns 0 or -1. */
int mg_task_series(mg_task *t, uint64_t task_seed);
void mg_task_free(mg_task *t);
/* Reset, run `wash` steps from u, then `T` steps recording post-reset V (D11)
 * into row n of X (row stride F). If F = N + 1, the last column is the input
 * u_n. If counts is not NULL, adds each neuron's spikes over the T recorded
 * steps. Returns 0 or -1. Used by mg_run and the TD7 ridge check. */
int mg_run_segment(hr_res *h, const double *u, size_t wash, size_t T, double *X, size_t F,
                   double *counts);
/* Writes "mg": {...} and "lengths": {...} (no trailing comma). */
void mg_task_json(FILE *f, const mg_task *t);

#endif
