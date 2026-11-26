#!/usr/bin/env python3

import csv
import glob
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

HOSTS = ["heat-roudy", "heat-ibrahim", "heat-charbel"]
SIZES = [512, 1024, 2048, 4096, 8192]
STEPS = 500
R = 0.24

measurements = defaultdict(list)

for filename in sorted(glob.glob("results/raw/part4/*_serial_*.csv")):
    with open(filename, newline="") as file:
        for row in csv.DictReader(file):
            host = row["host"]
            n = int(row["N"])

            if host not in HOSTS or n not in SIZES:
                continue

            if int(row["steps"]) != STEPS:
                raise ValueError(f"Wrong step count in {filename}")

            if abs(float(row["r"]) - R) > 1e-12:
                raise ValueError(f"Wrong r in {filename}")

            measurements[(host, n)].append(float(row["t_comp"]))

summary = []

for host in HOSTS:
    for n in SIZES:
        values = measurements[(host, n)]

        if len(values) != 3:
            raise ValueError(
                f"Expected 3 measurements for {host}, N={n}; "
                f"found {len(values)}"
            )

        median = statistics.median(values)
        t_step = median / STEPS

        # Only interior grid nodes are updated.
        nodes = (n - 1) ** 2
        t_node = t_step / nodes

        spread_percent = (
            (max(values) - min(values)) / median * 100
        )

        summary.append({
            "host": host,
            "N": n,
            "median_t_comp_s": median,
            "min_t_comp_s": min(values),
            "max_t_comp_s": max(values),
            "spread_percent": spread_percent,
            "time_per_step_s": t_step,
            "time_per_node_ns": t_node * 1e9,
            "node_updates_per_second": nodes / t_step
        })

output = Path("results/part4_serial_summary.csv")

with output.open("w", newline="") as file:
    writer = csv.DictWriter(
        file, fieldnames=list(summary[0].keys())
    )
    writer.writeheader()
    writer.writerows(summary)

print("===== SERIAL BASELINE SUMMARY =====")

for item in summary:
    print(
        f"{item['host']:15s} "
        f"N={item['N']:5d} "
        f"median={item['median_t_comp_s']:10.4f}s "
        f"spread={item['spread_percent']:6.2f}% "
        f"step={item['time_per_step_s']:.6f}s"
    )

plt.figure(figsize=(9, 6))

for host in HOSTS:
    rows = [row for row in summary if row["host"] == host]

    x = [row["N"] for row in rows]
    y = [row["time_per_step_s"] * 1000 for row in rows]

    plt.plot(x, y, marker="o", linewidth=2, label=host)

plt.xscale("log", base=2)
plt.yscale("log")
plt.xticks(SIZES, [str(n) for n in SIZES])

plt.xlabel("Grid size N")
plt.ylabel("Median computation time per step (ms)")
plt.title("Part 4 - Serial Baseline Performance")
plt.grid(True, which="both", alpha=0.3)
plt.legend()
plt.tight_layout()

plotfile = "results/plots/part4_serial_baseline.png"
plt.savefig(plotfile, dpi=200)

print()
print("Saved:", output)
print("Saved:", plotfile)
print("Validated measurements:", sum(map(len, measurements.values())))
