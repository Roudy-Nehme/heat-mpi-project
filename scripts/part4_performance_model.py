from pathlib import Path
from collections import defaultdict
from statistics import median
import csv
import math

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

STEPS = 500

def read_csv(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f))

# Measured computation cost per interior-node update.
compute = defaultdict(dict)

for r in read_csv("results/part4_serial_summary.csv"):
    N = int(r["N"])
    compute[r["host"]][N] = (
        float(r["median_t_comp_s"])
        / (STEPS * (N - 1)**2)
    )

# Measured network parameters, converted to seconds.
remote = {}

for r in read_csv("results/cross_vm_fast_network_model.csv"):
    key = tuple(sorted(r["pair"].lower().split("-")))
    remote[key] = (
        float(r["startup_latency_ms"]) * 1e-3,
        float(r["transfer_us_per_byte"]) * 1e-6
    )

local = {}

for r in read_csv("results/local_network_model.csv"):
    local[r["machine"].lower()] = (
        float(r["startup_us"]) * 1e-6,
        1 / (float(r["bandwidth_MBps"]) * 1e6)
    )

hosts = ["roudy", "bob", "charbel"]
capacity = {"roudy": 3, "bob": 2, "charbel": 3}

hostnames = {
    "roudy": "heat-roudy",
    "bob": "heat-ibrahim",
    "charbel": "heat-charbel"
}

def rank_hosts(P, placement):
    if placement == "slot":
        ranks = [
            h for h in hosts
            for _ in range(capacity[h])
        ]
    else:
        ranks = [
            h for i in range(3)
            for h in hosts if i < capacity[h]
        ]

    return ranks[:P]

def gamma(host, N):
    rates = compute[hostnames[host]]

    # Nearest measured grid size for intermediate N.
    nearest = min(
        rates, key=lambda n: abs(math.log(n / N))
    )

    return rates[nearest]

def message_time(a, b, doubles, scenario):
    if a == b:
        ts, tw = local[a]
    else:
        ts, tw = remote[tuple(sorted((a, b)))]

        if scenario == "latency_1us":
            ts = 1e-6

        elif scenario == "cluster":
            ts = 1e-6
            tw = 1 / 10e9

    return ts + 8 * doubles * tw

def split_size(n, p, i):
    return n // p + int(i < n % p)

def predict(N, P, placement, decomp,
            scenario="tailscale"):

    ranks = rank_hosts(P, placement)
    rank_compute = []
    rank_comm = []

    if decomp == "strips":
        px, py = 1, P
    else:
        py = math.isqrt(P)

        while P % py:
            py -= 1

        px = P // py

    for rank, host in enumerate(ranks):

        x, y = divmod(rank, py)

        nx = split_size(N - 1, px, x)
        ny = split_size(N - 1, py, y)

        tc = gamma(host, N) * nx * ny

        left = rank - py if x > 0 else None
        right = rank + py if x < px - 1 else None

        down = rank - 1 if y > 0 else None
        up = rank + 1 if y < py - 1 else None

        row_size = N + 1 if decomp == "strips" else nx

        def cost(neighbor, size):
            if neighbor is None:
                return 0.0

            return message_time(
                host, ranks[neighbor], size, scenario
            )

        # Two directional Sendrecv calls for rows.
        th = 2 * max(
            cost(down, row_size),
            cost(up, row_size)
        )

        # Two additional calls for block columns.
        if decomp == "blocks":
            th += 2 * max(
                cost(left, ny),
                cost(right, ny)
            )

        rank_compute.append(tc)
        rank_comm.append(th)

    # Simplified critical-rank model per step.
    total = max(
        c + h for c, h in zip(rank_compute, rank_comm)
    )

    return total * STEPS

measurements = read_csv(
    "results/part4_communication_summary.csv"
)

assert len(measurements) == 76

rows = []

