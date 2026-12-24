/* FP1 (simulation_plan.md, Phase 0): the fault protocol, harness level.
 *
 *   FP1a  hr_permutation: a permutation of 0..N-1; the same seed gives the same
 *         order, different seeds different orders
 *   FP1b  nested sets: after hr_fault_upto(round(f N)) for f = 0.05..0.40, the
 *         failed set read back from SPIRES (rows and columns of W zero) is
 *         exactly the first k of the permutation, so S(f) is inside S(f');
 *         every surviving weight is bitwise unchanged
 *   FP1c  faults persist across spires_reservoir_reset: W unchanged by the
 *         reset; over 300 steps after it, failed neurons read V = 0, spike 0,
 *         output 0 and input current NaN; survivors read finite values
 *   FP1d  refusals: hr_fault_upto with a smaller k, and faulting an already
 *         failed neuron, are errors
 *   FP1e  hash: two builds from the same (config, seed) have equal hashes;
 *         another seed gives a different hash; another alpha with the same
 *         seed gives the same W (reported: this is what pairs orders)
 *   FP1i  pairing after calibration (DEBT.md TD8): another alpha with another
 *         spectral_radius and input_strength, same seed, has W scaled by the
 *         ratio of spectral radii, raw W_in bitwise equal, a different full
 *         hash and an equal shape hash; another seed's shape hash differs
 *
 * The run-level part (the same pi_s for every alpha and for other task data;
 * different for another seed) is in run_fp1.sh, on mg_run's JSON.
 *
 * Usage: fp1_protocol      Build: make (in the folder root); run: ./run_fp1.sh
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"

enum { N = 400 };   /* an enum, not a macro: hr_config has a member N */
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("  FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static hr_config cfg(double alpha)
{
    hr_config c = {0};
    c.neuron = SPIRES_NEURON_FLIF_GL; c.N = N; c.num_inputs = 1; c.L = 64;
    c.alpha = alpha; c.tau_m = 10; c.V_th = 1; c.V_reset = 0; c.bias = 0.06; c.t_ref = 0;
    c.spectral_radius = 0.5; c.input_strength = 0.3; c.connectivity = 0.1; c.ei_ratio = 0.5;
    return c;
}

int main(void)
{
    static uint32_t p1[N], p1b[N], p2[N];
    static double W0[N * N], W[N * N], V[N], s[N], o[N], I[N];
    static char failed[N];

    /* FP1a */
    int okp = 1;
    for (uint64_t seed = 1; seed <= 5; seed++) {
        hr_permutation(hr_stream(seed, "fault"), N, p1);
        static char seen[N];
        memset(seen, 0, N);
        for (int j = 0; j < N; j++) { if (p1[j] >= N || seen[p1[j]]) okp = 0; else seen[p1[j]] = 1; }
    }
    hr_permutation(hr_stream(1, "fault"), N, p1);
    hr_permutation(hr_stream(1, "fault"), N, p1b);
    hr_permutation(hr_stream(2, "fault"), N, p2);
    int same = !memcmp(p1, p1b, sizeof p1), diff = !!memcmp(p1, p2, sizeof p1);
    CHECK(okp && same && diff, "FP1a permutation (valid %d, reproducible %d, seed-dependent %d)", okp, same, diff);
    printf("FP1a permutation: valid for 5 seeds, reproducible, seed-dependent  %s\n",
           okp && same && diff ? "pass" : "FAIL");
    CHECK(hr_stream(1, "fault") != hr_stream(1, "weights") && hr_stream(1, "task") != hr_stream(1, "weights"),
          "FP1a streams not distinct");

    /* FP1b, FP1c, FP1d on one reservoir */
    hr_config c = cfg(0.5);
    hr_res h;
    if (hr_build(&c, hr_stream(1, "weights"), &h)) return 1;
    spires_read_weights(h.r, W0);
    int b_ok = 1, b_untouched = 1;
    size_t prev = 0;
    for (int fi = 1; fi <= 8; fi++) {
        size_t k = hr_nfail(0.05 * fi, N);
        if (hr_fault_upto(&h, p1, k)) { b_ok = 0; break; }
        spires_read_weights(h.r, W);
        memset(failed, 0, N);
        for (size_t m = 0; m < k; m++) failed[p1[m]] = 1;
        for (int j = 0; j < N; j++) {
            int zr = 1, zc = 1;
            for (int q = 0; q < N; q++) { zr &= W[j * N + q] == 0.0; zc &= W[q * N + j] == 0.0; }
            if ((zr && zc) != failed[j]) b_ok = 0;
        }
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                if (!failed[i] && !failed[j] && memcmp(&W[i * N + j], &W0[i * N + j], sizeof(double)))
                    b_untouched = 0;
        if (k < prev) b_ok = 0;
        prev = k;
    }
    CHECK(b_ok && b_untouched, "FP1b nested sets (sets %d, survivors untouched %d)", b_ok, b_untouched);
    printf("FP1b nested sets f = 0.05..0.40 (k = 20..160): failed set = first k of pi, survivors bitwise"
           " unchanged  %s\n", b_ok && b_untouched ? "pass" : "FAIL");

    /* FP1c: reset, then step */
    static double Wr[N * N];
    spires_read_weights(h.r, W);
    int c_ok = spires_reservoir_reset(h.r) == SPIRES_OK;
    spires_read_weights(h.r, Wr);
    c_ok &= !memcmp(W, Wr, sizeof W);
    long bad_failed = 0, bad_surv = 0, spk = 0;
    hr_rng g = {99};
    for (int n = 0; n < 300; n++) {
        double u = 0.5 + 0.8 * hr_unif(&g);
        hr_step(&h, &u);
        spires_read_reservoir_state(h.r, V);
        spires_read_spike_state(h.r, s);
        spires_read_output_state(h.r, o);
        spires_read_input_currents(h.r, I, sizeof I);
        for (int j = 0; j < N; j++) {
            if (failed[j]) bad_failed += !(V[j] == 0.0 && s[j] == 0.0 && o[j] == 0.0 && isnan(I[j]));
            else { bad_surv += !(isfinite(V[j]) && isfinite(I[j])); spk += s[j] != 0.0; }
        }
    }
    c_ok &= bad_failed == 0 && bad_surv == 0 && spk > 0;
    CHECK(c_ok, "FP1c persistence across reset (failed-neuron violations %ld, survivor non-finite %ld, survivor spikes %ld)",
          bad_failed, bad_surv, spk);
    printf("FP1c faults persist across reset: W unchanged; 160 failed neurons read 0 (V, spike, output) and"
           " NaN input over 300 steps; survivors spiked %ld times  %s\n", spk, c_ok ? "pass" : "FAIL");

    /* FP1d */
    int d1 = hr_fault_upto(&h, p1, 100) == -1;
    int d2 = spires_fault_neuron(h.r, h.fs, p1[0]) != SPIRES_OK;
    CHECK(d1 && d2, "FP1d refusals (smaller k %d, refault %d)", d1, d2);
    printf("FP1d hr_fault_upto with a smaller k refused, re-faulting a failed neuron refused  %s\n",
           d1 && d2 ? "pass" : "FAIL");
    hr_destroy(&h);

    /* FP1e */
    hr_res a, b, d, e;
    hr_config c10 = cfg(1.0);
    if (hr_build(&c, hr_stream(1, "weights"), &a) || hr_build(&c, hr_stream(1, "weights"), &b)
        || hr_build(&c, hr_stream(2, "weights"), &d) || hr_build(&c10, hr_stream(1, "weights"), &e)) return 1;
    int e_ok = a.hash == b.hash && a.hash != d.hash;
    CHECK(e_ok, "FP1e hash");
    printf("FP1e hash: same (config, seed) equal, other seed different  %s;"
           " alpha 0.5 vs 1.0, same seed: %s W (reported)\n", e_ok ? "pass" : "FAIL",
           a.hash == e.hash ? "the same" : "a different");
    /* FP1i (DEBT.md TD8): after OP1 each alpha has its own spectral_radius and
     * input_strength. Same seed, alpha 1.0, spectral_radius 0.9 (vs 0.5) and
     * input_strength 0.7 (vs 0.3): W must be the alpha-0.5 W times 0.9/0.5 up
     * to rounding, with the same zero pattern; raw W_in bitwise equal; the
     * full hash differs, the shape hash is equal; another seed's shape hash
     * differs. */
    hr_res k;
    hr_config ccal = cfg(1.0);
    ccal.spectral_radius = 0.9; ccal.input_strength = 0.7;
    if (hr_build(&ccal, hr_stream(1, "weights"), &k)) return 1;
    static double Wk[N * N], Wina[N], Wink[N];
    spires_read_weights(a.r, W0);
    spires_read_weights(k.r, Wk);
    spires_read_input_weights(a.r, Wina, sizeof Wina);
    spires_read_input_weights(k.r, Wink, sizeof Wink);
    const double ratio = 0.9 / 0.5;
    double dev = 0.0;
    int zero_same = 1;
    for (int m = 0; m < N * N; m++) {
        if ((W0[m] == 0.0) != (Wk[m] == 0.0)) zero_same = 0;
        else if (W0[m] != 0.0) {
            double r = fabs(Wk[m] / (W0[m] * ratio) - 1.0);
            if (r > dev) dev = r;
        }
    }
    int win_same = !memcmp(Wina, Wink, sizeof Wina);
    int i_ok = zero_same && dev <= 1e-12 && win_same && k.hash != a.hash && k.shape_hash == a.shape_hash
               && d.shape_hash != a.shape_hash;
    CHECK(i_ok, "FP1i pairing fingerprint (zeros %d, max ratio dev %.2e, W_in %d, hash differs %d,"
          " shape equal %d, other seed shape differs %d)", zero_same, dev, win_same, k.hash != a.hash,
          k.shape_hash == a.shape_hash, d.shape_hash != a.shape_hash);
    printf("FP1i calibrated pairing: alpha 1.0 with spectral_radius 0.9 and input_strength 0.7 vs alpha 0.5"
           " with 0.5 and 0.3, same seed: W = (0.9/0.5) W' (max relative deviation %.1e, same zeros),"
           " raw W_in bitwise equal, full hash differs, shape hash equal; other seed's shape hash differs  %s\n",
           dev, i_ok ? "pass" : "FAIL");
    hr_destroy(&k);
    hr_destroy(&a); hr_destroy(&b); hr_destroy(&d); hr_destroy(&e);

    printf(fails ? "FP1 (harness): %d FAILURE(S)\n" : "FP1 (harness): all checks passed\n", fails);
    return fails != 0;
}
