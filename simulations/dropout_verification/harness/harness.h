/* Simulation harness for the dropout experiments (simulation_plan.md §5, §7).
 *
 * Rules it enforces (plan §3.3 and HANDOFF.md):
 *   - every run builds a fresh reservoir from (config, seed) and destroys it at
 *     the end; it hashes W and W_in right after construction (pitfall 11);
 *   - V_rest = 0 and dt = 1 always; neither is a config key (§5.1, §5.8);
 *   - the fault system is created right after construction (pitfall 6), and
 *     faults follow one permutation per seed, by chosen index (§5.4); nothing
 *     is ever restored;
 *   - spires_step always gets a vector, never NULL (bug B1);
 *   - the neuron parameter array lives as long as the reservoir (bug B10);
 *   - readouts are trained here, never with spires_train_ridge (pitfall 3).
 */
#ifndef HARNESS_H
#define HARNESS_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "spires.h"

/* ---------- random streams (plan §5.5) ---------- */

/* splitmix64 generator */
typedef struct { uint64_t s; } hr_rng;
uint64_t hr_next(hr_rng *g);
double   hr_unif(hr_rng *g);                 /* [0, 1), 53 bits */

/* Independent stream seed derived from the run seed and a salt, e.g.
 * "weights", "task", "fault". */
uint64_t hr_stream(uint64_t seed, const char *salt);

/* FNV-1a 64-bit, continuing from h (start with HR_FNV0). */
#define HR_FNV0 0xCBF29CE484222325ull
uint64_t hr_fnv(uint64_t h, const void *p, size_t n);

/* ---------- key = value config files ---------- */

#define HR_MAX_KEYS 64
typedef struct {
    int n;
    char key[HR_MAX_KEYS][48];
    char val[HR_MAX_KEYS][208];
    int used[HR_MAX_KEYS];
} hr_kv;

/* Reads "key = value" lines; '#' starts a comment. Returns 0 or -1 (message on
 * stderr). Duplicate keys are an error. */
int hr_kv_load(const char *path, hr_kv *kv);
/* Lookups mark the key used. Missing key: the default (or, for *_req, an
 * error message and -1). */
const char *hr_kv_str(hr_kv *kv, const char *key, const char *def);
double      hr_kv_num(hr_kv *kv, const char *key, double def);
int         hr_kv_num_req(hr_kv *kv, const char *key, double *out);
/* -1 and a message for every key never looked up (catches typos). */
int hr_kv_check_unused(const hr_kv *kv, const char *path);

/* ---------- reservoir configuration ---------- */

typedef struct {
    spires_neuron_type neuron;   /* FLIF_GL or FLIF_GL_LINEAR */
    size_t N, num_inputs;
    int    L;                    /* GL history length; T_mem = L + 1 */
    double alpha, tau_m, V_th, V_reset, bias, t_ref;
    double spectral_radius, input_strength, connectivity, ei_ratio;
} hr_config;

/* Reads the reservoir keys from kv: neuron (flif_gl | flif_gl_linear), N,
 * num_inputs, L, alpha, tau_m, V_th, V_reset, bias, t_ref, spectral_radius,
 * input_strength, connectivity, ei_ratio. alpha, bias, spectral_radius and
 * input_strength are required; the others default to the plan's baseline
 * (§5.1: N 400, L 1024, tau_m 10, V_th 1, V_reset 0, t_ref 0, p 0.1, ei 0.5). */
int hr_config_read(hr_kv *kv, hr_config *c);
void hr_config_json(FILE *f, const hr_config *c);
/* SPIRES's 8-slot GL parameter array for c, with V_rest = 0:
 * [V_th, V_reset, V_rest, tau_m, alpha, T_mem = L + 1, bias, t_ref]. */
void hr_neuron_params(const hr_config *c, double p[8]);
/* G_DC = (1/tau_m + eps_L)^-1 with eps_L = sum_{k=0}^{L} c_k(alpha) (dt = 1);
 * eps_L is returned through eps if not NULL. */
double hr_gdc(const hr_config *c, double *eps);

/* ---------- reservoir handle ---------- */

typedef struct {
    spires_reservoir *r;
    spires_fault_system *fs;
    double *params;              /* owned; SPIRES keeps this pointer (B10) */
    size_t N, num_inputs;
    uint64_t hash;               /* FNV-1a of W then raw W_in, at construction */
    size_t n_failed;             /* faults applied so far, from the permutation */
    double *zero;                /* zero input vector (B1) */
} hr_res;

/* Fresh reservoir from (config, weight seed), with its fault system (CLAMP_LOW)
 * and hash. Returns 0 or -1. */
int  hr_build(const hr_config *c, uint64_t weight_seed, hr_res *h);
void hr_destroy(hr_res *h);
/* spires_step with u, or with zeros if u is NULL. */
int  hr_step(hr_res *h, const double *u);

/* Fault permutation for one seed: a uniformly random order of 0..N-1. */
void hr_permutation(uint64_t fault_seed, size_t N, uint32_t *perm);
/* round(f N), the size of the dropped set at fraction f. */
size_t hr_nfail(double f, size_t N);
/* Faults perm[h->n_failed .. k-1], so that exactly the first k neurons of the
 * permutation are failed (nested sets, plan §5.4). k must not decrease. */
int hr_fault_upto(hr_res *h, const uint32_t *perm, size_t k);

/* ---------- readout ---------- */

/* Ridge regression with an unpenalized bias: centres the T x F features X and
 * the T x K targets Y (row-major), solves (Xc'Xc + lambda I) W = Xc'Yc and sets
 * b = mean(Y) - mean(X) W. W is F x K, row-major. Returns 0 or -1. */
int hr_ridge(const double *X, size_t T, size_t F, const double *Y, size_t K,
             double lambda, double *W, double *b);
/* out (T x K) = X W + b */
void hr_predict(const double *X, size_t T, size_t F, const double *W, const double *b,
                size_t K, double *out);
/* experiment_metrics.tex: sqrt(mean (p - y)^2) / std(y), std over the same
 * window with the 1/T normalization. */
double hr_nrmse(const double *pred, const double *y, size_t T);

/* ---------- run metadata ---------- */

/* Writes "meta": {...} (no trailing comma): host, CPU, UTC time, git commits
 * and dirty flags of SPIRES and ms_research and the compiler flags (from the
 * Makefile), and the thread environment. */
void hr_json_meta(FILE *f);
double hr_wall(void);   /* seconds, monotonic */

#endif
