"""Summarize bounded MiSTer runs, with load and steady-state separated."""
import csv
import math
import statistics
import sys
from pathlib import Path

print("scene     n   swaps/s    p50    p95    max  >25ms  CPUavg GPUavg   total_s")
for path in sorted(Path(sys.argv[1]).glob("*.csv")):
    with path.open() as f:
        rows = list(csv.DictReader(f))
    # For 5s tests compare the last 4s of simulation. For shorter tests
    # keep the second half. Don't remove outliers from the sample.
    sample = rows[-min(240, len(rows) - 60):] if len(rows) > 60 else rows[len(rows)//2:]
    ms = sorted(float(r['ms']) for r in sample)
    def avg(field):
        return statistics.mean([float(r[field]) for r in sample if r[field]] or [math.nan])
    print(f"{path.stem:7} {len(ms):4d} {1000/avg('ms'):9.2f} {statistics.median(ms):6.2f} "
          f"{ms[math.ceil(.95*len(ms))-1]:6.2f} {ms[-1]:6.2f} {sum(v>25 for v in ms):6d} "
          f"{avg('cpu_ms'):7.2f} {avg('core_ms'):6.2f} {sum(float(r['ms']) for r in rows)/1000:9.2f}")
