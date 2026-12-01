# Parallel 2D Heat Diffusion with MPI over Tailscale

University Parallel Programming Final Project

## Team
- Roudy Nehme
- Bob Ibrahim
- Charbel Faddoul

## Project Overview
This project simulates two-dimensional heat diffusion
using C++17 and MPI on three Ubuntu virtual machines
connected through Tailscale.

## Cluster
- heat-roudy: 100.107.34.40
- heat-ibrahim: 100.117.174.101
- heat-charbel: 100.114.232.2

All VMs use Ubuntu Server 24.04 and Open MPI 4.1.6.

## Compile MPI Hello World

mpicxx -std=c++17 -O2 -ffp-contract=off hello_mpi.cpp -o hello_mpi

## Run Locally

mpirun -np 2 ./hello_mpi

## Run Across Three VMs

mpirun --hostfile hosts -np 6 \
  --mca oob_tcp_if_include tailscale0 \
  --mca btl_tcp_if_include tailscale0 \
  --mca btl tcp,self \
  /home/mpi/heat-mpi/hello_mpi

## Current Development Status
Part 0: Cluster setup and network benchmarking.

Part 1: Serial solver completed.
Part 2: MPI strips completed.
Part 3: MPI blocks and distributed validation completed.
Part 4: Performance study completed for selected configurations.
Part 5: Optional CUDA implementation not attempted.

## Results
Raw benchmark measurements are stored in results/raw/.

## AI Usage
AI-assisted interactions are documented in llm_log/.
Complete conversation transcripts are being collected.

## Part 1: Serial Heat Solver

Build:
  make

Run Case 1:
  ./heat --decomp serial --case 1 --N 32 --r 0.2 --steps 1000 --out case1.bin

Run Case 2:
  ./heat --decomp serial --case 2 --N 32 --r 0.2 --steps 1000 --out case2.bin

Run Case V:
  ./heat --decomp serial --case V --N 64 --r 0.2 --steps 1024 --out caseV.bin

Options:
  --decomp : serial, strips, or blocks
  --case   : 1, 2, or V
  --N      : grid intervals per direction
  --r      : stability parameter, 0 < r <= 0.25
  --steps  : number of time steps
  --out    : optional binary output filename

Output:
  Raw little-endian doubles, row-major, including boundaries.
  One key=value summary line with timing and Case V errors.

Results:
  results/serial_convergence_full.csv
  results/plots/serial_convergence.png
  results/stability_case1_summary.txt
  results/plots/stability_case1_comparison.png

## MPI Strip Solver (Part 2)

The MPI solver distributes interior grid rows across processes.
Neighboring ranks exchange ghost rows using MPI_Sendrecv.

### Build
Run: make

This builds heat (unified serial/MPI executable) and heat_strips (standalone MPI executable).

### Run
mpirun --oversubscribe -np 3 ./heat_strips --decomp strips --case V --N 32 --r 0.2 --steps 256 --out /tmp/mpi_heat.bin

### Validation
Compare binary output with the serial solver using cmp.

Three-VM Tailscale validation:
./scripts/check_strips_3vm.sh

Implementation: docs/part2_strips.md
Test results: results/part2_3vm_validation.log

The unified ./heat executable supports --decomp serial, strips, and blocks. The standalone ./heat_strips executable remains available for validation.


## Part 3: MPI Block Solver

The block solver uses a Cartesian MPI process grid,
ghost layers, and MPI_Sendrecv halo exchanges.

Build:
    make

Run locally:
    mpirun -np 3 ./heat --decomp blocks --case 1 --N 512 --r 0.24 --steps 500

## Part 4: Performance Study

Benchmark settings:
- 500 time steps
- r = 0.24
- Three valid repetitions per collected configuration

Measurements:
- Serial baseline: 45
- Strong scaling: 174
- Weak scaling: 54
- Total successful measurements: 273
- Strong and weak configurations: 76
- Generated figures: 17

### Experimental coverage

Strong scaling:
- N=512: P=1-8, both applicable placements.
- N=2048: P=1-4 and P=5 slot.
- N=8192: P=1-3 and P=4 slot.

Weak scaling:
- P=1-4, both applicable placements.
- P=5-6, slot only.

Remaining configurations were omitted to reduce
benchmark execution time. Missing measurements
are not replaced with theoretical predictions.

### Main findings

Local execution outperformed distributed execution
for all measured strong-scaling grid sizes.

Communication dominated distributed execution
over Tailscale.

Median absolute percentage model errors:
- Strong scaling: 27.376 percent.
- Weak scaling: 25.854 percent.

The hypothetical cluster assumes 1 microsecond
latency and 10 GB/s bandwidth. These are model
assumptions, not measured cluster parameters.

### Reproduce analysis

    python3 scripts/part4_communication_analysis.py
    python3 scripts/part4_plot_communication.py
    python3 scripts/part4_plot_scaling.py
    python3 scripts/part4_performance_model.py

### Preview benchmark status

    python3 scripts/part4_auto.py --kind strong
    python3 scripts/part4_auto.py --kind weak

Use --run only to execute missing benchmarks.

### Results

Raw measurements: results/raw/part4/
Summary CSV files: results/part4_*.csv
Figures: results/plots/part4_*.png

## CPU optimization build

`make` builds with OpenMP and the compiler's default instruction set.
For a machine that supports AVX, use `make clean && make ARCH_FLAGS=-mavx`.
Use the default build on a mixed cluster unless every host supports the
selected instruction set. Set `OPENMP_FLAGS=` to build without OpenMP.

The serial mode remains single-threaded by default. For a larger grid, opt
into a shared-memory run with:

    OMP_NUM_THREADS=4 OMP_DYNAMIC=FALSE ./heat --decomp serial --case 2 --N 2048 --steps 120 --r 0.24

The threaded stencil is enabled from N=128. Each thread updates its own rows.
An implicit barrier completes each time step before any thread reads the new
grid. SIMD operates across columns in the serial, strips and blocks solvers.
The stencil preserves the original order of operations and disables fused
multiply-add contraction.

Run `bash tests/part3_blocks_correctness.sh` after building with Open MPI to
compare serial, strips and blocks output byte for byte. The optimized build passed all 87 local Open MPI comparisons on Ubuntu.
Historical MPI results in this snapshot predate these changes.

MPI strips and blocks post all halo receives and sends before updating the
strict interior. They wait for requests to complete before touching the
ghost-dependent cells or swapping buffers. This permits communication and
computation to overlap when the MPI runtime makes progress. Thin partitions
have little or no work to overlap. The timed communication field measures
posting and exposed wait time, so it differs from the original blocking
exchange time. Benchmark total time before drawing speedup conclusions.
