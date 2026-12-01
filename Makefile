CXX = g++
MPICXX = mpicxx
CXXFLAGS = -std=c++17 -O3 -ffp-contract=off -Wall -Wextra

# Set ARCH_FLAGS=-mavx for AVX-capable hosts, or -march=native for local runs.
ARCH_FLAGS ?=
OPENMP_FLAGS ?= -fopenmp

.PHONY: all clean

all: heat heat_strips

heat: src/heat_main.cpp src/heat.cpp src/heat_strips.cpp src/heat_blocks_solver.cpp
	@set -e; \
	tmpdir=$$(mktemp -d); \
	trap 'rm -rf "$$tmpdir"' EXIT; \
	$(CXX) $(CXXFLAGS) $(ARCH_FLAGS) $(OPENMP_FLAGS) -Dmain=heat_serial_main -c src/heat.cpp -o "$$tmpdir/serial.o"; \
	$(MPICXX) $(CXXFLAGS) $(ARCH_FLAGS) $(OPENMP_FLAGS) -DOMPI_SKIP_MPICXX=1 -Dmain=heat_strips_main -c src/heat_strips.cpp -o "$$tmpdir/strips.o"; \
	$(MPICXX) $(CXXFLAGS) $(ARCH_FLAGS) $(OPENMP_FLAGS) -DOMPI_SKIP_MPICXX=1 -Dmain=heat_blocks_main -c src/heat_blocks_solver.cpp -o "$$tmpdir/blocks.o"; \
	$(MPICXX) $(CXXFLAGS) $(ARCH_FLAGS) $(OPENMP_FLAGS) -DOMPI_SKIP_MPICXX=1 src/heat_main.cpp "$$tmpdir/serial.o" "$$tmpdir/strips.o" "$$tmpdir/blocks.o" -o $@

heat_strips: src/heat_strips.cpp
	$(MPICXX) $(CXXFLAGS) $(ARCH_FLAGS) $(OPENMP_FLAGS) -DOMPI_SKIP_MPICXX=1 $< -o $@

clean:
	rm -f heat heat_strips
