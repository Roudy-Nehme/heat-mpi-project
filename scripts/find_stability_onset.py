import struct
import subprocess
from pathlib import Path

N = 32
r = 0.2625
output = "/tmp/heat_stability_scan.bin"

for steps in range(1, 201):
    result = subprocess.run(
        [
            "/tmp/heat_unstable",
            "--decomp", "serial",
            "--case", "1",
            "--N", str(N),
            "--r", str(r),
            "--steps", str(steps),
            "--out", output,
        ],
        capture_output=True,
        text=True,
        check=True,
    )

    data = Path(output).read_bytes()
    values = struct.unpack(f"<{(N+1)**2}d", data)

    outside = [
        (i, j, values[j * (N+1) + i])
        for j in range(1, N)
        for i in range(1, N)
        if values[j * (N+1) + i] < 0
        or values[j * (N+1) + i] > 1
    ]

    if outside:
        print("First observed violation of [0,1]:")
        print("Step:", steps)
        print("Physical time:", steps * r / N**2)
        print("Number of affected interior nodes:", len(outside))
        print("First affected nodes (i, j, temperature):")
        for node in outside[:8]:
            print(node)
        break
else:
    print("No violation observed within 200 steps.")
