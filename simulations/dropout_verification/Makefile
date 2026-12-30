# Dropout simulations: harness, tasks and their tests (simulation_plan.md §7).
#
#   make            build everything into build/
#   make tk1        run TK1 (tests/tasks/run_tk1.sh)
#
# SPIRES must be built first: (cd $(SPIRES) && make CC=gcc).
#
# Provenance (plan §7; DEBT.md TD11). Every binary embeds, and the run JSON
# reports:
#   spires_commit, spires_dirty   SPIRES's HEAD and whether its tracked files
#                                 differ from it, ignoring lib/libspires.a (a
#                                 tracked build product that changes on every
#                                 rebuild, so it would always read "yes")
#   spires_diff_sha               sha256 (16 hex) of that uncommitted diff, or
#                                 "none": identifies which local changes
#   spires_lib_sha                sha256 (16 hex) of the libspires.a linked in
#   ms_research_commit, _dirty    HEAD of ms_research and whether this folder's
#                                 code (harness/, tasks/, tests/, Makefile)
#                                 differs from it, untracked files included;
#                                 logs and notes don't count
#   src_sha                       sha256 (16 hex) of the .c/.h files this
#                                 binary was compiled from, in prerequisite
#                                 order
#   cflags
# The commit and dirty values are read when make starts; the two sha values
# when the binary is linked. A binary is rebuilt when its sources, libspires.a
# or this Makefile change, so src_sha and spires_lib_sha always describe it.

SPIRES  ?= ../../../spires-rl-1.0
CC      := gcc
CFLAGS  := -O2 -std=c11 -Wall -Wextra
LIBS    := $(SPIRES)/lib/libspires.a -fopenmp -lopenblas -llapacke -lm
INC     := -Iharness -Itasks/mackey_glass -I$(SPIRES)/include

SPIRES_EXCL := ':(exclude)lib/libspires.a'
MSR_CODE    := harness tasks tests Makefile
git_commit  = $(shell git -C $(1) rev-parse --short=12 HEAD 2>/dev/null || echo unknown)
sha16       = cut -c1-16
SPIRES_DIRTY := $(shell git -C $(SPIRES) status --porcelain --untracked-files=no -- . $(SPIRES_EXCL) 2>/dev/null \
                  | grep -q . && echo yes || echo no)
SPIRES_DIFF  := $(shell d=$$(git -C $(SPIRES) diff HEAD -- . $(SPIRES_EXCL) 2>/dev/null); \
                  [ -n "$$d" ] && printf '%s' "$$d" | sha256sum | $(sha16) || echo none)
MSR_DIRTY    := $(shell git status --porcelain --untracked-files=all -- $(MSR_CODE) 2>/dev/null \
                  | grep -q . && echo yes || echo no)
DEFS0 := -DHR_SPIRES_COMMIT='"$(call git_commit,$(SPIRES))"' \
        -DHR_SPIRES_DIRTY='"$(SPIRES_DIRTY)"' \
        -DHR_SPIRES_DIFF='"$(SPIRES_DIFF)"' \
        -DHR_MSR_COMMIT='"$(call git_commit,../..)"' \
        -DHR_MSR_DIRTY='"$(MSR_DIRTY)"' \
        -DHR_CFLAGS='"$(CFLAGS)"'
# Per binary, expanded in its recipe ($^ = its prerequisites).
SHADEFS = -DHR_SRC_SHA='"$(shell cat $(filter %.c %.h,$^) | sha256sum | $(sha16))"' \
          -DHR_SPIRES_LIB_SHA='"$(shell sha256sum $(SPIRES)/lib/libspires.a | $(sha16))"'
DEFS = $(DEFS0) $(SHADEFS)

HARNESS := harness/harness.c harness/harness.h $(SPIRES)/lib/libspires.a Makefile
MG      := tasks/mackey_glass/mg.c tasks/mackey_glass/mg.h
MGTASK  := $(MG) tasks/mackey_glass/mg_task.c tasks/mackey_glass/mg_task.h
MGSRC   := harness/harness.c tasks/mackey_glass/mg.c tasks/mackey_glass/mg_task.c
# OP2's replay uses SPIRES's internal neuron API (neuron.h), hence src/.
OP2     := harness/op2.c harness/op2.h

BINS := build/mg_run build/mg_op2 build/mg_wo1 build/tk1_mg_dump build/tk1_unit build/fp1_protocol \
        build/h5_single_neuron build/h6_step_response build/op3_unit build/ridge_numerics_dump \
        build/regime_unit build/mg_memcheck

all: $(BINS)

build:
	mkdir -p build

build/mg_run: tasks/mackey_glass/mg_run.c $(HARNESS) $(MGTASK) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< $(MGSRC) $(LIBS) -o $@

build/mg_op2: tasks/mackey_glass/mg_op2.c $(HARNESS) $(MGTASK) $(OP2) harness/op3.c harness/op3.h harness/regime.c harness/regime.h | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) -I$(SPIRES)/src $< $(MGSRC) harness/op2.c harness/op3.c harness/regime.c $(LIBS) -o $@

build/mg_wo1: tasks/mackey_glass/mg_wo1.c $(HARNESS) $(MGTASK) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< $(MGSRC) $(LIBS) -o $@

build/mg_memcheck: tasks/mackey_glass/mg_memcheck.c $(HARNESS) $(MGTASK) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< $(MGSRC) $(LIBS) -o $@

build/regime_unit: tests/tasks/regime_unit.c $(HARNESS) harness/regime.c harness/regime.h | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< harness/harness.c harness/regime.c $(LIBS) -o $@

build/tk1_mg_dump: tests/tasks/tk1_mg_dump.c $(MG) | build
	$(CC) $(CFLAGS) $(INC) $< tasks/mackey_glass/mg.c -lm -o $@

build/tk1_unit: tests/tasks/tk1_unit.c $(HARNESS) $(MG) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< harness/harness.c tasks/mackey_glass/mg.c $(LIBS) -o $@

build/fp1_protocol: tests/tasks/fp1_protocol.c $(HARNESS) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< harness/harness.c $(LIBS) -o $@

build/h5_single_neuron: tests/tasks/h5_single_neuron.c $(HARNESS) $(OP2) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) -I$(SPIRES)/src $< harness/harness.c harness/op2.c $(LIBS) -o $@

build/op3_unit: tests/tasks/op3_unit.c $(HARNESS) harness/op3.c harness/op3.h | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< harness/harness.c harness/op3.c $(LIBS) -o $@

build/h6_step_response:tests/tasks/h6_step_response.c $(HARNESS) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< harness/harness.c $(LIBS) -o $@

build/ridge_numerics_dump:tests/tasks/ridge_numerics_dump.c $(HARNESS) $(MGTASK) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< $(MGSRC) $(LIBS) -o $@

tk1: all
	cd tests/tasks && ./run_tk1.sh

fp1: all
	cd tests/tasks && ./run_fp1.sh

clean:
	rm -rf build

.PHONY: all tk1 fp1 clean
