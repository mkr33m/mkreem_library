"""Compare a fixed, pre-change revision with the working tree on identical input."""
import argparse
import os
from pathlib import Path
import statistics
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]
BASE = "484c3d931dba41afd2834566afc104034a124b9a"
HEADERS = ("Algorithm/Doubling", "Algorithm/BidirectionalDoubling", "Algorithm/SparseDoubling",
           "Algorithm/LazyDoubling", "Graph/FunctionalGraph", "Graph/FunctionalGraphMonoid",
           "Graph/FunctionalGraphGroup", "Graph/TreeDoubling", "Graph/Tree", "Graph/Graph",
           "DataStructure/UnionFind")
CASES = ("dense", "batch", "graph", "chain", "monoid", "group", "permutation", "tree",
         "sparse", "lazy", "dynamic", "updates")


def benchmark(tmp, repeat, base):
    if base is None:
        base = tmp / "base"
        for header in HEADERS:
            path = Path(header + ".hpp")
            (base / path).parent.mkdir(parents=True, exist_ok=True)
            (base / path).write_bytes(subprocess.check_output(
                ["git", "show", f"{BASE}:{path.as_posix()}"], cwd=ROOT))
    programs = {}
    for label, includes in (("before", base), ("after", ROOT)):
        exe = tmp / (label + (".exe" if os.name == "nt" else ""))
        flags = ["-DDOUBLING_BASELINE"] if label == "before" else []
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-O3", "-march=native",
                        "-DNDEBUG", *flags, "-I", str(includes), "-I", str(ROOT / "ac-library"),
                        "-x", "c++", "benchmarks/doubling_suite.cpp.in", "-o", str(exe)], cwd=ROOT, check=True)
        programs[label] = str(exe)

    print("case,version,build_clock_ms,run_clock_ms,linux_peak_KiB,checksum", flush=True)
    checks = {}
    for case in CASES:
        versions = ["after"] if case in ("dynamic", "updates") else ["before", "after"]
        rows = {v: [] for v in versions}
        for i in range(repeat):
            for v in (versions if i % 2 == 0 else versions[::-1]):
                result = subprocess.check_output([programs[v], case], text=True).split()
                key = {"monoid": "dense", "group": "dense", "dynamic": "dense",
                       "lazy": "sparse"}.get(case, case)
                if checks.setdefault(key, result[3]) != result[3]:
                    raise RuntimeError(f"checksum mismatch: {case} ({v})")
                rows[v].append([float(x) for x in result[:3]])
        for v in versions:
            build, run, kib = map(statistics.median, zip(*rows[v]))
            print(f"{case},{v},{build:.3f},{run:.3f},{int(kib)},{checks[key]}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repeat", type=int, default=5)
    parser.add_argument("--base", type=Path, help="existing source tree at " + BASE)
    args = parser.parse_args()
    if args.repeat < 1:
        parser.error("--repeat must be positive")
    with tempfile.TemporaryDirectory() as directory:
        benchmark(Path(directory), args.repeat, args.base.resolve() if args.base else None)
