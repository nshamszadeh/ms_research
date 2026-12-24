/* Writes one long Mackey-Glass series (standard parameters, RK4 step 0.01,
 * first 1000 time units discarded, sampled once per time unit) as raw
 * doubles, for the baseline predictors in mg_baselines.py (DEBT TD3).
 *
 * Build, from the simulation folder:
 *   gcc -O2 -std=c11 -Itasks/mackey_glass analysis/mg_baselines/dump_series.c \
 *       tasks/mackey_glass/mg.c -lm -o build/mg_dump_series
 * Usage:  build/mg_dump_series <x_hist> <n> <out.bin>
 */
#include <stdio.h>
#include <stdlib.h>
#include "mg.h"

int main(int argc, char **argv)
{
    if (argc != 4) { fprintf(stderr, "usage: %s x_hist n out.bin\n", argv[0]); return 2; }
    double xh = atof(argv[1]);
    size_t n = (size_t)atol(argv[2]);
    double *o = malloc(n * sizeof *o);
    mg_params p = MG_STANDARD;
    if (!o || mg_generate(&p, xh, 0.01, 1000, n, o)) { fprintf(stderr, "generation failed\n"); return 1; }
    FILE *f = fopen(argv[3], "wb");
    if (!f || fwrite(o, sizeof *o, n, f) != n) { fprintf(stderr, "write failed\n"); return 1; }
    fclose(f);
    free(o);
    return 0;
}
