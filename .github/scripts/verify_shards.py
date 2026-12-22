"""Run disjoint oj-verify shards and require a complete report for this revision."""

import argparse
import datetime
import json
import os
from pathlib import Path
import subprocess

import download_atcoder_samples

MARKER = Path(".verify-helper/timestamps.remote.json")
EPOCH = datetime.datetime.fromtimestamp(0, datetime.timezone.utc)


def discover(count):
    from onlinejudge_verify.utils import iterate_verification_files

    files = sorted(iterate_verification_files())
    if not 1 <= count <= len(files) or len(files) != len(set(files)):
        raise ValueError(f"Cannot split {len(files)} files into {count} nonempty disjoint shards")
    return [files[i::count] for i in range(count)]


def unique_keys(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError("Duplicate JSON key in verification report")
    return result


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_keys)


def check_results(results, paths):
    names = {path.as_posix() for path in paths}
    if not isinstance(results, dict) or results.keys() != names:
        raise ValueError(f"Wrong shard coverage: expected {sorted(names)}, got {results}")
    for name, stamp in results.items():
        if datetime.datetime.strptime(stamp, "%Y-%m-%d %H:%M:%S %z") <= EPOCH:
            raise ValueError(f"Invalid verification timestamp for {name}: {stamp}")


def run(index, shards, output):
    if not 0 <= index < len(shards):
        raise ValueError(f"Invalid shard index: {index}")
    paths = shards[index]
    print(f"Verifying shard {index}: {len(paths)} tests", flush=True)
    download_atcoder_samples.download(paths)
    env = os.environ.copy()
    env.pop("GITHUB_TOKEN", None)
    subprocess.run(
        ["oj-verify", "run", "--timeout", "2100", "-j", "2", *paths],
        env=env, check=True,
    )
    # 5.6 can exit successfully after timing out. Ignore AOJ recovery seeds
    # for other shards, but require a successful marker for every assigned test.
    markers = read_json(MARKER)
    results = {p.as_posix(): markers[p.as_posix()] for p in paths if p.as_posix() in markers}
    check_results(results, paths)
    output.mkdir(parents=True, exist_ok=True)
    report = {"sha": os.environ["GITHUB_SHA"], "timestamps": results}
    (output / f"shard-{index}.json").write_text(json.dumps(report) + "\n", encoding="utf-8")


def collect(shards, output):
    reports = [output / f"shard-{i}.json" for i in range(len(shards))]
    if set(output.glob("shard-*.json")) != set(reports):
        raise ValueError("Missing or unexpected shard reports")
    merged = {}
    for path, paths in zip(reports, shards):
        report = read_json(path)
        if report["sha"] != os.environ["GITHUB_SHA"]:
            raise ValueError(f"Wrong revision in {path}")
        results = report["timestamps"]
        check_results(results, paths)
        if merged.keys() & results.keys():
            raise ValueError(f"Duplicate verification results in {path}")
        merged.update(results)
    MARKER.write_text(json.dumps(merged, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    print(f"Collected {len(merged)} verified tests from {len(shards)} shards")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    for command in ("run", "collect"):
        sub = commands.add_parser(command)
        if command == "run":
            sub.add_argument("index", type=int)
        sub.add_argument("count", type=int)
        sub.add_argument("output", type=Path)
    args = parser.parse_args()
    shards = discover(args.count)
    if args.command == "run":
        run(args.index, shards, args.output)
    else:
        collect(shards, args.output)


if __name__ == "__main__":
    main()
