"""Plan independent Claude drafts, then enforce their disjoint page assignments."""

import json
import os
from pathlib import Path, PurePosixPath
import re
import runpy
import subprocess
import sys

MAX_WORKERS = 4
PAGE = re.compile(r"docs/(?:[\w-]+/)*[\w-]+(?:\.[\w-]+)*\.md")
LIMIT = 2 * 1024 * 1024


def files(*args):
    raw = subprocess.check_output(["git", *args, "-z"])
    return raw.decode().split("\0")[:-1]


def auto_pages(base, request):
    # Never infer ownership across moves/deletions or revisions of an earlier draft.
    changes = files("diff", "--no-renames", "--name-status", base + "...HEAD")
    sources = {}
    for status, path in zip(changes[::2], changes[1::2]):
        if path.startswith(("tests/", "benchmarks/", ".github/")) or path == "all_includes.hpp":
            continue
        if status not in {"A", "M"} or not path.endswith((".hpp", ".h", ".cpp", ".cc")):
            return []
        sources[path] = status
    if len(sources) < 2:
        return []

    # Both scripts come from the protected base. Query the PR only as Git data.
    related = runpy.run_path(str(Path(__file__).with_name("docs_context.py")))["related"]
    index = related(sources)
    tracked = set(files("ls-tree", "-r", "--name-only", "HEAD"))
    pages = []
    for source, status in sources.items():
        if source not in index:
            return []
        matches = index[source]["docs"]
        if len(matches) == 1:
            page = matches[0]
        elif not matches and status == "A" and "/detail/" not in source:
            page = f"docs/{PurePosixPath(source).stem}.md"
            if page in tracked:
                return []
        else:
            return []
        if not PAGE.fullmatch(page) or page in pages:
            return []
        pages.append(page)

    # An owner may be asking for only a subset, or for related pages outside the diff.
    mentioned = PAGE.findall(request)
    if request.count("docs/") != len(mentioned) or (mentioned and set(mentioned) != set(pages)):
        return []
    return pages


def plan(base, request):
    first = request.splitlines()[0].split()
    if first[:3] == ["@claude", "docs", "parallel"]:
        pages = first[3:]
        if (len(pages) < 2 or len(set(pages)) != len(pages)
                or not all(PAGE.fullmatch(p) for p in pages)):
            raise ValueError("Specify distinct pages: @claude docs parallel docs/A.md docs/B.md")
    elif first == ["@claude", "docs"]:
        pages = auto_pages(base, request)
    else:
        pages = []  # Explicit serial mode or legacy free-form request.
    count = min(MAX_WORKERS, len(pages)) or 1
    return {"include": [
        {"slot": i, "paths": json.dumps(pages[i::count])} for i in range(count)
    ]}


def check_assignment(paths, before="HEAD"):
    changed = files("diff", "--cached", "--no-renames", "--name-only", before)
    if paths and not set(changed).issubset(paths):
        raise ValueError(f"Draft edited unassigned paths: {sorted(set(changed) - set(paths))!r}")


def apply_patches(workers, root, prefix):
    # Do not infer success from the set of downloaded artifacts. Require every
    # expected slot, even when an individual worker elected to make no changes.
    patches = {prefix + str(w["slot"]): json.loads(w["paths"]) for w in workers}
    # download-artifact v5 flattens a match of exactly one artifact.
    if len(workers) == 1 and (root / "claude-docs.patch").is_file():
        patches = {"": next(iter(patches.values()))}
    elif set(patches) != {p.name for p in root.iterdir()}:
        raise ValueError("Missing or unexpected draft artifact")
    assigned = set()
    total = 0
    for name, paths in patches.items():
        if len(workers) > 1 and (not paths or assigned.intersection(paths)):
            raise ValueError("Missing or overlapping page assignments")
        assigned.update(paths)
        patch = root / name / "claude-docs.patch"
        if not patch.is_file() or patch.is_symlink():
            raise ValueError("Missing draft patch")
        total += patch.stat().st_size
        if total > LIMIT:
            raise ValueError("Combined patch exceeds 2 MiB")
        if patch.stat().st_size:
            before = subprocess.check_output(["git", "write-tree"], text=True).strip()
            subprocess.run(["git", "apply", "--check", "--index", str(patch)], check=True)
            subprocess.run(["git", "apply", "--index", str(patch)], check=True)
            check_assignment(paths, before)


if __name__ == "__main__":
    if sys.argv[1] == "plan":
        matrix = plan(os.environ["BASE"], os.environ["REQUEST"])
        print("workers=" + json.dumps(matrix, separators=(",", ":")))
        print("parallel=" + json.dumps(len(matrix["include"]) > 1))
    elif sys.argv[1] == "check":
        check_assignment(json.loads(os.environ["WORKER_PATHS"]))
    elif sys.argv[1] == "apply":
        apply_patches(json.loads(os.environ["WORKERS"])["include"],
                      Path(os.environ["RUNNER_TEMP"]) / "candidate", os.environ["PREFIX"])
    else:
        raise ValueError("Unknown operation")
