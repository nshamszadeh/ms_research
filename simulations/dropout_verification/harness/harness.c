/* Simulation harness; see harness.h. */
#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <cblas.h>
#include <ctype.h>
#include <lapacke.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifndef HR_SPIRES_COMMIT
#define HR_SPIRES_COMMIT "unknown"
#endif
#ifndef HR_SPIRES_DIRTY
#define HR_SPIRES_DIRTY "unknown"
#endif
#ifndef HR_MSR_COMMIT
#define HR_MSR_COMMIT "unknown"
#endif
#ifndef HR_MSR_DIRTY
#define HR_MSR_DIRTY "unknown"
#endif
#ifndef HR_CFLAGS
#define HR_CFLAGS "unknown"
#endif
#ifndef HR_SPIRES_DIFF
#define HR_SPIRES_DIFF "unknown"
#endif
#ifndef HR_SPIRES_LIB_SHA
#define HR_SPIRES_LIB_SHA "unknown"
#endif
#ifndef HR_SRC_SHA
#define HR_SRC_SHA "unknown"
#endif

/* ---------- random streams ---------- */

uint64_t hr_next(hr_rng *g)
{
    uint64_t z = (g->s += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

double hr_unif(hr_rng *g) { return (hr_next(g) >> 11) * 0x1.0p-53; }

uint64_t hr_fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = p;
    for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 0x100000001B3ull; }
    return h;
}

uint64_t hr_stream(uint64_t seed, const char *salt)
{
    hr_rng g = {seed ^ hr_fnv(HR_FNV0, salt, strlen(salt))};
    hr_next(&g);
    return hr_next(&g);
}

/* ---------- key = value config files ---------- */

static char *trim(char *s)
{
    while (isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}

int hr_kv_load(const char *path, hr_kv *kv)
{
    memset(kv, 0, sizeof *kv);
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return -1; }
    char line[512];
    int ln = 0;
    while (fgets(line, sizeof line, f)) {
        ln++;
        char *h = strchr(line, '#');
        if (h) *h = 0;
        char *s = trim(line);
        if (!*s) continue;
        char *eq = strchr(s, '=');
        if (!eq) { fprintf(stderr, "%s:%d: expected key = value\n", path, ln); fclose(f); return -1; }
        *eq = 0;
        char *k = trim(s), *v = trim(eq + 1);
        if (kv->n == HR_MAX_KEYS || strlen(k) >= sizeof kv->key[0] || strlen(v) >= sizeof kv->val[0]) {
            fprintf(stderr, "%s:%d: too many keys or too long\n", path, ln); fclose(f); return -1;
        }
        for (int i = 0; i < kv->n; i++)
            if (!strcmp(kv->key[i], k)) { fprintf(stderr, "%s:%d: duplicate key %s\n", path, ln, k); fclose(f); return -1; }
        strcpy(kv->key[kv->n], k);
        strcpy(kv->val[kv->n], v);
        kv->n++;
    }
    fclose(f);
    return 0;
}

static int find(hr_kv *kv, const char *key)
{
    for (int i = 0; i < kv->n; i++)
        if (!strcmp(kv->key[i], key)) { kv->used[i] = 1; return i; }
    return -1;
}

const char *hr_kv_str(hr_kv *kv, const char *key, const char *def)
{
    int i = find(kv, key);
    return i < 0 ? def : kv->val[i];
}

static int parse_num(const char *key, const char *s, double *out)
{
    char *end;
    double v = strtod(s, &end);
    if (end == s || *trim(end) != 0 || !isfinite(v)) {
        fprintf(stderr, "config: %s = '%s' is not a number\n", key, s);
        return -1;
    }
    *out = v;
    return 0;
}

double hr_kv_num(hr_kv *kv, const char *key, double def)
{
    int i = find(kv, key);
    double v = def;
    if (i >= 0 && parse_num(key, kv->val[i], &v)) exit(2);
    return v;
}

