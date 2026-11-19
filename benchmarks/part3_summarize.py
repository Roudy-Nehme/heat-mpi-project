import csv
import statistics
import sys
from collections import defaultdict

if len(sys.argv) != 2:
    sys.exit("Usage: python3 benchmarks/part3_summarize.py FILE.csv")

groups = defaultdict(list)

with open(sys.argv[1], newline="") as f:
    for row in csv.DictReader(f):
        key = (int(row["P"]), int(row["N"]), row["decomp"])
        groups[key].append(float(row["t_total"]))

print("P  N     Mode     Runs   Median(ms)   Min(ms)   Max(ms)")

for (P, N, mode), times in sorted(groups.items()):
    print(
        f"{P:<2} {N:<5} {mode:<8} {len(times):<6} "
        f"{statistics.median(times)*1000:10.3f} "
        f"{min(times)*1000:9.3f} "
        f"{max(times)*1000:9.3f}"
    )
