
#!/usr/bin/env python3
"""Resumable HEAT MPI Part 4 benchmark runner. Python 3 stdlib only.

Reads old local CSV files and distributed logs. Never deletes or overwrites them.
By default, prints status only. Use --run to execute missing repetitions.
"""
import argparse
import csv
import math
import re
import subprocess
import sys
from collections import defaultdict
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RAW = ROOT / "results/raw/part4"
AUTO = RAW / "automated"
STEPS, R = 500, 0.24
DECOMPS = ("strips", "blocks")
MAPS = ("slot", "node")
N_STRONG = (512, 2048, 8192)
LOCAL_RE = re.compile(r"^strong_N(\d+)_P(\d+)_(slot|node)_.+$")
OLD_LOG_RE = re.compile(r"^N(\d+)_P(\d+)_(slot|node)_(strips|blocks)_rep([123])(?:_.*)?\.log$")
AUTO_LOG_RE = re.compile(r"^(strong|weak)_N(\d+)_P(\d+)_(slot|node)_(strips|blocks)_rep([123])(?:_.*)?\.log$")
KV_RE = re.compile(r"\b([A-Za-z_]+)=([^\s]+)")


def weak_n(p):
    # Approximately 1024 x 1024 grid nodes per MPI rank.
    return round(1024 * math.sqrt(p))


def configurations():
    for kind in ("strong", "weak"):
        for p in range(1, 9):
            grids = N_STRONG if kind == "strong" else (weak_n(p),)
            for n in grids:
                for mapping in MAPS if p > 1 else ("slot",):
                    for decomp in DECOMPS:
                        yield (kind, n, p, mapping, decomp)


def valid_numbers(kv, kind, n, p, decomp):
    try:
        if kv.get("decomp") != decomp or int(kv["N"]) != n:
            return False
        if int(kv["P"]) != p or int(kv["steps"]) != STEPS:
            return False
        if abs(float(kv["r"]) - R) > 1e-8:
            return False
        return all(math.isfinite(float(kv[k])) and float(kv[k]) >= 0
                   for k in ("t_total", "t_comp", "t_comm"))
    except (ValueError, KeyError):
        return False


def valid_log(path, kind, n, p, decomp):
    try:
        content = path.read_text(errors="replace")
    except OSError:
        return False
    if ("Exit status: 255" in content or "Benchmark failed" in content
            or "MPI_ABORT" in content or "terminated by signal" in content):
        return False
    lines = [ln for ln in content.splitlines() if ln.startswith("decomp=")]
    if len(lines) != 1 or not valid_numbers(dict(KV_RE.findall(lines[0])), kind, n, p, decomp):
        return False
    if decomp == "blocks" and ("Initialization: PASSED" not in content
                               or "Halo exchange: PASSED" not in content):
        return False
    return True


def existing_runs():
    # Keyed by (kind, N, P, map, decomp, repetition), so duplicate reruns
    # cannot inflate the number of completed repetitions.
    existing = {}

    # Local CSVs from scripts/part4_strong_scaling.sh.
    for csv_path in sorted(RAW.glob("strong_N*_P*_*_*/timings.csv")):
        match = LOCAL_RE.fullmatch(csv_path.parent.name)
        if not match:
            continue
        n, p, mapping = int(match[1]), int(match[2]), match[3]
        try:
            with csv_path.open(newline="") as f:
                for row in csv.DictReader(f):
                    try:
                        rep = int(row["rep"])
                        decomp = row["decomp"]
                        if rep not in (1, 2, 3) or decomp not in DECOMPS:
                            continue
                        kv = dict(row)
                        if not valid_numbers(kv, "strong", n, p, decomp):
                            continue
                        key = ("strong", n, p, mapping, decomp, rep)
                        existing.setdefault(key, str(csv_path))
                    except (KeyError, ValueError):
                        continue
        except (OSError, csv.Error):
            continue

    # Older manually saved distributed logs; ignore unnamed duplicate logs.
    for path in sorted((RAW / "strong_distributed").glob("*.log")):
        match = OLD_LOG_RE.fullmatch(path.name)
        if not match:
            continue
        n, p, mapping, decomp, rep = int(match[1]), int(match[2]), match[3], match[4], int(match[5])
        key = ("strong", n, p, mapping, decomp, rep)
        if key not in existing and valid_log(path, "strong", n, p, decomp):
            existing[key] = str(path)

    # Only completed valid automatic logs count; .failed/.partial do not.
    for path in sorted(AUTO.glob("*.log")):
        match = AUTO_LOG_RE.fullmatch(path.name)
        if not match:
            continue
        kind, n, p, mapping, decomp, rep = match[1], int(match[2]), int(match[3]), match[4], match[5], int(match[6])
        key = (kind, n, p, mapping, decomp, rep)
        if key not in existing and valid_log(path, kind, n, p, decomp):
            existing[key] = str(path)
    return existing