int hr_kv_num_req(hr_kv *kv, const char *key, double *out)
{
    int i = find(kv, key);
    if (i < 0) { fprintf(stderr, "config: required key %s missing\n", key); return -1; }
    return parse_num(key, kv->val[i], out);
}

int hr_kv_check_unused(const hr_kv *kv, const char *path)
{
    int bad = 0;
    for (int i = 0; i < kv->n; i++)
        if (!kv->used[i]) { fprintf(stderr, "%s: unknown key %s\n", path, kv->key[i]); bad = 1; }
    return bad ? -1 : 0;
}

/* ---------- reservoir configuration ---------- */

int hr_config_read(hr_kv *kv, hr_config *c)
{
    memset(c, 0, sizeof *c);
    const char *n = hr_kv_str(kv, "neuron", "flif_gl");
    if (!strcmp(n, "flif_gl")) c->neuron = SPIRES_NEURON_FLIF_GL;
    else if (!strcmp(n, "flif_gl_linear")) c->neuron = SPIRES_NEURON_FLIF_GL_LINEAR;
    else { fprintf(stderr, "config: neuron = %s (flif_gl | flif_gl_linear)\n", n); return -1; }
    c->N = (size_t)hr_kv_num(kv, "N", 400);
    c->num_inputs = (size_t)hr_kv_num(kv, "num_inputs", 1);
    c->L = (int)hr_kv_num(kv, "L", 1024);
    c->tau_m = hr_kv_num(kv, "tau_m", 10.0);
    c->V_th = hr_kv_num(kv, "V_th", 1.0);
    c->V_reset = hr_kv_num(kv, "V_reset", 0.0);
    c->t_ref = hr_kv_num(kv, "t_ref", 0.0);
    c->connectivity = hr_kv_num(kv, "connectivity", 0.1);
    c->ei_ratio = hr_kv_num(kv, "ei_ratio", 0.5);
    if (hr_kv_num_req(kv, "alpha", &c->alpha) || hr_kv_num_req(kv, "bias", &c->bias)
        || hr_kv_num_req(kv, "spectral_radius", &c->spectral_radius)
        || hr_kv_num_req(kv, "input_strength", &c->input_strength))
        return -1;
    if (c->N < 1 || c->num_inputs < 1 || c->L < 1 || c->L + 1 > 20000
        || !(c->alpha > 0 && c->alpha <= 1) || !(c->tau_m > 0)) {
        fprintf(stderr, "config: N, num_inputs, L (1..19999), alpha (0, 1] or tau_m out of range\n");
        return -1;
    }
    return 0;
}

void hr_config_json(FILE *f, const hr_config *c)
{
    fprintf(f, "\"reservoir\": {\"neuron\": \"%s\", \"N\": %zu, \"num_inputs\": %zu, \"L\": %d,"
               " \"alpha\": %.17g, \"tau_m\": %.17g, \"V_th\": %.17g, \"V_reset\": %.17g,"
               " \"V_rest\": 0, \"dt\": 1, \"bias\": %.17g, \"t_ref\": %.17g,"
               " \"spectral_radius\": %.17g, \"input_strength\": %.17g,"
               " \"connectivity\": %.17g, \"ei_ratio\": %.17g, \"conn_type\": \"random\","
               " \"synapse\": \"simple\", \"backend\": \"sparse\"}",
            c->neuron == SPIRES_NEURON_FLIF_GL ? "flif_gl" : "flif_gl_linear", c->N, c->num_inputs,
            c->L, c->alpha, c->tau_m, c->V_th, c->V_reset, c->bias, c->t_ref, c->spectral_radius,
            c->input_strength, c->connectivity, c->ei_ratio);
}

void hr_neuron_params(const hr_config *c, double p[8])
{
    const double q[8] = {c->V_th, c->V_reset, 0.0, c->tau_m, c->alpha, (double)(c->L + 1), c->bias, c->t_ref};
    memcpy(p, q, sizeof q);
}

