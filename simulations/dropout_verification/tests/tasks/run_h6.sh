#!/usr/bin/env bash
# H6 (simulation_plan.md, Phase 0): the scalar step response against plan
# Appendix A (h6_step_response.c, all six rows).
#
# Single-threaded like every run: without OMP_NUM_THREADS=1 SPIRES's OpenMP
# loop spins one thread per core around a one-neuron reservoir on every step,
# which turns about 1 s into many minutes.
#
# Usage, from this folder:  ./run_h6.sh     (about 1 s)
set -uo pipefail
ROOT=../..
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
make -C "$ROOT" -s all || exit 1
"$ROOT/build/h6_step_response"