def hosts_for(p, mapping):
    hostfile = ROOT / "hosts_part4"
    hosts = []
    for raw_line in hostfile.read_text().splitlines():
        line = raw_line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        slots = next((int(x.partition("=")[2]) for x in parts[1:] if x.startswith("slots=")), 1)
        hosts.append((parts[0], slots))
    if len(hosts) != 3 or [s for _, s in hosts] != [3, 2, 3]:
        raise RuntimeError("Expected 3 cluster hosts with slots=3,2,3 in hosts_part4")
    if mapping == "node":
        chosen = hosts[:1] if p == 1 else (hosts[:2] if p == 2 else hosts)
    else:
        chosen, capacity = [], 0
        for host in hosts:
            if capacity >= p:
                break
            chosen.append(host)
            capacity += host[1]
    if sum(s for _, s in chosen) < p:
        raise RuntimeError("Not enough available vCPU slots")
    AUTO.mkdir(parents=True, exist_ok=True)
    path = AUTO / f"hosts_P{p}_{mapping}"
    content = "".join(f"{name} slots={slots}\n" for name, slots in chosen)
    if not path.exists() or path.read_text() != content:
        path.write_text(content)
    return path


def run_one(conf, rep, timeout):
    kind, n, p, mapping, decomp = conf
    hostfile = hosts_for(p, mapping)
    ts = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
    base = f"{kind}_N{n}_P{p}_{mapping}_{decomp}_rep{rep}_{ts}"
    temp = AUTO / f"{base}.partial"
    log = AUTO / f"{base}.log"
    failed = AUTO / f"{base}.failed"
    command = ["timeout", "--signal=TERM", "--kill-after=30s", str(timeout), "mpirun",
               "--hostfile", str(hostfile), "-np", str(p),
               "--map-by", mapping,
               "--mca", "oob_tcp_if_include", "tailscale0",
               "--mca", "btl_tcp_if_include", "tailscale0",
               "--mca", "btl", "tcp,self",
               "./heat", "--decomp", decomp, "--case", "1",
               "--N", str(n), "--r", str(R), "--steps", str(STEPS)]
    print(f"RUN {kind} N={n} P={p} {mapping} {decomp} rep={rep}", flush=True)
    print("Hostfile:", hostfile, flush=True)
    try:
        with temp.open("w") as f:
            result = subprocess.run(command, cwd=ROOT, stdout=f, stderr=subprocess.STDOUT)
        if result.returncode == 0 and valid_log(temp, kind, n, p, decomp):
            temp.rename(log)
            for line in log.read_text(errors="replace").splitlines():
                if line.startswith("decomp="):
                    print(line, flush=True)
            print("PASS:", log, flush=True)
            return True
        temp.rename(failed)
        print(f"FAILED (exit={result.returncode}): {failed}", file=sys.stderr, flush=True)
        return False
    except KeyboardInterrupt:
        print(f"Interrupted; incomplete log retained at {temp}", file=sys.stderr)
        raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--run", action="store_true", help="Execute missing runs; default is status only")
    parser.add_argument("--kind", choices=("strong", "weak", "all"), default="all")
    parser.add_argument("--N", type=int, help="Filter grid size")
    parser.add_argument("--P", type=int, help="Filter process count")
    parser.add_argument("--map", choices=MAPS, help="Filter process placement")
    parser.add_argument("--decomp", choices=DECOMPS, help="Filter decomposition")
    parser.add_argument("--limit", type=int, default=2, help="Maximum runs this invocation (default 2)")
    parser.add_argument("--timeout", type=int, default=3600, help="Seconds per run (default 3600)")
    args = parser.parse_args()
    if args.limit < 1 or args.timeout < 1:
        parser.error("--limit and --timeout must be positive")
    configs = [conf for conf in configurations()
               if (args.kind == "all" or conf[0] == args.kind)
               and (args.N is None or conf[1] == args.N)
               and (args.P is None or conf[2] == args.P)
               and (args.map is None or conf[3] == args.map)
               and (args.decomp is None or conf[4] == args.decomp)]
    if not configs:
        parser.error("No matching configurations; check N/P/placement filters")
    existing = existing_runs()
    missing = [(conf, rep) for conf in configs for rep in (1, 2, 3)
               if (*conf, rep) not in existing]
    expected = len(configs) * 3
    print(f"Plan: {len(configs)} configurations × 3 = {expected} repetitions")
    print(f"Recognized valid completed repetitions: {expected - len(missing)}")
    print(f"Remaining: {len(missing)}")
    print("Next missing:")
    for conf, rep in missing[:min(10, len(missing))]:
        print(f"  {conf[0]} N={conf[1]} P={conf[2]} {conf[3]} {conf[4]} rep={rep}")
    if not args.run:
        print("STATUS ONLY: no benchmark launched. Use --run to execute missing repetitions.")
        return 0
    if not (ROOT / "heat").exists():
        print("ERROR: ./heat missing", file=sys.stderr)
        return 1
    for conf, rep in missing[:args.limit]:
        if not run_one(conf, rep, args.timeout):
            print("Stopped at first failure; fix connectivity and rerun to resume.", file=sys.stderr)
            return 1
    print("Batch completed successfully. Re-run to continue with remaining measurements.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
