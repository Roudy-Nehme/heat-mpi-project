from pathlib import Path
import csv
import runpy
from statistics import median

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

data = runpy.run_path(
    "scripts/part4_communication_analysis.py"
)

groups = data["groups"]

out = Path("results/plots")
out.mkdir(parents=True, exist_ok=True)

raw = Path("results/part4_communication_per_run.csv")

with raw.open("w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow([
        "kind", "N", "P", "placement", "decomp",
        "rep", "t_total", "t_comp", "t_comm",
        "comm_percent"
    ])

    for key, reps in sorted(groups.items()):
        for rep, (total, comp, comm) in sorted(reps.items()):
            writer.writerow([
                *key, rep, total, comp, comm,
                100 * comm / total
            ])

print("Saved:", raw)

def plot_share(kind, grid_size=None):
    fig, ax = plt.subplots(figsize=(9, 5.5))

    for decomp, color in [
        ("strips", "tab:blue"),
        ("blocks", "tab:orange")
    ]:
        for placement, style in [
            ("slot", "-"),
            ("node", "--")
        ]:
            medians = []
            lower = []
            upper = []

            for P in range(1, 9):
                shares = [
                    100 * comm / total
                    for (k, N, p, m, d), reps in groups.items()
                    if k == kind
                    and p == P
                    and m == placement
                    and d == decomp
                    and (grid_size is None or N == grid_size)
                    for total, comp, comm in reps.values()
                ]

                if shares:
                    mid = median(shares)
                    medians.append(mid)
                    lower.append(mid - min(shares))
                    upper.append(max(shares) - mid)
                else:
                    medians.append(float("nan"))
                    lower.append(0)
                    upper.append(0)

            ax.errorbar(
                range(1, 9), medians,
                yerr=[lower, upper],
                marker="o",
                linestyle=style,
                color=color,
                capsize=3,
                label=f"{decomp} - {placement}"
            )

    ax.set_xlabel("Number of MPI processes (P)")
    ax.set_ylabel("Communication / total time (%)")
    ax.set_xticks(range(1, 9))
    ax.set_ylim(bottom=0)
    ax.grid(True, alpha=0.3)
    ax.legend()

    if kind == "strong":
        ax.set_title(
            f"Strong scaling: communication share, N={grid_size}"
        )
        filename = f"part4_comm_strong_N{grid_size}.png"
    else:
        ax.set_title("Weak scaling: communication share")
        filename = "part4_comm_weak.png"

    fig.tight_layout()
    fig.savefig(out / filename, dpi=200)
    plt.close(fig)

    print("Saved:", out / filename)

for N in (512, 2048, 8192):
    plot_share("strong", N)

plot_share("weak")

print("COMMUNICATION PLOTS: PASSED")
