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

Part 1: Serial solver tested; final checks in progress.
Parts 2-4: Implementation and analysis pending.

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
  --decomp : serial (MPI modes will be added later)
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

The unified ./heat executable supports --decomp serial and --decomp strips. The standalone ./heat_strips executable remains available for validation.
