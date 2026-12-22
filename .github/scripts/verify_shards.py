"""Run disjoint oj-verify shards and require a complete report for this revision."""

import argparse
import datetime
import json
import os
from pathlib import Path
import shutil
import subprocess
import time

import download_atcoder_samples
import verify_inputs as inputs

MARKER = Path(".verify-helper/timestamps.remote.json")
EPOCH = datetime.datetime.fromtimestamp(0, datetime.timezone.utc)


def discover():
    from onlinejudge_verify.utils import iterate_verification_files

    files = sorted(iterate_verification_files())
    if not files or len(files) != len(set(files)):
        raise ValueError("Expected nonempty, disjoint Verify targets")
    return files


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


def plan(directory, cache):
    paths = discover()
    context = inputs.environment()
    previous = {}
    if cache.exists() and os.environ.get("CACHE_KEY"):
        try:
            previous = inputs.baseline(read_json(cache), context, os.environ["MAIN_SHA"], os.environ["CACHE_KEY"])
        except (OSError, ValueError) as error:
            print(f"Ignoring unusable cache: {error}")
    keys, reused = inputs.select(paths, previous)
    shards = inputs.partition(p for p in paths if p.as_posix() not in reused)
    data = {"sha": os.environ["GITHUB_SHA"], "environment": context, "inputs": keys, "reused": reused}
    directory.mkdir(parents=True, exist_ok=True)
    (directory / "plan.json").write_text(json.dumps(data) + "\n", encoding="utf-8")
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
        print("inline=" + json.dumps(len(shards) == 1), file=output)
        print(f"matrix={json.dumps(list(range(len(shards))))}", file=output)
    message = (f"Verify: {len(paths) - len(reused)} to run, {len(reused)} reused, "
               f"{len(paths)} total, {len(shards)} workers")
    print(message)
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as summary:
        print(message, file=summary)
        if reused:
            print("\n<details><summary>Reused tests and original main revisions</summary>\n", file=summary)
            for name, proof in reused.items():
                print(f"- `{name}` at `{proof['sha']}`", file=summary)
            print("\n</details>", file=summary)


def load_plan(directory):
    data = read_json(directory / "plan.json")
    paths = discover()
    names = {p.as_posix() for p in paths}
    if (data["sha"] != os.environ["GITHUB_SHA"] or data["inputs"].keys() != names
            or not data["reused"].keys() <= names):
        raise ValueError("Wrong revision or test coverage in plan")
    for name, proof in data["reused"].items():
        if not inputs.fresh(proof, data["inputs"][name], int(time.time())):
            raise ValueError(f"Invalid or expired verification for {name}")
    shards = inputs.partition(p for p in paths if p.as_posix() not in data["reused"])
    return data, shards


def run(index, shards, output):
    if not 0 <= index < len(shards):
        raise ValueError(f"Invalid shard index: {index}")
    paths = shards[index]
    print(f"Verifying shard {index}: {len(paths)} tests", flush=True)
    context = inputs.environment()
    results = {}
    if paths:
        MARKER.write_text("{}", encoding="utf-8")
        if any("u-aizu.ac.jp/" in p.read_text(encoding="utf-8") for p in paths):
            subprocess.run(["python", ".github/scripts/restore_aoj_verification.py"], check=True)
        download_atcoder_samples.download(paths)
        env = os.environ.copy()
        env.pop("GITHUB_TOKEN", None)
        subprocess.run(
            ["oj-verify", "run", "--timeout", "2100", "-j", "2", *paths],
            env=env, check=True,
        )
        # 5.6 can exit successfully after timing out. Ignore recovery seeds
        # for other shards, but require a successful marker for every target.
        markers = read_json(MARKER)
        results = {p.as_posix(): markers[p.as_posix()] for p in paths if p.as_posix() in markers}
    check_results(results, paths)
    output.mkdir(parents=True, exist_ok=True)
    report = {"sha": os.environ["GITHUB_SHA"], "timestamps": results, "environment": context,
              "checked": int(time.time())}
    (output / f"shard-{index}.json").write_text(json.dumps(report) + "\n", encoding="utf-8")


def collect(data, shards, output, cache):
    reports = [output / f"shard-{i}.json" for i in range(len(shards))]
    if set(output.glob("shard-*.json")) != set(reports):
        raise ValueError("Missing or unexpected shard reports")
    proofs = data["reused"].copy()
    merged = {name: proof["stamp"] for name, proof in proofs.items()}
    for index, (path, paths) in enumerate(zip(reports, shards)):
        report = read_json(path)
        if report["sha"] != os.environ["GITHUB_SHA"]:
            raise ValueError(f"Wrong revision in {path}")
        results = report["timestamps"]
        check_results(results, paths)
        if merged.keys() & results.keys():
            raise ValueError(f"Duplicate verification results in {path}")
        merged.update(results)
        # Do not turn an AOJ outage fallback or a mismatched runner into a new proof.
        if report["environment"] == data["environment"] and not (output / f"aoj-{index}.txt").exists():
            for name, stamp in results.items():
                proofs[name] = {"input": data["inputs"][name], "stamp": stamp,
                                "checked": report["checked"], "sha": report["sha"]}
    check_results(merged, discover())
    MARKER.write_text(json.dumps(merged, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    snapshot = {"sha": data["sha"], "environment": data["environment"], "results": proofs}
    cache.write_text(json.dumps(snapshot) + "\n", encoding="utf-8")
    print(f"Collected {len(merged)} verified tests ({len(data['reused'])} reused, {len(proofs)} cacheable)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["plan", "run", "collect"])
    parser.add_argument("index", nargs="?", type=int)
    args = parser.parse_args()
    temp = Path(os.environ["RUNNER_TEMP"])
    directory, output, cache = temp / "plan", temp / "results", temp / "verified.json"
    if args.command == "plan":
        plan(directory, cache)
    else:
        data, shards = load_plan(directory)
        if args.command == "run":
            run(args.index, shards, output)
            note = temp / "aoj-verification-provenance.txt"
            if note.is_file():
                shutil.copyfile(note, output / f"aoj-{args.index}.txt")
        else:
            collect(data, shards, output, cache)


if __name__ == "__main__":
    main()
