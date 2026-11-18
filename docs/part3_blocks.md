# Part 3 — MPI 2D Block Decomposition

## Overview

This part implements a parallel two-dimensional heat diffusion
solver using MPI Cartesian process grids and rectangular blocks.

The unified executable supports three modes:

- `--decomp serial`: serial FTCS solver
- `--decomp strips`: MPI one-dimensional strip decomposition
- `--decomp blocks`: MPI two-dimensional block decomposition

The block implementation is in `src/heat_blocks_solver.cpp`.

## Cartesian Process Topology

The solver uses:

- `MPI_Dims_create` to choose a two-dimensional process grid.
- `MPI_Cart_create` to create a nonperiodic Cartesian communicator.
- `MPI_Cart_shift` to identify neighboring processes.

For example:

- P=3 produces a 3x1 Cartesian grid.
- P=4 produces a 2x2 Cartesian grid.

## Uneven Rectangular Decomposition

Only the N-1 by N-1 interior grid points are distributed.

Each rank owns a rectangular portion of the interior grid.
When the interior dimensions are not divisible by the
process-grid dimensions, extra rows or columns are assigned
to earlier process coordinates.

Each rank allocates an additional ghost layer on all four sides.

## Four-Direction Halo Exchange

Before each time step, neighboring MPI ranks exchange
their boundary temperatures.

The solver uses blocking `MPI_Sendrecv` operations:

- Two exchanges for horizontal ghost rows.
- Two exchanges for vertical ghost columns.

The column exchanges use `MPI_Type_vector` because column
elements are noncontiguous in row-major memory.

Physical boundaries are maintained separately and are not
replaced by MPI communication.

## Numerical Scheme

The solver uses the explicit five-point FTCS stencil:

    u_new(i,j) = (1 - 4r) * u(i,j)
                 + r * [u(i-1,j) + u(i+1,j)
                        + u(i,j-1) + u(i,j+1)]

Two temperature arrays are used for time stepping.

The implementation supports Cases 1, 2, and V, with the same
initial and boundary conditions as the serial implementation.

## Gathering the Final Grid

Each rank packs its owned interior values without ghost cells.

The solver gathers block metadata and uses `MPI_Gatherv` to
collect the packed values on Cartesian rank 0.

Rank 0 reconstructs the complete (N+1) by (N+1) grid,
restores physical boundaries, and optionally writes raw
double-precision binary output with `--out`.

## Timing and Numerical Errors

MPI timing uses `MPI_Wtime`.

Reported fields:

- `t_total`: elapsed time for the time-stepping loop.
- `t_comp`: time spent calculating temperature updates.
- `t_comm`: time spent exchanging halo data.

The maximum measurement across MPI ranks is reported.

For verification Case V, the solver also reports:

- `err_inf`: maximum absolute error against the exact solution.
- `err_l2h`: discrete L2 error multiplied by grid spacing.

MPI reductions combine the local error measurements.

## Local Correctness Tests

The configurable block solver passed 21 out of 21 additional
bit-for-bit binary comparisons against the serial solver.

These tests covered:

- Cases 1, 2, and V.
- MPI process counts P=1, 2, 3, 4, and 6.
- Grid sizes N=8, 11, and 32.
- Zero and nonzero time-step counts.
- Uneven and non-square process grids.

The permanent unified `./heat` executable also passed
bit-for-bit comparisons between serial, strips, and blocks.

For Case V with N=12, r=0.2, and 20 steps:

    err_inf = 0.00256259955081
    err_l2h = 0.0012812997754

Both MPI implementations matched the serial error norms
to the reported precision.

## Three-Machine Tailscale Validation

The MPI cluster consists of three Ubuntu machines:

- Roudy: 100.107.34.40
- Bob: 100.117.174.101
- Charbel: 100.114.232.2

All three machines used identical compiled executables,
verified with SHA-256 checksums.

Successful multi-machine block tests:

| Processes | Cartesian grid | Case | Result |
|-----------|----------------|------|--------|
| 3 | 3x1 | V | Bit-for-bit PASS |
| 4 | 2x2 | 1 | Bit-for-bit PASS |
| 4 | 2x2 | 2 | Bit-for-bit PASS |
| 4 | 2x2 | V | Bit-for-bit PASS |

The P=4 runs placed two processes on Roudy's machine,
one on Bob's machine, and one on Charbel's machine.

All resulting grids matched serial exactly.

## Performance Observation

Communication dominated the small three-machine tests.

For Case V with N=12 and 20 time steps:

- P=3: approximately 4.15 seconds in the time-stepping loop.
- P=4: approximately 7.13 seconds in the time-stepping loop.

These are individual correctness-test timings, not
statistically reliable performance benchmarks.

Formal timing experiments, speedup, efficiency, and
scaling analysis are reserved for Part 4.

## Example Command

    mpirun --oversubscribe -np 4 ./heat \
      --decomp blocks --case V \
      --N 12 --r 0.2 --steps 20 \
      --out /tmp/blocks.bin

## Conclusion

The two-dimensional MPI block solver is implemented,
integrated into the unified executable, and numerically
validated against the serial reference on both local
and three-machine MPI configurations.
