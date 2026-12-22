"""Distribute regression suites by runtime, then run two at a time per shard."""

from concurrent.futures import ThreadPoolExecutor, as_completed
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import time


# Rounded seconds from CI runs 51009069653 and 51012233695.
# These are scheduling hints only. Discover suites from the checkout each time.
SECONDS = {
    "aho_corasick": 26, "binom": 15, "enumeration": 16, "factorization": 14,
    "geometry": 16, "graph": 14, "grid": 6, "includes": 9, "infrastructure": 1,
    "integer_math": 9, "lis": 53, "matrix": 26, "mo": 14, "rolling_hash": 40,
    "search": 9, "segtree": 7, "transforms": 19,
}


def partition(suites, count):
    if not 1 <= count <= len(suites):
        raise ValueError("expected at least one regression suite per shard")
    groups = [[] for _ in range(count)]
    loads = [0] * count
    for suite in sorted(suites, key=lambda p: (-SECONDS.get(p.stem, 15), p.name)):
        index = loads.index(min(loads))
        groups[index].append(suite)
        loads[index] += SECONDS.get(suite.stem, 15)
    return groups


def run_suite(suite, log):
    start = time.monotonic()
    with TemporaryDirectory(dir=os.getenv("RUNNER_TEMP")) as tmp, log.open("wb") as output:
        result = subprocess.run(
            ["bash", "-euo", "pipefail", str(suite)],
            env=dict(os.environ, RUNNER_TEMP=tmp, TMPDIR=tmp),
            stdout=output, stderr=subprocess.STDOUT,
        )
    return result.returncode, time.monotonic() - start


def run_shard(index, count):
    if not 0 <= index < count:
        raise ValueError("invalid regression shard index")
    suites = list(Path(".github/ci/regression").glob("*.sh"))
    selected = partition(suites, count)[index]
    print(f"Shard {index}/{count} ({len(selected)} of {len(suites)}):",
          *(suite.name for suite in selected), flush=True)
    failed = False
    # Keep compiler memory bounded and GitHub log groups separate.
    with TemporaryDirectory() as tmp, ThreadPoolExecutor(max_workers=2) as pool:
        tasks = {pool.submit(run_suite, suite, Path(tmp) / suite.name): suite for suite in selected}
        for task in as_completed(tasks):
            suite = tasks[task]
            status, seconds = task.result()
            print(f"::group::{suite} ({seconds:.1f}s)", flush=True)
            with (Path(tmp) / suite.name).open(encoding="utf-8", errors="replace") as output:
                shutil.copyfileobj(output, sys.stdout)
            print("\n::endgroup::", flush=True)
            if status:
                print(f"::error file={suite}::Regression failed (exit {status})")
                failed = True
    return int(failed)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: regression_shards.py INDEX COUNT")
    sys.exit(run_shard(int(sys.argv[1]), int(sys.argv[2])))
