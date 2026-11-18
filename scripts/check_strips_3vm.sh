#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT

{
    for P in 3 4; do
        if [ "$P" -eq 3 ]; then
            hosts="100.107.34.40:1,100.117.174.101:1,100.114.232.2:1"
        else
            hosts="100.107.34.40:2,100.117.174.101:1,100.114.232.2:1"
        fi
        for case in 1 2 V; do
        echo "===== Three-VM test: case=$case ====="

        ./heat --decomp serial \
          --case "$case" --N 11 --r 0.2 --steps 8 \
          --out "$tmpdir/serial.bin"

        mpirun \
          --host "$hosts" \
          -np "$P" \
          --map-by slot \
          --bind-to none \
          --mca oob_tcp_if_include tailscale0 \
          --mca btl_tcp_if_include tailscale0 \
          /home/mpi/heat-mpi/heat \
          --decomp strips \
          --case "$case" --N 11 --r 0.2 --steps 8 \
          --out "$tmpdir/mpi.bin"

        cmp "$tmpdir/serial.bin" "$tmpdir/mpi.bin"

        echo "PASS P=$P case=$case: bit-for-bit identical"
        done
    done
} 2>&1 | tee results/part2_3vm_validation.log
