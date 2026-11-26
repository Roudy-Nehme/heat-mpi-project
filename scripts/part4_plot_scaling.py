from pathlib import Path
import csv
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

source = Path("results/part4_communication_summary.csv")
out = Path("results/plots")
out.mkdir(parents=True, exist_ok=True)

with source.open(newline="") as f:
    rows = list(csv.DictReader(f))

data = {}

for r in rows:
    key = (
        r["kind"],
        int(r["N"]),
        int(r["P"]),
        r["placement"],
        r["decomp"]
    )
    data[key] = r

assert len(data) == 76
assert all(int(r["repetitions"]) == 3 for r in rows)

colors = {"strips": "tab:blue", "blocks": "tab:orange"}
styles = {"slot": "-", "node": "--"}

metrics = []

for N in (512, 2048, 8192):

    for metric in ("speedup", "efficiency"):

        fig, ax = plt.subplots(figsize=(9, 5.5))

        for decomp in ("strips", "blocks"):

            baseline = float(
                data["strong", N, 1, "slot", decomp]
                ["median_total_s"]
            )

            for placement in ("slot", "node"):

                ys = []

                for P in range(1, 9):

                    row = data.get(
                        ("strong", N, P, placement, decomp)
                    )

                    if row is None:
                        ys.append(float("nan"))
                        continue

                    total = float(row["median_total_s"])
                    speedup = baseline / total
                    efficiency = speedup / P

                    if metric == "speedup":
                        metrics.append([
                            N, P, placement, decomp,
                            total, speedup, efficiency
                        ])

                    ys.append(
                        speedup if metric == "speedup"
                        else efficiency
                    )

                ax.plot(
                    range(1, 9), ys,
                    marker="o",
                    color=colors[decomp],
                    linestyle=styles[placement],
                    label=f"{decomp} - {placement}"
                )

        ideal = (
            list(range(1, 9))
            if metric == "speedup"
            else [1] * 8
        )

        ax.plot(
            range(1, 9), ideal,
            "k:", label="Ideal"
        )

        ax.set_xlabel("MPI processes (P)")
        ax.set_ylabel(
            "Speed-up" if metric == "speedup"
            else "Efficiency"
        )
        ax.set_title(f"Strong scaling: {metric}, N={N}")
        ax.set_yscale("log")
        ax.set_xticks(range(1, 9))
        ax.grid(True, alpha=0.3)
        ax.legend()

        fig.tight_layout()

        path = out / f"part4_strong_{metric}_N{N}.png"
        fig.savefig(path, dpi=200)
        plt.close(fig)

        print("Saved:", path)

with open("results/part4_strong_metrics.csv", "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow([
        "N", "P", "placement", "decomp",
        "median_total_s", "speedup", "efficiency"
    ])
    writer.writerows(metrics)

print("Saved: results/part4_strong_metrics.csv")

fig, ax = plt.subplots(figsize=(9, 5.5))

for decomp in ("strips", "blocks"):

    baseline = float(
        data["weak", 1024, 1, "slot", decomp]
        ["median_total_s"]
    )

    for placement in ("slot", "node"):

        ys = []

        for P in range(1, 9):

            matches = [
                float(r["median_total_s"])
                for (k, N, p, m, d), r in data.items()
                if k == "weak"
                and p == P
                and m == placement
                and d == decomp
            ]

            ys.append(
                matches[0] if matches else float("nan")
            )

        ax.plot(
            range(1, 9), ys,
            marker="o",
            color=colors[decomp],
            linestyle=styles[placement],
            label=f"{decomp} - {placement}"
        )

    ax.axhline(
        baseline,
        color=colors[decomp],
        linestyle=":",
        label=f"Ideal {decomp}"
    )

ax.set_xlabel("MPI processes (P)")
ax.set_ylabel("Median execution time (s)")
ax.set_title("Weak scaling: approximately fixed work per process")
ax.set_yscale("log")
ax.set_xticks(range(1, 9))
ax.grid(True, alpha=0.3)
ax.legend()

fig.tight_layout()

path = out / "part4_weak_runtime.png"
fig.savefig(path, dpi=200)
plt.close(fig)

print("Saved:", path)
print("SCALING PLOTS: PASSED")