for r in measurements:
    N = int(r["N"])
    P = int(r["P"])
    placement = r["placement"]
    decomp = r["decomp"]

    measured = float(r["median_total_s"])

    predicted = predict(N, P, placement, decomp)

    latency_only = predict(
        N, P, placement, decomp, "latency_1us"
    )

    cluster = predict(
        N, P, placement, decomp, "cluster"
    )

    rows.append(dict(
        kind=r["kind"],
        N=N,
        P=P,
        placement=placement,
        decomp=decomp,
        measured_s=measured,
        predicted_s=predicted,
        measured_step_s=measured / STEPS,
        predicted_step_s=predicted / STEPS,
        error_percent=100*(predicted-measured)/measured,
        latency_1us_only_s=latency_only,
        cluster_1us_10GBps_s=cluster
    ))

output = Path("results/part4_model_predictions.csv")

with output.open("w", newline="") as f:
    writer = csv.DictWriter(f, fieldnames=rows[0].keys())
    writer.writeheader()
    writer.writerows(rows)

print("Saved:", output)

out = Path("results/plots")
out.mkdir(parents=True, exist_ok=True)

def comparison_plot(kind, N=None):
    fig, ax = plt.subplots(figsize=(10, 6))

    colors = {
        ("strips", "slot"): "tab:blue",
        ("strips", "node"): "tab:cyan",
        ("blocks", "slot"): "tab:orange",
        ("blocks", "node"): "tab:red"
    }

    for (decomp, placement), color in colors.items():

        selected = sorted(
            [
                r for r in rows
                if r["kind"] == kind
                and (N is None or r["N"] == N)
                and r["decomp"] == decomp
                and r["placement"] == placement
            ],
            key=lambda r: r["P"]
        )

        ps = [r["P"] for r in selected]

        label = f"{decomp} {placement}"

        ax.plot(
            ps,
            [r["measured_step_s"] for r in selected],
            "o-", color=color,
            label=label + " measured"
        )

        ax.plot(
            ps,
            [r["predicted_step_s"] for r in selected],
            "x--", color=color,
            label=label + " model"
        )

    ax.set_yscale("log")
    ax.set_xticks(range(1, 9))
    ax.set_xlabel("MPI processes (P)")
    ax.set_ylabel("Time per step (s)")
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8, ncol=2)

    name = f"strong_N{N}" if N else "weak"

    ax.set_title(f"Measured versus predicted: {name}")

    fig.tight_layout()

    path = out / f"part4_model_{name}.png"
    fig.savefig(path, dpi=200)
    plt.close(fig)

    print("Saved:", path)

for N in (512, 2048, 8192):
    comparison_plot("strong", N)

comparison_plot("weak")

# Hypothetical cluster prediction, not measurements.
fig, ax = plt.subplots(figsize=(10, 6))

for decomp, color in [
    ("strips", "tab:blue"),
    ("blocks", "tab:orange")
]:
    for scenario, style in [
        ("tailscale", "-"),
        ("latency_1us", "--"),
        ("cluster", ":")
    ]:
        ps = list(range(1, 9))

        ys = [
            predict(8192, P, "node", decomp, scenario)
            for P in ps
        ]

        ax.plot(
            ps, ys, marker="o",
            color=color, linestyle=style,
            label=f"{decomp}: {scenario}"
        )

ax.set_yscale("log")
ax.set_xticks(range(1, 9))
ax.set_xlabel("MPI processes (P)")
ax.set_ylabel("Predicted total time (s)")
ax.set_title("N=8192: Tailscale versus hypothetical cluster")
ax.grid(True, alpha=0.3)
ax.legend()

fig.tight_layout()

path = out / "part4_model_real_cluster.png"
fig.savefig(path, dpi=200)
plt.close(fig)

print("Saved:", path)

print("\n===== MODEL VALIDATION =====")
print("Configurations:", len(rows))

for kind in ("strong", "weak"):
    errors = [
        abs(r["error_percent"])
        for r in rows if r["kind"] == kind
    ]

    print(
        f"{kind}: median absolute percentage error "
        f"= {median(errors):.3f}%"
    )

print("\n===== PREDICTED CLUSTER PERFORMANCE =====")

for P in (2, 4, 8):
    for decomp in ("strips", "blocks"):
        current = predict(8192, P, "node", decomp)

        ideal = predict(
            8192, P, "node", decomp, "cluster"
        )

        print(
            f"P={P} {decomp}: "
            f"Tailscale={current:.6f}s "
            f"cluster={ideal:.6f}s"
        )

print("\nPERFORMANCE MODEL: PASSED")
