"""Cache public AtCoder samples for verification-helper 5.6."""

import hashlib
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory


PROBLEM = re.compile(
    r"^// verification-helper: PROBLEM (https://atcoder\.jp/contests/\S+)\s*$", re.MULTILINE
)


def complete(directory):
    inputs = list(directory.glob("*.in"))
    return bool(inputs) and all(path.with_suffix(".out").is_file() for path in inputs)


def main():
    urls = {
        url
        for path in Path("tests/verify").rglob("*.test.cpp")
        for url in PROBLEM.findall(path.read_text(encoding="utf-8"))
    }
    for url in sorted(urls):
        # verification-helper keys its testcase cache by the exact problem URL.
        key = hashlib.md5(url.encode()).hexdigest()
        target = Path(".verify-helper/cache") / key / "test"
        if complete(target):
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(dir=target.parent) as staging:
            samples = Path(staging) / "test"
            subprocess.run(["oj", "download", "--silent", "-d", str(samples), url], check=True)
            if not complete(samples):
                raise ValueError(f"No complete sample cases for {url}")
            if target.exists():
                target.rmdir()
            samples.rename(target)


if __name__ == "__main__":
    main()
