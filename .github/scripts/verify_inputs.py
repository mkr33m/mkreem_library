"""Select reusable oj-verify results from a recent, successful main build."""

from concurrent.futures import ThreadPoolExecutor
import datetime
import hashlib
import importlib.metadata
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time


MAX_AGE = 7 * 24 * 60 * 60
STAMP = "%Y-%m-%d %H:%M:%S %z"
CONFIG = (
    ".github/workflows/verify.yml", ".github/actions/setup-verify", ".verify-helper",
    ".github/scripts/download_atcoder_samples.py", ".github/scripts/restore_aoj_verification.py",
    ".github/scripts/verify_shards.py", ".github/scripts/verify_inputs.py", "ac-library",
)


def environment():
    # A runner image change may affect linkage even if the headers have not changed.
    versions = sorted((dist.name, dist.version) for dist in importlib.metadata.distributions())
    tools = [subprocess.check_output([c, "--version"]).decode() for c in ("g++", "clang++")]
    config = subprocess.check_output(["git", "ls-tree", "-r", "HEAD", "--", *CONFIG]).decode()
    flags = [os.getenv(k) for k in ("CXX", "CXXFLAGS", "CPLUS_INCLUDE_PATH", "CPATH")]
    data = [sys.version, versions, tools, config, flags, os.environ["ImageVersion"]]
    return hashlib.sha256(json.dumps(data).encode()).hexdigest()


def fingerprint(path):
    # Include PROBLEM/ERROR comments (removed by preprocessing), all active
    # headers, predefined macros, and include shadowing on BOTH compilers.
    if path.suffix != ".cpp":
        return None
    from onlinejudge_verify.languages.list import get

    envs = get(path).list_environments(path, basedir=Path.cwd())
    if [Path(e.CXX).name for e in envs] != ["g++", "clang++"]:
        return None
    digest = hashlib.sha256(path.read_bytes())
    for env in envs:
        args = [str(env.CXX), *env.CXXFLAGS, "-I", str(Path.cwd()), "-E", "-dD", str(path)]
        digest.update(json.dumps(args).encode())
        digest.update(hashlib.sha256(subprocess.check_output(args)).digest())
    return digest.hexdigest()


def fresh(record, key, now):
    try:
        return (
            bool(key) and record["input"] == key
            and type(record["checked"]) is int and 0 <= now - record["checked"] < MAX_AGE
            and re.fullmatch(r"[0-9a-f]{40}", record["sha"]) is not None
            and datetime.datetime.strptime(record["stamp"], STAMP).timestamp() > 0
        )
    except (KeyError, TypeError, ValueError):
        return False


def baseline(data, context, main, matched_key):
    sha = data.get("sha") if isinstance(data, dict) else None
    if not (isinstance(sha, str) and re.fullmatch(r"[0-9a-f]{40}", sha)
            and matched_key == f"verify-main-v1-{sha}" and data.get("environment") == context
            and isinstance(data.get("results"), dict) and main):
        return {}
    if subprocess.run(["git", "merge-base", "--is-ancestor", sha, main]).returncode:
        return {}
    print(f"Comparing inputs with main at {sha}")
    ancestors = {sha: True}
    results = {}
    for name, proof in data["results"].items():
        origin = proof.get("sha") if isinstance(proof, dict) else None
        if not isinstance(origin, str) or not re.fullmatch(r"[0-9a-f]{40}", origin):
            continue
        if origin not in ancestors:
            ancestors[origin] = not subprocess.run(["git", "merge-base", "--is-ancestor", origin, sha]).returncode
        if ancestors[origin]:
            results[name] = proof
    return results


def select(paths, previous):
    from onlinejudge_verify.marker import get_last_commit_time_to_verify

    now = int(time.time())

    def check(path):
        name = path.as_posix()
        key = fingerprint(path)
        record = previous.get(name)
        # Require the helper's marker to still be valid too. Never manufacture
        # a new timestamp or reset the age on a cache hit.
        if fresh(record, key, now) and get_last_commit_time_to_verify(path).strftime(STAMP) == record["stamp"]:
            return name, key, record
        return name, key, None

    inputs, reused = {}, {}
    with ThreadPoolExecutor(max_workers=4) as pool:
        for name, key, record in pool.map(check, paths):
            inputs[name] = key
            if record:
                reused[name] = record
    return inputs, reused


# Scheduling hints in seconds from main run 51014264506. These only affect
# placement. Group duplicate problem URLs to share downloads and generators.
HEAVY = {
    "system_of_linear_equations_mod_2": 88, "inverse_matrix_mod_2": 58,
    "jump_on_tree": 42, "factorize": 39, "matrix_product_mod_2": 37,
    "pow_of_matrix": 33, "closest_pair": 32,
}


def partition(paths):
    grouped = {}
    for path in sorted(paths):
        problem = re.search(r"^// verification-helper: PROBLEM (\S+)", path.read_text(encoding="utf-8"), re.M)
        url = problem[1] if problem else path.as_posix()
        grouped.setdefault(url, []).append(path)

    def seconds(url):
        typical = 3 if "atcoder.jp/" in url else 15 if "u-aizu.ac.jp/" in url else 20
        return HEAVY.get(url.split("/")[-1], typical) + 4 * (len(grouped[url]) - 1)

    # Avoid occupying a full matrix for small diffs. An all-hit build still
    # validates coverage in one worker without invoking oj-verify on no paths.
    total = sum(map(seconds, grouped))
    count = max(1, min(12, len(grouped), (total + 29) // 30))
    shards = [[] for _ in range(count)]
    loads = [0] * count
    for url in sorted(grouped, key=lambda u: (-seconds(u), u)):
        index = loads.index(min(loads))
        shards[index].extend(grouped[url])
        loads[index] += seconds(url)
    return shards
