#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

passed=0

for N in 3 8 11 32; do
    for scenario in 1 2 V; do

        ./heat --decomp serial \
          --case "$scenario" \
          --N "$N" --r 0.2 --steps 25 \
          --out "$tmp/serial.bin" >/dev/null

        for P in 1 2 3 4; do
            for mode in strips blocks; do
                if [[ "$N" == 3 && ( "$P" == 3 || ( "$P" == 4 && "$mode" == strips ) ) ]]; then
                    continue
                fi

                mpirun --bind-to none -np "$P" \
                  ./heat --decomp "$mode" \
                  --case "$scenario" \
                  --N "$N" --r 0.2 --steps 25 \
                  --out "$tmp/parallel.bin" >/dev/null

                if ! cmp -s "$tmp/serial.bin" \
                            "$tmp/parallel.bin"; then
                    echo "FAIL N=$N P=$P case=$scenario mode=$mode"
                    exit 1
                fi

                echo "PASS N=$N P=$P case=$scenario mode=$mode"
                passed=$((passed + 1))
            done
        done
    done
done

echo "PART 3 LOCAL CORRECTNESS: $passed/87 PASSED"
