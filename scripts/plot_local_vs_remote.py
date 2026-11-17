import csv
from pathlib import Path
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

datasets = [
    ("results/local_vm_fast_summary.csv", "machine", "Same VM", "-"),
    ("results/cross_vm_fast_summary.csv", "pair", "Cross VM", "--")
]

series = []

for filename, name_column, category, linestyle in datasets:
    groups = defaultdict(list)

    with open(filename, newline="") as f:
        for row in csv.DictReader(f):
            groups[row[name_column]].append({
                "bytes": int(row["bytes"]),
                "latency": float(row["median_oneway_us"]),
                "bandwidth": float(row["median_bandwidth_MBps"])
            })

    for name, rows in groups.items():
        rows.sort(key=lambda r: r["bytes"])
        assert len(rows) == 18, f"{name}: expected 18 sizes"
        assert all(r["latency"] > 0 and r["bandwidth"] > 0 for r in rows)
        series.append((f"{category}: {name}", linestyle, rows))

output = Path("results/plots")
output.mkdir(parents=True, exist_ok=True)

plots = [
    ("latency", "Median one-way time (microseconds)",
     "local_vs_cross_vm_latency.png"),
    ("bandwidth", "Estimated bandwidth (MB/s)",
     "local_vs_cross_vm_bandwidth.png")
]

for metric, ylabel, filename in plots:
    fig, ax = plt.subplots(figsize=(10, 6))

    for label, linestyle, rows in series:
        ax.plot(
            [r["bytes"] for r in rows],
            [r[metric] for r in rows],
            label=label,
            linestyle=linestyle,
            marker="o",
            markersize=3
        )

    ax.set_xscale("log", base=2)
    ax.set_yscale("log")
    ax.set_xlabel("Message size (bytes)")
    ax.set_ylabel(ylabel)
    ax.set_title("MPI Ping-Pong: Same-VM vs Cross-VM Communication")
    ax.grid(True, which="both", alpha=0.25)
    ax.legend(fontsize=8)
    fig.tight_layout()

    fig.savefig(output / filename, dpi=180)
    plt.close(fig)
    print("Created:", output / filename)
