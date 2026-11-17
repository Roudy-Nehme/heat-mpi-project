# Part 0 — MPI Cluster Configuration

## Cluster Overview

The project uses three Ubuntu Server 24.04 virtual machines
running in VirtualBox. The machines communicate over Tailscale
and use Open MPI for distributed execution.

## Hardware Configuration

| Node | Hostname | Tailscale IP | CPU Model | vCPUs | VM RAM |
|---|---|---|---|---|---|
| Roudy | heat-roudy | 100.107.34.40 | Intel Core i5-12450H | 2 | 3.8 GiB |
| Bob | heat-ibrahim | 100.117.174.101 | Intel Core i7-13700H | 2 | 3.8 GiB |
| Charbel | heat-charbel | 100.114.232.2 | AMD Ryzen 7 5800H | 2 | 3.8 GiB |

The CPU models are those reported inside the virtual machines.
Each VM is allocated two virtual CPUs and approximately 3.8 GiB
of visible RAM.

## Software Environment

- Operating system: Ubuntu Server 24.04
- MPI implementation: Open MPI 4.1.6
- C++ compiler: GCC/G++ 13.3.0
- Build tools: CMake 3.28.3
- Version control: Git
- Network overlay: Tailscale

## MPI Configuration

All three VMs have an `mpi` account for distributed execution.
Passwordless SSH and multi-node MPI execution were tested.

The MPI hostfile assigns two process slots to each VM,
allowing up to six MPI ranks across the three nodes.

## Network Observations

Tailscale communication was observed using DERP relays on
tested connections, rather than direct peer-to-peer paths.

Cross-VM communication showed high latency and considerable
run-to-run variability. Detailed measurements, summaries,
model parameters, and plots are stored in the results directory.

The communication model is approximate and has limited
predictive accuracy for large messages on this network.

## MPI Communication Benchmark Results

We measured MPI ping-pong communication both within individual
VMs and between VMs connected through Tailscale.

For cross-VM communication, we collected three successful runs
per VM pair using 18 message sizes from 8 bytes to 1 MiB.

### Median Cross-VM Results at 1 MiB

| VM Pair | One-Way Time | Estimated Bandwidth |
|---|---:|---:|
| Roudy-Bob | 4.658 s | 0.225 MB/s |
| Roudy-Charbel | 4.000 s | 0.262 MB/s |
| Bob-Charbel | 3.665 s | 0.286 MB/s |

### Communication Model

We estimated communication time using:

    t_msg(m) = t_s + m * t_w

Here, t_s represents fixed startup latency and t_w represents
the estimated transfer time per byte.

At 1 MiB, the model prediction errors were:

- Roudy-Bob: 45.66%
- Roudy-Charbel: 19.28%
- Bob-Charbel: 34.30%

These relatively large errors indicate that the simple linear
model has limited predictive accuracy on our Tailscale network.

### Implications for the Heat Solver

Communication between different VMs was substantially slower
than communication within one VM. Frequent boundary exchanges
may therefore limit the speedup of the parallel heat solver.

The reported bandwidth values are estimates from ping-pong
timing, not independent network throughput measurements.

### Consolidated Communication Model Results

The following parameters are approximate estimates derived from
the MPI ping-pong benchmarks. Startup latency is t_s, and bandwidth
is the estimated effective bandwidth from the linear model.

| Communication Pair | t_s (microseconds) | Model Bandwidth (MB/s) | Tailscale Connection |
|---|---:|---:|---|
| Roudy (same VM) | 0.222 | 4086.409 | Local (not applicable) |
| Bob (same VM) | 0.584 | 2811.470 | Local (not applicable) |
| Charbel (same VM) | 0.187 | 4032.560 | Local (not applicable) |
| Roudy-Bob | 68166 | 0.156 | DERP (Paris) |
| Roudy-Charbel | 68238 | 0.223 | DERP (Frankfurt) |
| Bob-Charbel | 71636 | 0.216 | DERP (Frankfurt) |

Cross-VM Tailscale connection types were verified on
November 17, 2026. All three pairs used DERP relays during
these checks; direct peer-to-peer connections were not established.

Connection types can change over time. These checks document
the observed routing status, not necessarily the routing state
during every earlier benchmark run.

The linear communication model is approximate, particularly
for cross-VM traffic, where timing variability was substantial.
