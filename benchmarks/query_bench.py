#!/usr/bin/env python3
"""Compare the same three Verify programs in two trusted source trees.

    python3 benchmarks/query_bench.py ../old . --cxx g++ --json results.json

実行時間はプロセスの起動・構築・入出力を含み、コンパイル・入力生成・出力検査を除く。
提出は行わず、ローカルで旧版の出力と比較する。
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import random
import shlex
import statistics
import subprocess
import sys
import tempfile
import time


PROBLEMS = {
    "unionfind": "unionfind",
    "staticrmq": "array_tools",
    "point_add_range_sum": "array_tools",
}


def generate(path, name, n, q, seed):
    rng = random.Random(seed)
    answers = 0
    with path.open("w", encoding="ascii", newline="\n") as out:
        out.write(f"{n} {q}\n")
        if name != "unionfind":
            out.write(" ".join(str(rng.randrange(10**9 + 1)) for _ in range(n)) + "\n")
        for i in range(q):
            # 先頭は必ず照会。残りは更新と照会をほぼ半々にする。
            query = i == 0 or name == "staticrmq" or rng.getrandbits(1)
            answers += int(query)
            if name == "unionfind":
                out.write(f"{int(query)} {rng.randrange(n)} {rng.randrange(n)}\n")
            elif not query:
                out.write(f"0 {rng.randrange(n)} {rng.randrange(10**9 + 1)}\n")
            else:
                l, r = sorted((rng.randrange(n), rng.randrange(n)))
                prefix = "1 " if name == "point_add_range_sum" else ""
                out.write(f"{prefix}{l} {r + 1}\n")
    return answers


def measure(name, args, tmp):
    driver = Path("tests/verify") / PROBLEMS[name] / f"{name}.test.cpp"
    bins = []
    for label, root in (("base", args.base), ("candidate", args.candidate)):
        exe = tmp / f"{name}-{label}.exe"
        subprocess.run([args.cxx, *args.flags, root / driver, "-o", exe],
                       check=True, timeout=120, stdout=sys.stderr)
        bins.append(exe)

    data, output = tmp / "input", tmp / "output"
    count = generate(data, name, args.n, args.q, args.seed)
    samples = [[], []]
    expected = None
    # 0 回目はウォームアップ。以降は新旧の実行順を交互にする。
    for trial in range(args.repeat + 1):
        for index in ((1, 0) if trial % 2 else (0, 1)):
            with data.open("rb") as src, output.open("wb") as dst:
                start = time.perf_counter_ns()
                # POSIX で timeout 指定時のポーリング待ちを計測に含めない。
                subprocess.run([bins[index]], stdin=src, stdout=dst, check=True)
                elapsed = (time.perf_counter_ns() - start) / 1e6
            actual = output.read_bytes()
            if expected is None:
                if actual.count(b"\n") != count:
                    raise ValueError(f"{name} expected {count} lines of output")
                expected = actual
            elif actual != expected:
                raise ValueError(f"{name} output mismatch in {bins[index].name}, trial {trial}")
            if trial:
                samples[index].append(elapsed)
    base, candidate = map(statistics.median, samples)
    print(f"{name:22} {base:9.3f} ms -> {candidate:9.3f} ms  {base / candidate:.3f}x",
          file=sys.stderr)
    return {
        "input_sha256": hashlib.sha256(data.read_bytes()).hexdigest(),
        "output_sha256": hashlib.sha256(expected).hexdigest(),
        "answers": count,
        "base_ms": samples[0],
        "candidate_ms": samples[1],
        "base_median_ms": base,
        "candidate_median_ms": candidate,
        "speedup": base / candidate,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    parser.add_argument("--flags", default="-std=gnu++17 -O2 -DNDEBUG")
    parser.add_argument("-n", "--n", type=int, default=500000)
    parser.add_argument("-q", "--q", type=int, default=500000)
    parser.add_argument("--seed", type=int, default=1226)
    parser.add_argument("-r", "--repeat", type=int, default=6)
    parser.add_argument("--json", type=Path, help="write JSON to a file instead of stdout")
    args = parser.parse_args()
    if min(args.n, args.q, args.repeat) < 1:
        parser.error("n, q and repeat must be positive")
    args.flags = shlex.split(args.flags)
    version = subprocess.check_output([args.cxx, "--version"], timeout=15)
    report = {
        "compiler": version.decode(errors="replace").splitlines()[0],
        "flags": args.flags,
        "n": args.n, "q": args.q, "seed": args.seed, "repeat": args.repeat,
    }
    with tempfile.TemporaryDirectory(prefix="query-bench-") as tmp:
        report["results"] = {name: measure(name, args, Path(tmp)) for name in PROBLEMS}
    result = json.dumps(report, indent=2)
    if args.json:
        args.json.write_text(result + "\n", encoding="utf-8")
    else:
        print(result)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
