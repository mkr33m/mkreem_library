"""同じ正解が一意に決まる過去問で、信頼できる 2 本の C++ を比較する。

python tools/compare_verify.py tests/verify/array_tools/staticrmq.test.cpp \
    tests/verify/static_rmq/staticrmq.test.cpp cases/ --leaders staticrmq

cases/ には各 *.in と対応する *.out が必要。提出用に展開して計測し、
正答と全実行の出力（改行コードを除く）が完全一致しなければ停止する。
--leaders のみ Library Checker の公開一覧を 1 回取得。実行環境が異なるため
ローカルの実測から順位は推定しない。他人のコード取得・実行と提出は行わない。
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re
from statistics import median
import subprocess
import tempfile
from time import perf_counter_ns
from urllib.parse import urlencode
from urllib.request import urlopen

from submission import bundle


def leaders(problem):
    if not re.fullmatch(r"[a-z0-9_]+", problem):
        raise ValueError("Library Checker の問題 ID を指定してください")
    params = urlencode(dict(problem=problem, status="AC", order="+time", limit=50))
    with urlopen("https://v3.api.judge.yosupo.jp/submissions?" + params, timeout=15) as response:
        rows = json.load(response)["submissions"]
    return [
        dict(url=f"https://judge.yosupo.jp/submission/{row['id']}", lang=row["lang"],
             seconds=row["time"], memory=row["memory"])
        for row in rows if row["is_latest"] and row["status"] == "AC" and row["problem_name"] == problem
    ][:5]


def source_root(source):
    # 旧版と候補を別の信頼済みツリーで比較できるようにする。
    path = source.resolve(strict=True)
    for root in path.parents:
        if (root / "all_includes.hpp").is_file() and (root / "gen.py").is_file():
            return root
    raise ValueError(f"リポジトリ内のソースを指定してください: {source}")


def build(source, target, cxx):
    root = source_root(source)
    code = bundle(source.resolve(strict=True), root=root).encode()
    cpp = target.with_suffix(".cpp")
    cpp.write_bytes(code)
    # A pre-migration checkout may still bundle headers used by the old source.
    legacy = root / "ac-library"
    includes = ["-I", str(legacy)] if legacy.is_dir() else []
    subprocess.run([cxx, "-O2", "-std=c++23", "-march=native", "-DONLINE_JUDGE", "-DEVAL",
                    *includes, str(cpp), "-o", str(target)], check=True, timeout=120)
    return hashlib.sha256(code).hexdigest()


def measure(bins, path, repeat, timeout):
    expected = path.with_suffix(".out").read_bytes().replace(b"\r\n", b"\n")
    samples = [[], []]
    with path.open("rb") as src, tempfile.TemporaryFile() as dst, ThreadPoolExecutor(1) as pool:
        for trial in range(repeat + 1):
            for i in (trial % 2, 1 - trial % 2):
                src.seek(0)
                dst.seek(0)
                dst.truncate()
                start = perf_counter_ns()
                proc = subprocess.Popen([str(bins[i])], stdin=src, stdout=dst)
                try:
                    # POSIX の wait(timeout=...) のポーリングを計測に含めない。
                    rc = pool.submit(proc.wait).result(timeout)
                    elapsed = (perf_counter_ns() - start) / 1e6
                finally:
                    if proc.poll() is None:
                        proc.kill()
                    proc.wait()
                dst.seek(0)
                if rc or dst.read().replace(b"\r\n", b"\n") != expected:
                    raise ValueError(f"{path.name}: {bins[i].name} の終了状態または出力が不一致")
                if trial:
                    samples[i].append(elapsed)
    base, candidate = map(median, samples)
    return dict(case=path.name, base_ms=samples[0], candidate_ms=samples[1],
                base_median_ms=base, candidate_median_ms=candidate, speedup=base / candidate)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("base", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("cases", type=Path)
    parser.add_argument("--repeat", type=int, default=6)
    parser.add_argument("--timeout", type=int, default=30, help="1 回の制限秒数")
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--leaders", help="Library Checker の問題 ID（任意）")
    args = parser.parse_args()
    paths = sorted(args.cases.glob("*.in"))
    if args.repeat < 1 or args.timeout < 1 or not paths or not all(p.with_suffix(".out").is_file() for p in paths):
        parser.error("正の試行回数・制限時間と、1 組以上の .in と .out が必要です")
    with tempfile.TemporaryDirectory() as tmp:
        bins = [Path(tmp) / f"{name}.exe" for name in ("base", "candidate")]
        hashes = [build(p, exe, args.cxx) for p, exe in zip((args.base, args.candidate), bins)]
        cases = [measure(bins, p, args.repeat, args.timeout) for p in paths]
    result = dict(source_sha256=hashes, cases=cases, faster_in_all_cases=all(c["speedup"] > 1 for c in cases))
    if args.leaders:
        try:
            result["latest_ac_in_first_50"] = leaders(args.leaders)
        except (OSError, ValueError, KeyError, TypeError) as error:
            result["leaders_error"] = str(error)
    print(json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
