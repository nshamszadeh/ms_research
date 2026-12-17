/* TK1a (simulation_plan.md, Phase 0), C side: dump the Mackey-Glass generator's
 * series for tk1_mg_reference.py.
 *
 * Output (little-endian doubles): n, x_hist, then the series at h = 0.01,
 * 0.005 and 0.0025, each x(t) for t = 0..n-1 (no discard).
 *
 * Usage: tk1_mg_dump <out.bin>
 * Build and run: ./run_tk1.sh
 */
#include <stdio.h>
#include <stdlib.h>
#include "mg.h"

#define NS 3001

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: %s out.bin\n", argv[0]); return 2; }
    static double a[NS], b[NS], c[NS];
    const mg_params p = MG_STANDARD;
    const double x_hist = 1.2;
    if (mg_generate(&p, x_hist, 0.01, 0, NS, a) || mg_generate(&p, x_hist, 0.005, 0, NS, b)
        || mg_generate(&p, x_hist, 0.0025, 0, NS, c)) {
        fprintf(stderr, "mg_generate failed\n");
        return 1;
    }
    /* Arguments it must refuse: tau/h and 1/h not integers. */
    if (mg_generate(&p, x_hist, 0.03, 0, NS, a) != -1) { fprintf(stderr, "h = 0.03 accepted\n"); return 1; }
    FILE *f = fopen(argv[1], "wb");
    if (!f) { perror(argv[1]); return 1; }
    double hdr[2] = {NS, x_hist};
    fwrite(hdr, sizeof(double), 2, f);
    fwrite(a, sizeof(double), NS, f);
    fwrite(b, sizeof(double), NS, f);
    fwrite(c, sizeof(double), NS, f);
    fclose(f);
    return 0;
}
