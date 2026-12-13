#!/usr/bin/env python3
"""Reject staged changes outside ordinary Markdown files under docs/."""
import subprocess
import sys
from pathlib import PurePosixPath


def check(raw):
    fields = raw.split(b"\0")
    if fields.pop() != b"" or len(fields) % 2:
        raise ValueError("malformed git diff")
    for header, path in zip(fields[::2], fields[1::2]):
        old, new, _, _, status = header[1:].split()
        p = PurePosixPath(path.decode("utf-8", errors="strict"))
        if (not header.startswith(b":") or status not in (b"A", b"M", b"D")
                or not path.startswith(b"docs/") or p.suffix != ".md"
                or any(x in ("", ".", "..") or x.startswith(".")
                       for x in path.decode().split("/"))
                or old not in (b"000000", b"100644")
                or new not in (b"000000", b"100644")):
            raise ValueError(f"non-document change rejected: {path!r}")
    return len(fields) // 2


def main():
    raw = subprocess.check_output([
        "git", "diff", "--cached", "--raw", "-z", "--no-renames", "HEAD",
    ])
    try:
        count = check(raw)
    except ValueError as exc:
        sys.exit(str(exc))
    print(f"Validated {count} Markdown changes")


if __name__ == "__main__":
    main()
