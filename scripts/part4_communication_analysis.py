from pathlib import Path
from collections import defaultdict
from statistics import median
import csv
import re
import math

source = Path("results/raw/part4")
output = Path("results/part4_communication_summary.csv")

groups = defaultdict(dict)

for path in sorted(source.rglob("*.log")):
    name = path.name

    if path.parent.name == "strong_distributed":
        name = "strong_" + name

    elif re.fullmatch(r"(strips|blocks)_rep\d+\.log", name):
        prefix = re.match(
            r"strong_N\d+_P\d+_(slot|node)",
            path.parent.name
        )
        if prefix:
            name = prefix.group() + "_" + name

    match = re.fullmatch(
        r"(strong|weak)_N(\d+)_P(\d+)_(slot|node)_"
        r"(strips|blocks)_rep(\d+)(?:_.*)?\.log",
        name
    )

    if not match:
        print("Skipped unrecognized:", path.name)
        continue

    timings = re.findall(
        r"t_total=([\d.eE+-]+)\s+"
        r"t_comp=([\d.eE+-]+)\s+"
        r"t_comm=([\d.eE+-]+)",
        path.read_text(errors="replace")
    )

    if len(timings) != 1:
        print("Skipped invalid:", path.name)
        continue

    kind, N, P, placement, decomp, rep = match.groups()
    key = (kind, int(N), int(P), placement, decomp)
    rep = int(rep)
    values = tuple(map(float, timings[0]))

    if not all(math.isfinite(v) for v in values):
        raise RuntimeError(f"Invalid timing: {path}")

    if values[0] <= 0 or min(values) < 0:
        raise RuntimeError(f"Invalid timing: {path}")

    if rep in groups[key] and groups[key][rep] != values:
        raise RuntimeError(f"Conflicting duplicate: {path}")

    groups[key][rep] = values

rows = []

for (kind, N, P, placement, decomp), reps in sorted(groups.items()):
    if set(reps) != {1, 2, 3}:
        raise RuntimeError(f"Incomplete: {kind, N, P, placement, decomp}")

    totals, comps, comms = zip(*reps.values())
    shares = [100*c/t for t, _, c in reps.values()]

    rows.append(dict(
        kind=kind, N=N, P=P,
        placement=placement, decomp=decomp,
        repetitions=len(reps),
        median_total_s=median(totals),
        median_comp_s=median(comps),
        median_comm_s=median(comms),
        median_comm_percent=median(shares),
        min_total_s=min(totals),
        max_total_s=max(totals)
    ))

count = sum(r["repetitions"] for r in rows)

print("Valid measurements:", count)
print("Configurations:", len(rows))

if count != 228 or len(rows) != 76:
    raise SystemExit("CHECK REQUIRED: summary preserved")

with output.open("w", newline="") as f:
    writer = csv.DictWriter(f, fieldnames=rows[0].keys())
    writer.writeheader()
    writer.writerows(rows)

print("Incomplete configurations: 0")
print("Saved:", output)
print("CONSOLIDATION: PASSED")