double hr_gdc(const hr_config *c, double *eps)
{
    double ck = 1.0, e = 1.0;
    for (int k = 1; k <= c->L; k++) { ck *= 1.0 - (c->alpha + 1.0) / k; e += ck; }
    if (eps) *eps = e;
    return 1.0 / (1.0 / c->tau_m + e);
}

/* ---------- reservoir handle ---------- */

int hr_build(const hr_config *c, uint64_t weight_seed, hr_res *h)
{
    memset(h, 0, sizeof *h);
    h->params = malloc(8 * sizeof(double));
    h->zero = calloc(c->num_inputs, sizeof(double));
    double *W = malloc(sizeof(double) * c->N * c->N);
    double *Win = malloc(sizeof(double) * c->N * c->num_inputs);
    if (!h->params || !h->zero || !W || !Win) goto fail;
    hr_neuron_params(c, h->params);

    spires_reservoir_config cfg = {0};
    cfg.num_neurons = c->N; cfg.num_inputs = c->num_inputs; cfg.num_outputs = 1;
    cfg.spectral_radius = c->spectral_radius; cfg.ei_ratio = c->ei_ratio;
    cfg.input_strength = c->input_strength; cfg.connectivity = c->connectivity; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = c->neuron;
    cfg.neuron_params = h->params; cfg.seed = weight_seed;
    if (spires_reservoir_create(&cfg, &h->r) != SPIRES_OK || !h->r) goto fail;
    /* Pitfall 6: the fault system snapshots W, so create it now. */
    if (spires_create_fault_system(h->r, SPIRES_FAULT_CLAMP_LOW, 1u, 0.0, &h->fs) != SPIRES_OK) goto fail;
    if (spires_read_weights(h->r, W) != SPIRES_OK
        || spires_read_input_weights(h->r, Win, sizeof(double) * c->N * c->num_inputs) != SPIRES_OK)
        goto fail;
    h->hash = hr_fnv(hr_fnv(HR_FNV0, W, sizeof(double) * c->N * c->N), Win,
                     sizeof(double) * c->N * c->num_inputs);
    h->shape_hash = HR_FNV0;
    for (size_t m = 0; m < c->N * c->N; m++) {
        const signed char sg = (signed char)((W[m] > 0) - (W[m] < 0));
        h->shape_hash = hr_fnv(h->shape_hash, &sg, 1);
    }
    h->shape_hash = hr_fnv(h->shape_hash, Win, sizeof(double) * c->N * c->num_inputs);
    h->N = c->N;
    h->num_inputs = c->num_inputs;
    free(W);
    free(Win);
    return 0;
fail:
    fprintf(stderr, "hr_build failed\n");
    free(W);
    free(Win);
    hr_destroy(h);
    return -1;
}

void hr_destroy(hr_res *h)
{
    if (h->fs) spires_destroy_fault_system(h->fs);
    if (h->r) spires_reservoir_destroy(h->r);
    free(h->params);   /* only after the reservoir is gone (B10) */
    free(h->zero);
    memset(h, 0, sizeof *h);
}

int hr_step(hr_res *h, const double *u)
{
    return spires_step(h->r, u ? u : h->zero) == SPIRES_OK ? 0 : -1;
}

void hr_permutation(uint64_t fault_seed, size_t N, uint32_t *perm)
{
    hr_rng g = {fault_seed};
    for (size_t j = 0; j < N; j++) perm[j] = (uint32_t)j;
    for (size_t j = N - 1; j > 0; j--) {          /* Fisher-Yates */
        size_t k = (size_t)(hr_next(&g) % (uint64_t)(j + 1));
        uint32_t t = perm[j]; perm[j] = perm[k]; perm[k] = t;
    }
}

size_t hr_nfail(double f, size_t N) { return (size_t)lround(f * (double)N); }

int hr_fault_upto(hr_res *h, const uint32_t *perm, size_t k)
{
    if (k < h->n_failed || k > h->N) return -1;
    for (size_t m = h->n_failed; m < k; m++)
        if (spires_fault_neuron(h->r, h->fs, perm[m]) != SPIRES_OK) return -1;
    h->n_failed = k;
    return 0;
}

