import csv
from pathlib import Path

with open("results/cross_vm_fast_network_model.csv") as f:
    links = list(csv.DictReader(f))

# Average cross-machine communication model.
ts = sum(float(x["startup_latency_ms"]) for x in links)
ts = ts / len(links) / 1000.0

# Convert microseconds per byte into seconds per double.
tw = sum(float(x["transfer_us_per_byte"]) for x in links)
tw = (tw / len(links)) * 8.0 / 1_000_000.0

print(f"Average startup latency: {ts:.6f} s")
print(f"Transfer cost per double: {tw:.9f} s")
print()
print("P    N      Strips (s)   Blocks (s)   Prediction")

results = []

for P, px, py in [(4, 2, 2), (8, 4, 2)]:
    for N in (512, 2048, 8192):
        strips = 2 * ts + 2 * N * tw
        blocks = 4 * ts + 2 * N * (1 / px + 1 / py) * tw
        winner = "strips" if strips < blocks else "blocks"

        print(f"{P:<4} {N:<6} {strips:<12.4f} "
              f"{blocks:<12.4f} {winner}")

        results.append({
            "P": P,
            "N": N,
            "predicted_strips_s": f"{strips:.9f}",
            "predicted_blocks_s": f"{blocks:.9f}",
            "predicted_winner": winner
        })

output = Path("results/part3_predictions_idealized.csv")

with output.open("w", newline="") as f:
    writer = csv.DictWriter(f, fieldnames=results[0].keys())
    writer.writeheader()
    writer.writerows(results)

print(f"\nSaved: {output}")
print("Note: idealized communication model, not measured run times.")
