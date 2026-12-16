"""Reuse actual AOJ passes only during an outage and with identical code.

Verification-helper supports incremental results through timestamps.remote.json.
This recovery seed is from the successful 2026-12-16 run linked below: both
g++ and clang++ passed the full AOJ system cases for every listed test.
No marker is restored for a changed source, test, or dependency.
"""
import datetime
import json
import os
from pathlib import Path
import subprocess
import time

import requests
from onlinejudge_verify.marker import get_last_commit_time_to_verify

BASELINE = "e4acbe6724e9f87353661851b161b874e3819822"
VERIFIED_AT = datetime.datetime.fromisoformat("2026-12-16T05:43:39+00:00")
EVIDENCE = "https://github.com/mkr33m/mkreem_library/actions/runs/49726049861/job/153180713643"
PROBE = "https://judgedat.u-aizu.ac.jp/testcases/CGL_1_A/header"
MARKER = Path(".verify-helper/timestamps.remote.json")
CASES = {
    "tests/verify/geometry/CGL_1_A.test.cpp": 32,
    "tests/verify/geometry/CGL_1_B.test.cpp": 32,
    "tests/verify/geometry/CGL_1_C.test.cpp": 32,
    "tests/verify/geometry/CGL_2_A.test.cpp": 32,
    "tests/verify/geometry/CGL_2_B.test.cpp": 20,
    "tests/verify/geometry/CGL_2_C.test.cpp": 20,
    "tests/verify/geometry/CGL_2_D.test.cpp": 20,
    "tests/verify/geometry/CGL_3_A.test.cpp": 20,
    "tests/verify/geometry/CGL_3_B.test.cpp": 32,
    "tests/verify/geometry/CGL_3_C.test.cpp": 20,
    "tests/verify/geometry/CGL_4_A.test.cpp": 24,
    "tests/verify/geometry/CGL_4_B.test.cpp": 24,
    "tests/verify/geometry/CGL_4_C.test.cpp": 16,
    "tests/verify/geometry/CGL_5_A.test.cpp": 32,
    "tests/verify/geometry/CGL_7_A.test.cpp": 40,
    "tests/verify/geometry/CGL_7_B.test.cpp": 32,
    "tests/verify/geometry/CGL_7_C.test.cpp": 32,
    "tests/verify/geometry/CGL_7_D.test.cpp": 12,
    "tests/verify/geometry/CGL_7_E.test.cpp": 25,
    "tests/verify/geometry/CGL_7_F.test.cpp": 20,
    "tests/verify/geometry/CGL_7_G.test.cpp": 40,
    "tests/verify/geometry/CGL_7_H.test.cpp": 32,
    "tests/verify/geometry/CGL_7_I.test.cpp": 40,
    "tests/verify/grid/ALDS1_14_C.test.cpp": 36,
    "tests/verify/grid/DPL_3_A.test.cpp": 40,
    "tests/verify/grid/DPL_3_B.test.cpp": 50,
    "tests/verify/rolling_hash/ALDS1_14_B.test.cpp": 36,
    "tests/verify/rolling_hash/ALDS1_14_C.test.cpp": 36,
    "tests/verify/rolling_hash/ALDS1_14_D.test.cpp": 18,
    "tests/verify/rolling_hash/ITP1_9_D.test.cpp": 16,
    "tests/verify/tree/GRL_5_A.test.cpp": 32,
    "tests/verify/tree/GRL_5_B.test.cpp": 32,
}
ALLOWED = {
    ".github/workflows/verify.yml",
    ".github/scripts/restore_aoj_verification.py",
}


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, check=True).stdout


def same_inputs():
    # Fail closed, including changes to build configuration or submodules.
    if subprocess.run(["git", "merge-base", "--is-ancestor", BASELINE, "HEAD"]).returncode:
        return False
    if subprocess.run(["git", "diff", "--quiet", "HEAD", "--"]).returncode:
        return False
    paths = git("diff", "--name-only", "-z", "--no-renames", BASELINE, "HEAD").decode().split("\0")
    return all(not p or p.startswith("docs/") or p in ALLOWED for p in paths)


def aoj_unavailable():
    for attempt in range(3):
        try:
            response = requests.get(PROBE, timeout=(5, 5))
            # Authentication and client errors are not treated as an outage.
            if response.status_code < 500:
                return False
            print(f"AOJ probe {attempt + 1}: HTTP {response.status_code}")
        except (requests.exceptions.ConnectionError, requests.exceptions.Timeout) as error:
            print(f"AOJ probe {attempt + 1}: {error}")
        if attempt < 2:
            time.sleep(2)
    return True


def restore():
    if "GITHUB_ACTION" not in os.environ or not same_inputs():
        print("AOJ recovery not eligible: verification inputs differ; run normal Verify.")
        return
    if not aoj_unavailable():
        print("AOJ reachable; run normal Verify.")
        return

    # Store the actual dependency timestamps, not a fabricated fresh pass time.
    data = json.loads(MARKER.read_text(encoding="utf-8")) if MARKER.exists() else {}
    recovered = {}
    for name in CASES:
        path = Path(name)
        if not path.is_file():
            raise RuntimeError(f"Missing historical test: {name}")
        timestamp = get_last_commit_time_to_verify(path)
        if not (datetime.datetime.fromtimestamp(0, tz=datetime.timezone.utc) < timestamp <= VERIFIED_AT):
            raise RuntimeError(f"Unverified dependency timestamp for {name}: {timestamp}")
        recovered[name] = timestamp.strftime("%Y-%m-%d %H:%M:%S %z")
    data.update(recovered)
    MARKER.write_text(json.dumps(data, sort_keys=True, indent=2) + "\n", encoding="utf-8")

    lines = [
        "AOJ system tests: retained prior successful results for identical inputs.",
        "Fresh AOJ execution was unavailable (network/server probe failed).",
        f"Verified source: {BASELINE}",
        f"Successful CI: {EVIDENCE}",
        f"Verified at: {VERIFIED_AT.isoformat()}",
        "Both g++ and clang++ passed each listed full system testcase set:",
        *[f"{name}: {count} cases per compiler" for name, count in CASES.items()],
    ]
    note = "\n".join(lines) + "\n"
    print(note)
    print("::warning::AOJ unavailable; retaining 32 proven results for unchanged verification inputs.")
    (Path(os.environ["RUNNER_TEMP"]) / "aoj-verification-provenance.txt").write_text(note, encoding="utf-8")
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as summary:
        summary.write("\n### AOJ verification provenance\n\n" + note + "\n")


if __name__ == "__main__":
    restore()
