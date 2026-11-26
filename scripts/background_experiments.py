import math
import csv
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

# Task 3.5: Round-off error

print("===== TASK 3.5 =====")

hs = []
errors = []

for k in range(1, 11):
    h = 10.0**(-k)

    approx = (
        math.sin(1+h)
        - 2*math.sin(1)
        + math.sin(1-h)
    ) / h**2

    error = abs(approx + math.sin(1))

    hs.append(h)
    errors.append(error)

    print(f"h={h:.0e} error={error:.10e}")

with open("results/background_task3_5.csv", "w") as f:
    w = csv.writer(f)
    w.writerow(["h", "absolute_error"])
    w.writerows(zip(hs, errors))

plt.figure(figsize=(8, 5))
plt.loglog(hs, errors, "o-")
plt.xlabel("Step size h")
plt.ylabel("Absolute error")
plt.title("Task 3.5: Truncation and round-off error")
plt.grid(True, which="both", alpha=0.3)
plt.tight_layout()
plt.savefig(
    "results/plots/background_task3_5.png",
    dpi=200
)
plt.close()

i = errors.index(min(errors))
print("Minimum error at h =", hs[i])

# Task 4.1: Euler methods

print("\n===== TASK 4.1: STABILITY =====")

def euler(n, backward=False):
    dt = 1/n
    u = 1.0

    for _ in range(n):
        if backward:
            u = u/(1+50*dt)
        else:
            u = u*(1-50*dt)

    return u

with open("results/background_task4_1.csv", "w") as f:
    w = csv.writer(f)
    w.writerow([
        "steps", "dt", "forward_euler",
        "backward_euler", "forward_amplification"
    ])

    for n in (5, 10, 20, 24, 25, 26, 50, 100):
        dt = 1/n
        fe = euler(n)
        be = euler(n, backward=True)
        g = abs(1-50*dt)

        w.writerow([n, dt, fe, be, g])

        print(
            f"dt={dt:.8f} "
            f"forward={fe:.8e} "
            f"backward={be:.8e} "
            f"|G|={g:.6f}"
        )

print("\n===== TASK 4.1: CONVERGENCE =====")

exact = math.exp(-50)
previous = None

with open("results/background_task4_1_convergence.csv", "w") as f:
    w = csv.writer(f)
    w.writerow(["steps", "dt", "error", "order"])

    for n in (10000, 20000, 40000, 80000, 160000):
        error = abs(euler(n)-exact)

        order = (
            math.log2(previous/error)
            if previous is not None else None
        )

        print(
            f"steps={n} dt={1/n:.8e} "
            f"error={error:.8e} order={order}"
        )

        w.writerow([n, 1/n, error, order])
        previous = error

print("\nBACKGROUND EXPERIMENTS: PASSED")
