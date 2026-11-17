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

Parts 1-4: Implementation and analysis pending.

## Results
Raw benchmark measurements are stored in results/raw/.

## AI Usage
AI-assisted interactions are documented in llm_log/.
Complete conversation transcripts are being collected.
