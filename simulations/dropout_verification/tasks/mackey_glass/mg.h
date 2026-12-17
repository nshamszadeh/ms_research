/* Mackey-Glass series (experiment_metrics.tex, "Mackey-Glass prediction"):
 *
 *     dx/dt = a x(t - tau) / (1 + x(t - tau)^p) - b x(t),
 *     a = 0.2, b = 0.1, tau = 17, p = 10,
 *
 * with constant pre-history x(t) = x_hist for t <= 0.
 *
 * Integration: classical RK4 with a fixed step h that divides tau exactly, so
 * the delayed values at a step's start and end are grid values. The delayed
 * value at the midpoint, x(t + h/2 - tau), is the cubic Hermite interpolant
 * between the two neighbouring grid points, using x and dx/dt there. (The
 * summer generator read the wrong history slots for all three delayed values;
 * RESULTS.md, TK1.) Global error is O(h^3) or better; TK1 checks it against
 * an independent reference.
 *
 * The series is chaotic: any two correct integrators agree only up to a
 * horizon set by the rounding and truncation errors and the Lyapunov
 * exponent (RESULTS.md, TK1). Within one build, the output is deterministic.
 */
#ifndef MG_H
#define MG_H

#include <stddef.h>

typedef struct {
    double a, b, tau, p;
} mg_params;

/* The standard chaotic setting of the metrics document. */
#define MG_STANDARD ((mg_params){0.2, 0.1, 17.0, 10.0})

/* Integrates from t = 0 with step h (1/h and tau/h must be integers, to
 * 1e-9) and writes x(t_discard + k) for k = 0..n-1 to out (sampling step 1).
 * Returns 0, or -1 for invalid arguments or allocation failure. */
int mg_generate(const mg_params *p, double x_hist, double h, size_t t_discard,
                size_t n, double *out);

#endif
