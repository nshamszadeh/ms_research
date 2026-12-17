# Dropout simulations: harness, tasks and their tests (simulation_plan.md §7).
#
#   make            build everything into build/
#   make tk1        run TK1 (tests/tasks/run_tk1.sh)
#
# SPIRES must be built first: (cd $(SPIRES) && make CC=gcc).
# Every binary embeds the git commit and dirty flag of SPIRES and ms_research
# and these compiler flags; the run JSON reports them (plan §7).

SPIRES  ?= ../../../spires-rl-1.0
CC      := gcc
CFLAGS  := -O2 -std=c11 -Wall -Wextra
LIBS    := $(SPIRES)/lib/libspires.a -fopenmp -lopenblas -llapacke -lm
INC     := -Iharness -Itasks/mackey_glass -I$(SPIRES)/include

git_commit = $(shell git -C $(1) rev-parse --short=12 HEAD 2>/dev/null || echo unknown)
git_dirty  = $(shell git -C $(1) status --porcelain --untracked-files=no 2>/dev/null | grep -q . && echo yes || echo no)
DEFS := -DHR_SPIRES_COMMIT='"$(call git_commit,$(SPIRES))"' \
        -DHR_SPIRES_DIRTY='"$(call git_dirty,$(SPIRES))"' \
        -DHR_MSR_COMMIT='"$(call git_commit,../..)"' \
        -DHR_MSR_DIRTY='"$(call git_dirty,../..)"' \
        -DHR_CFLAGS='"$(CFLAGS)"'

HARNESS := harness/harness.c harness/harness.h $(SPIRES)/lib/libspires.a
MG      := tasks/mackey_glass/mg.c tasks/mackey_glass/mg.h
MGTASK  := $(MG) tasks/mackey_glass/mg_task.c tasks/mackey_glass/mg_task.h
MGSRC   := harness/harness.c tasks/mackey_glass/mg.c tasks/mackey_glass/mg_task.c
# OP2's replay uses SPIRES's internal neuron API (neuron.h), hence src/.
OP2     := harness/op2.c harness/op2.h

BINS := build/mg_run build/mg_op2 build/tk1_mg_dump build/tk1_unit build/fp1_protocol \
        build/h5_single_neuron

all: $(BINS)

build:
	mkdir -p build

build/mg_run: tasks/mackey_glass/mg_run.c $(HARNESS) $(MGTASK) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< $(MGSRC) $(LIBS) -o $@

build/mg_op2: tasks/mackey_glass/mg_op2.c $(HARNESS) $(MGTASK) $(OP2) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) -I$(SPIRES)/src $< $(MGSRC) harness/op2.c $(LIBS) -o $@

build/tk1_mg_dump: tests/tasks/tk1_mg_dump.c $(MG) | build
	$(CC) $(CFLAGS) $(INC) $< tasks/mackey_glass/mg.c -lm -o $@

build/tk1_unit: tests/tasks/tk1_unit.c $(HARNESS) $(MG) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< harness/harness.c tasks/mackey_glass/mg.c $(LIBS) -o $@

build/fp1_protocol: tests/tasks/fp1_protocol.c $(HARNESS) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) $< harness/harness.c $(LIBS) -o $@

build/h5_single_neuron: tests/tasks/h5_single_neuron.c $(HARNESS) $(OP2) | build
	$(CC) $(CFLAGS) $(DEFS) $(INC) -I$(SPIRES)/src $< harness/harness.c harness/op2.c $(LIBS) -o $@

tk1: all
	cd tests/tasks && ./run_tk1.sh

fp1: all
	cd tests/tasks && ./run_fp1.sh

clean:
	rm -rf build

.PHONY: all tk1 fp1 clean
