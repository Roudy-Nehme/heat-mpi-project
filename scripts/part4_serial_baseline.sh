#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

HOST=$(hostname -s)
R=0.24
STEPS=500

if [ "$#" -eq 0 ]; then
    set -- 512
fi

OUT="results/raw/part4/${HOST}_serial_$(date +%Y%m%d_%H%M%S).csv"

echo "host,N,rep,r,steps,t_comp,t_comm,t_total" > "$OUT"

for N in "$@"; do
    for rep in 1 2 3; do
        echo "Running host=$HOST N=$N repetition=$rep"

        line=$(./heat --decomp serial --case 1 \
            --N "$N" --r "$R" --steps "$STEPS")

        echo "$line"

        times=$(echo "$line" | awk '
        {
            for (i=1; i<=NF; i++) {
                split($i, a, "=")
                f[a[1]]=a[2]
            }
            if (f["t_comp"]=="" || f["t_total"]=="" ||
                f["t_comm"]=="") exit 1
            print f["t_comp"] "," f["t_comm"] "," f["t_total"]
        }')

        echo "$HOST,$N,$rep,$R,$STEPS,$times" >> "$OUT"
    done
done

echo "Results saved to: $OUT"
