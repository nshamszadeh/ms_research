/* Allocation-failure leak check for spires_reservoir_create (A1 review).
 *
 * Links with --wrap so every malloc/calloc/realloc/free inside libspires.a goes
 * through the wrappers below (calls made inside shared libraries such as
 * OpenBLAS are not wrapped). For k = 1, 2, ... the k-th allocation during
 * spires_reservoir_create returns NULL. A failed create must leave no block
 * allocated by SPIRES behind; a successful one is destroyed and must also
 * leave none. The loop ends at the first k past the last allocation.
 *
 * Three outcomes are counted separately:
 *   leak    blocks left allocated (the only outcome that fails this test)
 *   silent  create returned SPIRES_OK although an allocation failed
 *           (pre-existing in SPIRES, reported only)
 *   exit    SPIRES itself called exit() or crashed (pre-existing, reported only)
 * Each leak or silent point is printed with the failing allocation index and
 * the call address. Set ALLOC_TRACE=1 to print every handled point as
 * "TRACE <tag> <k> <address> <status> <blocks left>"; with -no-pie the
 * addresses map to lines with addr2line -e t_alloc.
 *
 * Build and run from this folder:
 *   S=../../../../../spires-rl-1.0
 *   gcc -O0 -g -no-pie -std=c11 -I$S/include t_alloc_failure.c $S/lib/libspires.a \
 *       -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free \
 *       -fopenmp -lopenblas -llapacke -lm -o t_alloc && ./t_alloc
 */
#define _DEFAULT_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "spires.h"

void *__real_malloc(size_t);
void *__real_calloc(size_t, size_t);
void *__real_realloc(void *, size_t);
void  __real_free(void *);

/* Live-block table: open addressing on the pointer value. */
#define CAP (1u << 20)
static void *live[CAP];
static long n_live = 0;
static int tracking = 0;
static long counter = 0, fail_at = -1;
static void *fail_site = NULL;

static size_t slot(void *p) { return ((uintptr_t)p >> 4) * 2654435761u & (CAP - 1); }
static void add(void *p) {
    if (!tracking || !p) return;
    size_t i = slot(p);
    while (live[i]) i = (i + 1) & (CAP - 1);
    live[i] = p; n_live++;
}
static void del(void *p) {
    if (!tracking || !p) return;
    size_t i = slot(p);
    for (size_t probes = 0; probes < CAP; probes++, i = (i + 1) & (CAP - 1)) {
        if (live[i] == p) {
            /* backward-shift deletion keeps probe chains intact */
            live[i] = NULL; n_live--;
            size_t j = (i + 1) & (CAP - 1);
            while (live[j]) {
                void *q = live[j]; live[j] = NULL; n_live--;
                size_t k = slot(q);
                while (live[k]) k = (k + 1) & (CAP - 1);
                live[k] = q; n_live++;
                j = (j + 1) & (CAP - 1);
            }
            return;
        }
        if (!live[i]) return;   /* not ours (allocated before tracking) */
    }
}
static int should_fail(void *site) {
    if (!tracking) return 0;
    if (++counter == fail_at) { fail_site = site; return 1; }
    return 0;
}

void *__wrap_malloc(size_t n) {
    if (should_fail(__builtin_return_address(0))) return NULL;
    void *p = __real_malloc(n); add(p); return p;
}
void *__wrap_calloc(size_t a, size_t b) {
    if (should_fail(__builtin_return_address(0))) return NULL;
    void *p = __real_calloc(a, b); add(p); return p;
}
void *__wrap_realloc(void *old, size_t n) {
    if (should_fail(__builtin_return_address(0))) return NULL;   /* old stays valid */
    void *p = __real_realloc(old, n);
    if (p) { del(old); add(p); }
    return p;
}
void __wrap_free(void *p) { del(p); __real_free(p); }

static double params[8] = {1.0, 0.0, 0.0, 10.0, 0.5, 65.0, 0.05, 0.0};

static int run(spires_neuron_type type, spires_synapse_backend backend, const char *tag)
{
    spires_reservoir_config cfg = {0};
    cfg.num_neurons = 8; cfg.num_inputs = 2; cfg.num_outputs = 1;
    cfg.spectral_radius = 0.9; cfg.ei_ratio = 0.5; cfg.input_strength = 0.5;
    cfg.connectivity = 0.3; cfg.dt = 1.0;
    cfg.connectivity_type = SPIRES_CONN_RANDOM; cfg.neuron_type = type;
    cfg.synapse_backend = backend;
    cfg.neuron_params = params; cfg.seed = 3;

    /* Each failure point runs in a child, because some SPIRES allocation
       failures call exit() instead of returning. Child exit codes:
       0 = failure handled, nothing leaked; 10 = no allocation was failed
       (k is past the last one); 20 = leaked; 30 = create returned OK despite
       the failure; anything else = SPIRES exited (or crashed) itself. */
    int leaks = 0, silent = 0, exits = 0;
    long k;
    for (k = 1;; k++) {
        fflush(stdout);
        pid_t pid = fork();
        if (pid == 0) {
            fail_at = k; counter = 0; fail_site = NULL; n_live = 0; tracking = 1;
            spires_reservoir *r = NULL;
            spires_status st = spires_reservoir_create(&cfg, &r);
            if (st == SPIRES_OK) spires_reservoir_destroy(r);
            tracking = 0;
            if (!fail_site) _exit(n_live ? 20 : 10);
            if (getenv("ALLOC_TRACE")) { printf("TRACE %s %ld %p %d %ld\n", tag, k, fail_site, (int)st, n_live); fflush(stdout); }
            if (n_live) {
                printf("  %s: allocation %ld failed (call at %p), create returned %d, %ld block(s) leaked\n",
                       tag, k, fail_site, (int)st, n_live);
                fflush(stdout);
                _exit(20);
            }
            if (st == SPIRES_OK) {
                if (getenv("ALLOC_VERBOSE")) {
                    printf("  %s: allocation %ld failed (call at %p) but create returned OK\n", tag, k, fail_site);
                    fflush(stdout);
                }
                _exit(30);
            }
            _exit(0);
        }
        int status = 0;
        waitpid(pid, &status, 0);
        int code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
        if (code == 10) break;
        if (code == 20) leaks++;
        else if (code == 30) silent++;
        else if (code != 0) {
            exits++;
            if (getenv("ALLOC_VERBOSE"))
                printf("  %s: allocation %ld: SPIRES terminated the process (status %d)\n", tag, k, code);
        }
    }
    printf("%s: %ld allocation points; leak %d, handled %ld, silent %d, exit %d\n",
           tag, k - 1, leaks, (k - 1) - leaks - silent - exits, silent, exits);
    return leaks;
}

int main(void)
{
    int leaks = 0;
    leaks += run(SPIRES_NEURON_FLIF_GL, SPIRES_SYNAPSE_SPARSE, "FLIF_GL sparse");
    leaks += run(SPIRES_NEURON_FLIF_GL, SPIRES_SYNAPSE_DENSE, "FLIF_GL dense");
    leaks += run(SPIRES_NEURON_FLIF_GL_LINEAR, SPIRES_SYNAPSE_SPARSE, "FLIF_GL_LINEAR sparse");
    leaks += run(SPIRES_NEURON_LIF_DISCRETE, SPIRES_SYNAPSE_SPARSE, "LIF_DISCRETE sparse");
    printf(leaks ? "alloc-failure: %d leaking failure point(s)\n" : "alloc-failure: no leaks\n", leaks);
    return leaks != 0;
}