/* ---------- readout ---------- */

/* By SVD of the centred features, Xc = U diag(s) V' (thin, r = min(T, F)):
 * W = V diag(s / (s^2 + lambda)) U' Yc. Unlike the normal equations
 * (Xc'Xc + lambda I) W = Xc'Yc, this does not square the condition number of
 * Xc; with the normal equations, Cholesky refused lambda <= 1e-12 and lost
 * accuracy up to 1e-9 on the linear control's nearly low-rank features
 * (DEBT.md TD7, RESULTS.md). One SVD serves every lambda. */
int hr_ridge_path(const double *X, size_t T, size_t F, const double *Y, size_t K,
                  const double *lambdas, size_t nl, double *W, double *b)
{
    if (T < 2 || F < 1 || K < 1 || nl < 1) return -1;
    for (size_t l = 0; l < nl; l++)
        if (!(lambdas[l] >= 0) || !isfinite(lambdas[l])) return -1;
    const size_t r = T < F ? T : F;
    double *mx = calloc(F, sizeof(double)), *my = calloc(K, sizeof(double));
    double *Xc = malloc(sizeof(double) * T * F), *Yc = malloc(sizeof(double) * T * K);
    double *s = malloc(sizeof(double) * r), *U = malloc(sizeof(double) * T * r);
    double *Vt = malloc(sizeof(double) * r * F), *UtY = malloc(sizeof(double) * r * K);
    double *D = malloc(sizeof(double) * r * K);
    int rc = -1;
    if (!mx || !my || !Xc || !Yc || !s || !U || !Vt || !UtY || !D) goto out;
    for (size_t t = 0; t < T; t++) {
        for (size_t j = 0; j < F; j++) mx[j] += X[t * F + j];
        for (size_t k = 0; k < K; k++) my[k] += Y[t * K + k];
    }
    for (size_t j = 0; j < F; j++) mx[j] /= (double)T;
    for (size_t k = 0; k < K; k++) my[k] /= (double)T;
    for (size_t t = 0; t < T; t++) {
        for (size_t j = 0; j < F; j++) Xc[t * F + j] = X[t * F + j] - mx[j];
        for (size_t k = 0; k < K; k++) Yc[t * K + k] = Y[t * K + k] - my[k];
    }
    if (LAPACKE_dgesdd(LAPACK_ROW_MAJOR, 'S', (lapack_int)T, (lapack_int)F, Xc, (lapack_int)F, s, U,
                       (lapack_int)r, Vt, (lapack_int)F) != 0)
        goto out;
    /* UtY = U' Yc */
    cblas_dgemm(CblasRowMajor, CblasTrans, CblasNoTrans, (int)r, (int)K, (int)T, 1.0, U, (int)r,
                Yc, (int)K, 0.0, UtY, (int)K);
    /* Singular values below max(T, F) eps s_max are rounding noise (numpy's
     * pinv and matrix_rank rule) and count as zero, for every lambda: the
     * exact ridge solution gives a truly null direction weight 0, whereas
     * s / (s^2 + lambda) ~ s / lambda on a noise value s is not small at tiny
     * lambda. Such directions come from all-zero columns (silent or failed
     * neurons) and nearly low-rank features; spurious weight on them is
     * invisible fault-free but acts when faults wake a silent neuron.
     * At lambda = 0 this gives the minimum-norm least-squares solution. */
    const double cut = (double)(T > F ? T : F) * 2.220446049250313e-16 * s[0];
    for (size_t l = 0; l < nl; l++) {
        const double lam = lambdas[l];
        double *Wl = W + l * F * K, *bl = b + l * K;
        for (size_t i = 0; i < r; i++) {
            const double di = !(s[i] > cut) ? 0.0 : lam > 0 ? s[i] / (s[i] * s[i] + lam) : 1.0 / s[i];
            for (size_t k = 0; k < K; k++) D[i * K + k] = di * UtY[i * K + k];
        }
        /* W = V D = Vt' D */
        cblas_dgemm(CblasRowMajor, CblasTrans, CblasNoTrans, (int)F, (int)K, (int)r, 1.0, Vt, (int)F,
                    D, (int)K, 0.0, Wl, (int)K);
        for (size_t k = 0; k < K; k++) {
            double v = my[k];
            for (size_t j = 0; j < F; j++) v -= mx[j] * Wl[j * K + k];
            bl[k] = v;
        }
    }
    rc = 0;
out:
    free(mx); free(my); free(Xc); free(Yc); free(s); free(U); free(Vt); free(UtY); free(D);
    return rc;
}

