PYTHON ?= $(shell [ -x venv/bin/python ] && echo venv/bin/python || command -v python3 2>/dev/null || command -v python 2>/dev/null)
CXX      ?= g++
CXXFLAGS ?= -std=c++23 -O2 -Wall -Wextra
CONFIG   ?= configs/datasets.json
GEN       = $(PYTHON) -m datagen.generate

#defaults
DATASETS ?= $(wildcard data/*/*.txt)
QFILES   ?= $(wildcard queries/*/*.txt)
RESULTS        ?= results.txt
DYN_RESULTS    ?= dynamic_results.txt
DYN_PROFILE    ?= insert_profile.txt
SAMPLE_RESULTS ?= sample_results.txt
SAMPLE_DYN_RESULTS ?= sample_results_dynamic.txt
DYN_QUERY    ?= queries/pentagon/pentagon_random_100.txt
SAMPLE_QUERY ?= queries/pentagon/pentagon_random_100.txt
STRUCTS ?=
REPS    ?= 1
POINTS  ?= data/clusters/clusters_10000.txt
QUERIES ?= queries/pentagon/pentagon_random_100.txt

BENCH_BINS = build/bench build/bench_dynamic build/bench_sample build/bench_sample_dynamic
TEST_BINS  = build/verify build/dyntest build/samptest

build/%: implementation/%.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

build/bench: implementation/main.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

build/verify:  implementation/_tree_test.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
build/dyntest: implementation/_dynamic_test.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
build/samptest: implementation/_sample_test.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

.PHONY: all points queries real inspect \
        bench-build bench bench-all bench-everything \
        bench-dynamic bench-sample bench-sample-dynamic \
        calibrate-queries \
        test test-dynamic test-sample test-all \
        analyze analyze-dynamic analyze-sample analyze-all \
        clean clean-build install help

help:
	@echo "  make install            - install Python dependencies"
	@echo ""
	@echo "Data generation:"
	@echo "  make all                - generate datasets + queries"
	@echo "  make real               - download + ingest a real-world dataset (GeoNames)"
	@echo ""
	@echo "C++ benchmarks (all accept REPS=N for repetition count, default 1):"
	@echo "  make bench-build        - compile build/bench"
	@echo "  make bench              - benchmark one dataset x one query set (POINTS=.. QUERIES=.. RESULTS=..)"
	@echo "  make bench-all          - full sweep: every dataset x every query set"
	@echo "                            (STRUCTS=kdtree,quadtree,kd_buffered,kd_log skips naive for big runs)"
	@echo "  make bench-dynamic      - insert benchmark (build-by-insert, query-after)"
	@echo "  make bench-sample       - full-report vs K-random-sample (bulk-built structures)"
	@echo "  make bench-sample-dynamic - same, but each structure is built by repeated insert"
	@echo "  make bench-everything   - run all four benchmarks in sequence"
	@echo ""
	@echo "Correctness tests:"
	@echo "  make test               - kd/quad vs naive on POINTS=.."
	@echo "  make test-dynamic       - dynamic kd variants (bulk + insert) vs naive"
	@echo "  make test-sample        - query_k is a distinct subset of the full result"
	@echo "  make test-everything           - run all three correctness tests"
	@echo ""
	@echo "Cleanup:"
	@echo "  make clean-build        - delete build/ binaries only"
	@echo "  make clean              - delete generated data/, queries/, build/"

all:
	$(GEN) all --config $(CONFIG)

points:
	$(GEN) points --config $(CONFIG)

queries:
	$(GEN) queries --config $(CONFIG)

real:
	$(PYTHON) -m datagen.ingest

bench-build: build/bench

bench: build/bench
	STRUCTS=$(STRUCTS) REPS=$(REPS) build/bench $(POINTS) $(RESULTS) $(QUERIES)

bench-all: build/bench
	@rm -f $(RESULTS)
	@for d in $(DATASETS); do \
	  echo "=== $$d ==="; \
	  STRUCTS=$(STRUCTS) REPS=$(REPS) build/bench $$d $(RESULTS) $(QFILES); \
	done
	@echo "wrote $(RESULTS)"

bench-dynamic: build/bench_dynamic
	@rm -f $(DYN_RESULTS) $(DYN_PROFILE)
	@for d in $(DATASETS); do \
	  echo "=== $$d ==="; \
	  build/bench_dynamic $$d $(DYN_RESULTS) $(DYN_PROFILE) $(QFILES); \
	done
	@echo "wrote $(DYN_RESULTS), $(DYN_PROFILE)"

bench-sample: build/bench_sample
	@rm -f $(SAMPLE_RESULTS)
	@for d in $(DATASETS); do \
	  echo "=== $$d ==="; \
	  REPS=$(REPS) build/bench_sample $$d $(SAMPLE_RESULTS) $(QFILES); \
	done
	@echo "wrote $(SAMPLE_RESULTS)"

bench-sample-dynamic: build/bench_sample_dynamic
	@rm -f $(SAMPLE_DYN_RESULTS)
	@for d in $(DATASETS); do \
	  echo "=== $$d ==="; \
	  REPS=$(REPS) build/bench_sample_dynamic $$d $(SAMPLE_DYN_RESULTS) $(QFILES); \
	done
	@echo "wrote $(SAMPLE_DYN_RESULTS)"

bench-everything: bench-all bench-dynamic bench-sample bench-sample-dynamic
	@echo "all benchmarks complete"

test: build/verify
	build/verify $(POINTS) $(QFILES)

test-dynamic: build/dyntest
	build/dyntest $(POINTS) $(QFILES)

test-sample: build/samptest
	build/samptest $(POINTS) $(QFILES)

test-everything: test test-dynamic test-sample
	@echo "all correctness tests passed"

clean-build:
	rm -rf build

clean: clean-build
	$(GEN) clean --config $(CONFIG)

install:
	$(PYTHON) -m pip install -r requirements.txt
