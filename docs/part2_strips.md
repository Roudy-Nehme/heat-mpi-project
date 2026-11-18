# Part 2 — MPI 1D Strip Decomposition

## Overview

The parallel heat solver is implemented in src/heat_strips.cpp.
It uses MPI to distribute the interior rows of the grid among P ranks.

The serial reference is src/heat.cpp.

## Row decomposition

The grid contains N+1 rows and N+1 columns, including boundaries.

Only the N-1 interior rows are divided among MPI ranks.
Rank 0 owns the bottom strip, and rank P-1 owns the top strip.

Each rank owns:

    base  = (N-1) / P
    extra = (N-1) % P

The first `extra` ranks receive one additional interior row.

Each rank allocates (owned+2)*(N+1) doubles:
- one bottom ghost row;
- its owned interior rows;
- one top ghost row.

For example, N=8 and P=3 gives 7 interior rows:

| Rank | Global rows | Owned |
|------|-------------|-------|
| 0    | 1-3         | 3     |
| 1    | 4-5         | 2     |
| 2    | 6-7         | 2     |

## Halo exchange

At the start of every time step, neighboring ranks exchange
their first and last owned rows using MPI_Sendrecv.

Each message contains N+1 contiguous doubles.

MPI_PROC_NULL is used for nonexistent neighbors at the
physical bottom and top boundaries.

The received ghost rows supply the neighboring values needed
by the five-point finite-difference stencil.

## Why MPI_Sendrecv?

A sequence of blocking MPI_Send calls can deadlock if processes
wait for matching receives that have not been posted.

Small messages may appear to work because MPI can buffer them,
but larger messages may use a protocol that waits for the receiver.

MPI_Sendrecv combines a matching send and receive in one call,
avoiding this send-first ordering problem when neighbors and
message tags are correctly matched.

## Numerical correctness

The MPI solver uses the same FTCS stencil as the serial solver.

Rank 0 collects the completed interior rows using MPI_Gatherv,
restores the physical horizontal boundaries, and writes the full
(N+1)*(N+1) grid as raw binary doubles.

Correctness is tested by comparing the serial and MPI binary
outputs byte for byte using cmp.

Verified results:
- 45 local serial-versus-MPI comparisons passed.
- P=1,2,3,4 tested on one VM.
- Multiple grid sizes, including uneven distributions, tested.
- Cases 1, 2, and V passed across three VMs over Tailscale.
- The updated three-VM executable passed its final Case V test.

The final unified heat executable passed distributed tests
with P=3 and P=4 for Cases 1, 2, and V.
For P=4, Roudy hosted two ranks, while Bob and Charbel
hosted one rank each.

The three-VM verification script is:
    scripts/check_strips_3vm.sh

Its recorded output is:
    results/part2_3vm_validation.log

## Timing

The solver measures the time-stepping loop with MPI_Wtime.

Communication time covers MPI_Sendrecv calls.
Computation time covers the stencil update and buffer swap.

MPI_Reduce with MPI_MAX reports the largest communication and
computation times across ranks.

The reported t_total measures the time-stepping loop, excluding
initialization, error evaluation, and binary output.

For Case V, the solver also reports err_inf and err_l2h.

## Cluster

The validated three-VM configuration uses:
- heat-roudy:   100.107.34.40
- heat-ibrahim: 100.117.174.101
- heat-charbel: 100.114.232.2

Open MPI 4.1.6 was verified on all three machines.

## Remaining project integration

The unified heat executable supports --decomp serial and
--decomp strips. The standalone heat_strips executable is
retained for validation scripts.

Part 3 will add the 2D block decomposition.

Formal scaling measurements belong to Part 4.
