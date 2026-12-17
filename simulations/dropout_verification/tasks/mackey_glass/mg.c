/* Mackey-Glass generator; see mg.h. */
#include "mg.h"

#include <math.h>
#include <stdlib.h>

static double rhs(const mg_params *p, double x, double xd)
{
    return p->a * xd / (1.0 + pow(xd, p->p)) - p->b * x;
}

int mg_generate(const mg_params *p, double x_hist, double h, size_t t_discard,
                size_t n, double *out)
{
    if (!p || !out || !(h > 0.0) || n == 0) return -1;
    const long m = lround(p->tau / h), spu = lround(1.0 / h);
    if (m < 1 || spu < 1 || fabs(m * h - p->tau) > 1e-9 || fabs(spu * h - 1.0) > 1e-9) return -1;

    /* Ring buffers of x and dx/dt at grid points j-m .. j (length m + 1).
     * Grid points k < 0 are the constant pre-history: x = x_hist, dx/dt = 0. */
    const long R = m + 1;
    double *X = malloc(sizeof(double) * (size_t)R), *F = malloc(sizeof(double) * (size_t)R);
    if (!X || !F) { free(X); free(F); return -1; }
#define XG(k) ((k) < 0 ? x_hist : X[(k) % R])
#define FG(k) ((k) < 0 ? 0.0 : F[(k) % R])

    const long last = (long)(t_discard + n - 1) * spu;   /* final grid index */
    long first = (long)t_discard * spu;
    size_t w = 0;
    X[0] = x_hist;
    for (long j = 0;; j++) {
        const double x = X[j % R];
        if (j >= first && (j - first) % spu == 0) out[w++] = x;
        if (j == last) break;

        const long k = j - m;                              /* x(t_j - tau) is grid k */
        F[j % R] = rhs(p, x, XG(k));
        const double xd0 = XG(k), xd1 = XG(k + 1);
        /* Hermite midpoint: (x_k + x_{k+1})/2 + h (f_k - f_{k+1})/8, with the
         * derivatives of x on the interval [t_k, t_{k+1}]. On [-h, 0] that is
         * the constant pre-history, so the right-end derivative is 0 there,
         * not F[0] (dx/dt jumps at t = 0). */
        const double f1 = k + 1 <= 0 ? 0.0 : FG(k + 1);
        const double xdh = 0.5 * (xd0 + xd1) + h * (FG(k) - f1) / 8.0;

        const double k1 = F[j % R];
        const double k2 = rhs(p, x + 0.5 * h * k1, xdh);
        const double k3 = rhs(p, x + 0.5 * h * k2, xdh);
        const double k4 = rhs(p, x + h * k3, xd1);
        X[(j + 1) % R] = x + h * (k1 + 2.0 * k2 + 2.0 * k3 + k4) / 6.0;
    }
#undef XG
#undef FG
    free(X);
    free(F);
    return w == n ? 0 : -1;
}
