#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

N="${1:?Usage: script N P slot-or-node}"
P="${2:?Missing process count}"
MAP="${3:?Missing mapping}"

if [[ "$MAP" != "slot" && "$MAP" != "node" ]]; then
    echo "Mapping must be slot or node"
    exit 1
fi

RUN_DIR="results/raw/part4/strong_N${N}_P${P}_${MAP}_$(date +%Y%m%d_%H%M%S)"
mkdir -p "$RUN_DIR"

CSV="$RUN_DIR/timings.csv"

echo "decomp,N,P,map,rep,steps,r,t_total,t_comp,t_comm" > "$CSV"

for DECOMP in strips blocks; do
    for REP in 1 2 3; do
        echo "===== $DECOMP N=$N P=$P map=$MAP rep=$REP ====="

        OUTPUT=$(mpirun \
          --hostfile hosts_part4 \
          -np "$P" \
          --map-by "$MAP" \
          --mca oob_tcp_if_include tailscale0 \
          --mca btl_tcp_if_include tailscale0 \
          --mca btl tcp,self \
          ./heat --decomp "$DECOMP" \
          --case 1 --N "$N" --r 0.24 --steps 500 2>&1)

        printf '%s\n' "$OUTPUT" \
          > "$RUN_DIR/${DECOMP}_rep${REP}.log"

        LINE=$(printf '%s\n' "$OUTPUT" | grep '^decomp=' | head -1)
        echo "$LINE"

        TIMES=$(echo "$LINE" | awk '
        {
            for (i=1; i<=NF; i++) {
                split($i,a,"=")
                f[a[1]]=a[2]
            }
            if (f["t_total"]=="" ||
                f["t_comp"]=="" ||
                f["t_comm"]=="") exit 1
            print f["t_total"] "," f["t_comp"] "," f["t_comm"]
        }')

        echo "$DECOMP,$N,$P,$MAP,$REP,500,0.24,$TIMES" >> "$CSV"
    done
done

echo "===== RESULTS SAVED ====="
echo "$CSV"
