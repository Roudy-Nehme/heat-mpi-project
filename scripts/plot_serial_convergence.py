import csv
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

with open("results/serial_convergence.csv", newline="") as f:
    rows = list(csv.DictReader(f))

h = [1.0 / int(row["N"]) for row in rows]
err_inf = [float(row["err_inf"]) for row in rows]
err_l2h = [float(row["err_l2h"]) for row in rows]

# Theoretical second-order reference line.
reference = [err_inf[0] * (x / h[0]) ** 2 for x in h]

plt.figure(figsize=(9, 6))
plt.loglog(h, err_inf, "o-", label="Maximum error (L_inf)")
plt.loglog(h, err_l2h, "s-", label="Discrete L2,h error")
plt.loglog(h, reference, "--", label="Reference O(h²)")

plt.xlabel("Grid spacing h = 1/N")
plt.ylabel("Numerical error")
plt.title("Case V: Serial Heat Solver Convergence (T = 0.05)")
plt.grid(True, which="both", alpha=0.3)
plt.legend()
plt.gca().invert_xaxis()
plt.tight_layout()

output = Path("results/plots/serial_convergence.png")
plt.savefig(output, dpi=180)
plt.close()

print(f"Graph saved successfully: {output}")
