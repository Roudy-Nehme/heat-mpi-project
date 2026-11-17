import csv
from collections import defaultdict
from pathlib import Path
from statistics import median

source = Path("results/cross_vm_fast_summary.csv")
output = Path("results/cross_vm_fast_network_model.csv")

groups = defaultdict(list)

with source.open(newline="") as f:
    for row in csv.DictReader(f):
        groups[row["pair"]].append({
            "bytes": int(row["bytes"]),
            "time_us": float(row["median_oneway_us"])
        })

results = []

for pair, rows in sorted(groups.items()):
    small = [r["time_us"] for r in rows
             if r["bytes"] <= 1024]

    large = [r for r in rows
             if r["bytes"] >= 65536]

    assert len(small) == 8
    assert len(large) == 5

    # Estimate startup overhead from small messages
    ts_us = median(small)

    # Estimate transfer time per byte from larger messages
    tw_us_per_byte = median(
        (r["time_us"] - ts_us) / r["bytes"]
        for r in large
    )

    assert tw_us_per_byte > 0

    model_bandwidth = 1 / tw_us_per_byte

    results.append([
        pair,
        round(ts_us / 1000, 3),
        round(tw_us_per_byte, 6),
        round(model_bandwidth, 3)
    ])

with output.open("w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow([
        "pair",
        "startup_latency_ms",
        "transfer_us_per_byte",
        "model_bandwidth_MBps"
    ])
    writer.writerows(results)

print("Network model saved:", output)
print()

for pair, startup, transfer, bandwidth in results:
    print(
        f"{pair}: "
        f"startup={startup:.3f} ms, "
        f"transfer={transfer:.6f} us/byte, "
        f"model bandwidth={bandwidth:.3f} MB/s"
    )
