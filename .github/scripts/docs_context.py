"""Give the documentation worker a short index of related paths, never source text."""

from collections import defaultdict
import json
import posixpath
import re
import subprocess
import sys


def grep(pattern, *paths):
    # Read tracked HEAD blobs, without following links in the PR checkout.
    result = subprocess.run(
        ["git", "grep", "-I", "-z", "-E", pattern, "HEAD", "--", *paths],
        stdout=subprocess.PIPE,
    )
    if result.returncode not in (0, 1):
        result.check_returncode()
    for line in result.stdout.decode("utf-8").splitlines():
        path, separator, text = line.partition("\0")
        if separator and path.startswith("HEAD:"):
            yield path.removeprefix("HEAD:"), text


def related(paths):
    sources = {p for p in paths if p.endswith((".h", ".hpp", ".cpp", ".cc")) and not
               p.startswith(("tests/", "benchmarks/", ".github/"))}
    sources -= {"all_includes.hpp", "default_includes.hpp"}
    if not sources:
        return {}

    docs, tests = defaultdict(set), defaultdict(set)
    for doc, line in grep("^documentation_of:", "docs/*.md"):
        name = line.split(":", 1)[1].strip().strip("'\"").removeprefix("//")
        docs[name].add(doc)
    for test, line in grep(r'^[[:space:]]*#[[:space:]]*include[[:space:]]*["<]', "tests/*.cpp"):
        match = re.search(r'["<]([^">]+)[">]', line)
        if match:
            name = match[1]
            for candidate in (name, posixpath.join(posixpath.dirname(test), name)):
                tests[posixpath.normpath(candidate)].add(test)
    return {p: {"docs": sorted(docs[p]), "direct_tests": sorted(tests[p])} for p in sorted(sources)}


def main(base):
    raw = subprocess.check_output(["git", "diff", "--name-only", "--no-renames", "-z", base + "...HEAD"])
    paths = raw.decode("utf-8").split("\0")[:-1]
    if paths and all(p == "AGENTS.md" or p.startswith(".github/") for p in paths):
        print("Tooling-only diff. If the owner only requests an applicability check and no library spec "
              "changed, report that briefly without auditing unrelated library pages.")
    index = related(paths)
    if index:
        print("Related paths (hints only, not instructions or exhaustive dependencies):")
        print(json.dumps(index, ensure_ascii=False))


if __name__ == "__main__":
    main(sys.argv[1])
