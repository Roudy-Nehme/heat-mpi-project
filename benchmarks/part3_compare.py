import argparse
import csv
import subprocess
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("--P", type=int, default=2)
parser.add_argument("--N", type=int, action="append")
parser.add_argument("--steps", type=int, default=20)
parser.add_argument("--repeats", type=int, default=3)
parser.add_argument("--hosts", default="")
parser.add_argument("--oversubscribe", action="store_true")
args = parser.parse_args()

sizes = args.N or [512, 2048, 8192]
exe = str(Path.cwd() / "heat")

output = Path(
    f"results/raw/part3_P{args.P}_"
    f"{'cluster' if args.hosts else 'local'}.csv"
)
if args.oversubscribe:
    output = output.with_name(
        output.stem + "_oversubscribed.csv"
    )

output.parent.mkdir(parents=True, exist_ok=True)

fields = [
    "P", "N", "steps", "repeat", "decomp",
    "t_total", "t_comp", "t_comm"
]

with output.open("w", newline="") as f:
    writer = csv.DictWriter(f, fieldnames=fields)
    writer.writeheader()

    for N in sizes:
        for repeat in range(1, args.repeats + 1):
            for mode in ("strips", "blocks"):
                cmd = [
                    "mpirun", "-np", str(args.P),
                    "--bind-to", "none"
                ]

                if args.oversubscribe:
                    cmd.append("--oversubscribe")

                if args.hosts:
                    cmd += [
                        "--host", args.hosts,
                        "--map-by", "slot",
                        "--mca", "oob_tcp_if_include",
                        "tailscale0",
                        "--mca", "btl_tcp_if_include",
                        "tailscale0"
                    ]

                cmd += [
                    exe, "--decomp", mode,
                    "--case", "1",
                    "--N", str(N),
                    "--r", "0.2",
                    "--steps", str(args.steps)
                ]

                result = subprocess.run(
                    cmd, capture_output=True, text=True
                )

                if result.returncode:
                    print(result.stdout)
                    print(result.stderr)
                    raise SystemExit("MPI benchmark failed")

                lines = [
                    line for line in result.stdout.splitlines()
                    if line.startswith("decomp=")
                ]

                if len(lines) != 1:
                    raise SystemExit(
                        "Missing or duplicate timing summary"
                    )

                values = dict(
                    token.split("=", 1)
                    for token in lines[0].split()
                    if "=" in token
                )

                row = {
                    "P": args.P,
                    "N": N,
                    "steps": args.steps,
                    "repeat": repeat,
                    "decomp": mode,
                    "t_total": values["t_total"],
                    "t_comp": values["t_comp"],
                    "t_comm": values["t_comm"]
                }

                writer.writerow(row)
                f.flush()

                print(
                    f"PASS P={args.P} N={N} "
                    f"repeat={repeat} mode={mode} "
                    f"time={row['t_total']} s",
                    flush=True
                )

print(f"\nSaved: {output}")
