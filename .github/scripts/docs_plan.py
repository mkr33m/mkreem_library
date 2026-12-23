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
EFFORTS = ("medium", "high", "xhigh", "max")
# Fallbacks for unannotated requests. The maintainer can classify the actual
# change more precisely, including new libraries and small edits to hard pages.
COMPLEX_TOPICS = (
    "rollinghash", "rerootingdp", "waveletmatrix", "segtree2d", "suffixarray",
    "lcparray", "ahocorasick", "persistentunionfind", "rollbackunionfind",
    "potentializedunionfind", "binomanymod",
)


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


def checked_effort(value):
    # Only this fixed vocabulary may reach claude_args.
    if value not in EFFORTS:
        raise ValueError(f"Expected one of {', '.join(EFFORTS)} for effort")
    return value


def default_effort(path):
    name = PurePosixPath(path).stem.lower().replace("_", "").replace("-", "")
    if any(topic in name for topic in COMPLEX_TOPICS):
        return "xhigh"
    if name in {"prefixsum", "imos", "compress", "coordinatecompression"}:
        return "medium"
    return "high"


def serial_effort(base, request):
    # Single-page and serial requests keep their original unrestricted docs scope.
    targets = PAGE.findall(request)
    if not targets:
        targets = [p for p in files("diff", "--name-only", "--no-renames", base + "...HEAD")
                   if not p.startswith(("tests/", "benchmarks/", ".github/"))
                   and p.endswith((".hpp", ".h", ".cc", ".cpp", ".md")) and p != "all_includes.hpp"]
    return max(map(default_effort, targets), key=EFFORTS.index, default="high")


def split_workers(pages):
    # Keep each page at its own effort even when there are more pages than slots.
    groups = {}
    for path, effort in pages.items():
        groups.setdefault(effort, []).append(path)
    slots = dict.fromkeys(groups, 1)
    while sum(slots.values()) < min(MAX_WORKERS, len(pages)):
        effort = max(groups, key=lambda e: len(groups[e]) / slots[e])
        slots[effort] += 1
    return [(effort, paths[i::slots[effort]])
            for effort, paths in groups.items() for i in range(slots[effort])]


def plan(base, request):
    # @claude docs [serial|parallel] [effort=high] [docs/A.md[:xhigh] ...]
    first = request.splitlines()[0].split()
    if first[:2] != ["@claude", "docs"]:
        raise ValueError("Expected @claude docs")
    args = first[2:]
    mode = args.pop(0) if args and args[0] in ("serial", "parallel") else "auto"
    default = None
    if args and args[0].startswith("effort="):
        default = checked_effort(args.pop(0).split("=", 1)[1])
    if any(arg.startswith("effort=") for arg in args):
        raise ValueError("Specify effort once, after the mode and before any paths")
    pages = {}
    if mode == "parallel":
        for arg in args:
            path, sep, level = arg.partition(":")
            if not PAGE.fullmatch(path) or path in pages:
                raise ValueError("Expected distinct Markdown paths under docs/")
            pages[path] = checked_effort(level) if sep else default or default_effort(path)
        if len(pages) < 2:
            raise ValueError("Specify distinct pages: @claude docs parallel docs/A.md docs/B.md")
    elif default and args:
        raise ValueError("Only parallel mode accepts page arguments after effort")
    elif mode == "auto" and not args:
        pages = {p: default or default_effort(p) for p in auto_pages(base, request)}

    workers = split_workers(pages) if pages else [(default or serial_effort(base, request), [])]
    return {"include": [
        {"slot": i, "paths": json.dumps(paths), "effort": effort}
        for i, (effort, paths) in enumerate(workers)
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
        if summary := os.environ.get("GITHUB_STEP_SUMMARY"):
            with open(summary, "a", encoding="utf-8") as out:
                print("### Claude docs\n", file=out)
                for worker in matrix["include"]:
                    pages = ", ".join(f"`{p}`" for p in json.loads(worker["paths"])) or "serial"
                    print(f"- Draft {worker['slot']} (`{worker['effort']}`) — {pages}", file=out)
    elif sys.argv[1] == "check":
        check_assignment(json.loads(os.environ["WORKER_PATHS"]))
    elif sys.argv[1] == "apply":
        apply_patches(json.loads(os.environ["WORKERS"])["include"],
                      Path(os.environ["RUNNER_TEMP"]) / "candidate", os.environ["PREFIX"])
    else:
        raise ValueError("Unknown operation")
