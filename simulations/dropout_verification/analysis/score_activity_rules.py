#!/usr/bin/env python3
"""Score candidate activity (firing-regime) rules on saved mg_op2 outputs.

DEBT TD20. Draft rules, none decided; see RESULTS "Candidate activity rules
scored on the probe points" for the bases and the citations.

Usage:
    python3 -I analysis/score_activity_rules.py <results dir> [--json out.json]

Reads every */*_op2r.json under <results dir> (and */*_op2.json with no _op2r
counterpart). Each JSON's `config_file` is taken relative to <results dir>.
Uses stored fields only: per-neuron rate, Vbar and flag, g0_GDC, td9_variants,
op3.pass and the regime block.
"""
import argparse
import glob
import json
import math
import os
import re
import sys

import numpy as np

# Lognormal with the variance of ln(rate) that Roxin et al. 2011 take from
# Hromadka et al. 2008 (1.04; J. Neurosci. 31:16221): IQR of ln(rate).
IQR_LOGNORMAL = 2 * 0.6744897501960817 * math.sqrt(1.04)   # 1.3757
SILENT_MAX = 0.10      # O'Connor et al. 2010 via Roxin et al. 2011, p. 16224
BAND = (0.02, 0.15)    # plan §5.2
BAND_FRAC = 0.70       # plan §5.2 (no cited basis)
GSPREAD_MAX = 0.05     # plan §5.2 matching tolerance on g0*G_DC


def measures(path, base):
    d = json.load(open(path))
    o = d['op2']
    cfg = dict(re.findall(r'(\w+) = (\S+)', open(os.path.join(base, d['config_file'])).read()))
    r = np.array(o['rate'])
    V = np.array(o['Vbar'])
    fl = np.array(o['flag'])
    act = r > 0
    lr = np.log(r[act])
    q25, q75 = np.percentile(lr, [25, 75])
    t = o['td9_variants']
    g = o['g0_GDC']
    variants = [g, t['g0_GDC_median'], t['g0_GDC_slope_2h'],
                t['g0_GDC_flagged_zero'], t['g0_GDC_silent_zero']]
    reg = d.get('regime')
    return dict(
        file=os.path.relpath(path, base), alpha=float(cfg['alpha']), seed=d['seed'],
        sr=float(cfg['spectral_radius']), inp=float(cfg['input_strength']), bias=float(cfg['bias']),
        g=g,
        in_band=float(np.mean((r >= BAND[0]) & (r <= BAND[1]))),
        band_stored=o['frac_in_band_0.02_0.15'],
        silent=float(np.mean(~act)),
        above=float(np.mean(r > BAND[1])),
        gamma_usable=float(np.mean((r >= BAND[0]) & (fl == 0))),
        mean_driven=float(np.mean(act & (V >= 1.0))),   # V_th = 1 (plan §5.1)
        iqr_lnrate=float(q75 - q25),
        g_spread=float((max(variants) - min(variants)) / g),
        stationary=bool(d['op3']['pass']) if 'op3' in d else None,
        cv_mean=reg['cv_mean'] if reg else None,
        corr1=reg['corr_mean_by_bin']['1'] if reg else None,
        corr10=reg['corr_mean_by_bin']['10'] if reg else None,
    )


RULES = {
    'A (plan band)': [
        ('>= 70% of neurons at 0.02-0.15', lambda x: x['band_stored'] >= BAND_FRAC),
    ],
    'B (rate distribution)': [
        ('silent <= 10%', lambda x: x['silent'] <= SILENT_MAX),
        ('IQR ln(rate) <= 1.376', lambda x: x['iqr_lnrate'] <= IQR_LOGNORMAL),
        ('stationary (OP3)', lambda x: x['stationary'] is True),
    ],
    'C (measurement)': [
        ('g0*G_DC spread over gamma choices <= 5%', lambda x: x['g_spread'] <= GSPREAD_MAX),
        ('silent <= 10%', lambda x: x['silent'] <= SILENT_MAX),
        ('stationary (OP3)', lambda x: x['stationary'] is True),
    ],
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('base')
    ap.add_argument('--json')
    a = ap.parse_args()
    files = sorted(glob.glob(os.path.join(a.base, '*', '*_op2r.json')))
    files += [f for f in sorted(glob.glob(os.path.join(a.base, '*', '*_op2.json')))
              if not os.path.exists(f.replace('_op2.json', '_op2r.json'))]
    pts = {}
    for f in files:
        x = measures(f, a.base)
        pts.setdefault((x['alpha'], x['seed'], x['sr'], x['inp'], x['bias']), x)  # duplicates agree exactly
    P = list(pts.values())
    if a.json:
        json.dump(P, open(a.json, 'w'), indent=1)
    print(f'{len(files)} files, {len(P)} distinct (alpha, seed, point)')
    for name, parts in RULES.items():
        print(f'\n== Rule {name}')
        for al in sorted({x["alpha"] for x in P}, reverse=True):
            for s in sorted({x['seed'] for x in P if x['alpha'] == al}):
                pp = sorted([x for x in P if x['alpha'] == al and x['seed'] == s], key=lambda x: -x['g'])
                ok = [x for x in pp if all(t(x) for _, t in parts)]
                if ok:
                    b = ok[0]
                    print(f'  alpha {al} seed {s}: {len(ok)}/{len(pp)} pass; highest g0*G_DC {b["g"]:.3f}'
                          f' at ({b["sr"]:.3g}, {b["inp"]:.3g}, {b["bias"]:.3g})')
                else:
                    print(f'  alpha {al} seed {s}: 0/{len(pp)} pass')
                for x in pp:
                    miss = [n for n, t in parts if not t(x)]
                    if miss:
                        print(f'      miss g={x["g"]:.3f} ({x["sr"]:.3g}, {x["inp"]:.3g}, {x["bias"]:.3g}): '
                              + '; '.join(miss))
    return 0


if __name__ == '__main__':
    sys.exit(main())
