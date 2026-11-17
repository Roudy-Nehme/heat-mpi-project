import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

source = Path("results/cross_vm_fast_summary.csv")
output = Path("results/plots")
output.mkdir(parents=True, exist_ok=True)

groups = {}

with source.open(newline="") as file:
    for row in csv.DictReader(file):
        pair = row["pair"]
        groups.setdefault(pair, []).append({
            "bytes": int(row["bytes"]),
            "latency_ms": float(row["median_oneway_us"]) / 1000,
            "bandwidth": float(row["median_bandwidth_MBps"])
        })

for pair in groups:
    groups[pair].sort(key=lambda x: x["bytes"])

plots = [
    ("latency_ms", "Median one-way latency (ms)",
     "cross_vm_latency.png"),
    ("bandwidth", "Estimated bandwidth (MB/s)",
     "cross_vm_bandwidth.png")
]

for metric, ylabel, filename in plots:
    fig, ax = plt.subplots(figsize=(9, 5))

    for pair, rows in groups.items():
        x = [r["bytes"] for r in rows]
        y = [r[metric] for r in rows]
        ax.plot(x, y, marker="o", markersize=3,
                linewidth=1.5, label=pair)

    ax.set_xscale("log", base=2)
    ax.set_yscale("log")
    ax.set_xlabel("Message size (bytes)")
    ax.set_ylabel(ylabel)
    ax.set_title("MPI cross-VM ping-pong: median of 3 runs")
    ax.grid(True, which="both", alpha=0.25)
    ax.legend()

    fig.tight_layout()
    fig.savefig(output / filename, dpi=180)
    plt.close(fig)
    print("Created:", output / filename)