int hr_ridge(const double *X, size_t T, size_t F, const double *Y, size_t K,
             double lambda, double *W, double *b)
{
    return hr_ridge_path(X, T, F, Y, K, &lambda, 1, W, b);
}

void hr_predict(const double *X, size_t T, size_t F, const double *W, const double *b,
                size_t K, double *out)
{
    for (size_t t = 0; t < T; t++)
        for (size_t k = 0; k < K; k++) out[t * K + k] = b[k];
    cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, (int)T, (int)K, (int)F, 1.0, X, (int)F,
                W, (int)K, 1.0, out, (int)K);
}

double hr_nrmse(const double *pred, const double *y, size_t T)
{
    double m = 0.0, se = 0.0, v = 0.0;
    for (size_t t = 0; t < T; t++) m += y[t];
    m /= (double)T;
    for (size_t t = 0; t < T; t++) {
        se += (pred[t] - y[t]) * (pred[t] - y[t]);
        v += (y[t] - m) * (y[t] - m);
    }
    return sqrt(se / (double)T) / sqrt(v / (double)T);
}

/* ---------- run metadata ---------- */

static void json_str(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', f);
        if ((unsigned char)*s >= 0x20) fputc(*s, f);
    }
    fputc('"', f);
}

void hr_json_meta(FILE *f)
{
    char host[256] = "unknown", cpu[256] = "unknown", when[64];
    gethostname(host, sizeof host - 1);
    FILE *ci = fopen("/proc/cpuinfo", "r");
    if (ci) {
        char line[512];
        while (fgets(line, sizeof line, ci))
            if (!strncmp(line, "model name", 10)) {
                char *c = strchr(line, ':');
                if (c) { snprintf(cpu, sizeof cpu, "%s", trim(c + 1)); }
                break;
            }
        fclose(ci);
    }
    time_t now = time(NULL);
    strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));
    const char *omp = getenv("OMP_NUM_THREADS"), *obl = getenv("OPENBLAS_NUM_THREADS");
    fprintf(f, "\"meta\": {\"host\": ");
    json_str(f, host);
    fprintf(f, ", \"cpu\": ");
    json_str(f, cpu);
    fprintf(f, ", \"utc\": \"%s\", \"spires_commit\": \"%s\", \"spires_dirty\": \"%s\","
               " \"spires_diff_sha\": \"%s\", \"spires_lib_sha\": \"%s\","
               " \"ms_research_commit\": \"%s\", \"ms_research_dirty\": \"%s\", \"src_sha\": \"%s\","
               " \"cflags\": ",
            when, HR_SPIRES_COMMIT, HR_SPIRES_DIRTY, HR_SPIRES_DIFF, HR_SPIRES_LIB_SHA,
            HR_MSR_COMMIT, HR_MSR_DIRTY, HR_SRC_SHA);
    json_str(f, HR_CFLAGS);
    fprintf(f, ", \"OMP_NUM_THREADS\": ");
    json_str(f, omp ? omp : "unset");
    fprintf(f, ", \"OPENBLAS_NUM_THREADS\": ");
    json_str(f, obl ? obl : "unset");
    fprintf(f, "}");
}

double hr_wall(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + 1e-9 * ts.tv_nsec;
}
