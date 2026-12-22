"""Combine reviewed PR heads into one local branch. Requires git >= 2.38 and gh."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

REPO = "mkr33m/mkreem_library"
URL = f"https://github.com/{REPO}.git"
GENERATOR = Path(__file__).resolve().parents[2] / "gen.py"
GENERATED = {"all_includes.hpp", "default_includes.hpp"}


def git(*args, data=None):
    raw = subprocess.check_output(["git", "--no-replace-objects", *args], input=data)
    return raw.decode("utf-8").rstrip("\n\r")


def api(path):
    return json.loads(subprocess.check_output(["gh", "api", "--hostname", "github.com", f"repos/{REPO}/{path}"]))


def pins(values):
    result = {}
    for value in values:
        if not re.fullmatch(r"[1-9][0-9]*@[0-9a-f]{40}", value):
            raise ValueError(f"expected NUMBER@FULL_SHA: {value}")
        number, sha = value.split("@")
        if number in result or sha in result.values():
            raise ValueError(f"duplicate PR or HEAD: {value}")
        result[number] = sha
    if len(result) < 2:
        raise ValueError("specify at least two independent PRs")
    return result


def snapshot(selected):
    def check(number):
        pr = api(f"pulls/{number}")
        if not (pr["state"] == "open" and pr["draft"] is False
                and pr["base"]["ref"] == "main" and pr["head"]["sha"] == selected[number]
                and pr["base"]["repo"]["full_name"] == pr["head"]["repo"]["full_name"] == REPO):
            raise ValueError(f"#{number}: expected an open, ready, same-repository PR into main at the reviewed SHA")

    with ThreadPoolExecutor(max_workers=4) as pool:
        list(pool.map(check, selected))
    return api("git/ref/heads/main")["object"]["sha"]


def regenerate(main, tree):
    # Never check out the merged tree or run code from it. Use only the checked
    # main generator, a text manifest and empty files for header discovery.
    source = GENERATOR.read_text(encoding="utf-8").encode()
    trusted = git("rev-parse", f"{main}:gen.py")
    if git("hash-object", "--stdin", data=source) != trusted or git("rev-parse", f"{tree}:gen.py") != trusted:
        raise ValueError("gen.py must match main")
    with TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "gen.py").write_bytes(source)
        for entry in git("ls-tree", "-r", "-z", tree).split("\0")[:-1]:
            meta, path = entry.split("\t", 1)
            if not meta.startswith(("100644 blob ", "100755 blob ")):
                raise ValueError(f"unsupported tree entry: {path}")
            if path.endswith(".hpp") and path not in GENERATED:
                if not re.fullmatch(r"(?:[\w+-][\w.+-]*/)*[\w+-][\w.+-]*\.hpp", path):
                    raise ValueError(f"unsupported header path: {path}")
                stub = root / path
                stub.resolve().relative_to(root.resolve())
                stub.parent.mkdir(parents=True, exist_ok=True)
                stub.touch(exist_ok=False)
        manifest = git("cat-file", "blob", f"{tree}:default_libraries.txt")
        (root / "default_libraries.txt").write_bytes(manifest.encode())
        for args in ([], ["check"]):
            subprocess.run([sys.executable, "-I", "-S", "gen.py", *args], cwd=root, check=True)

        # Replace just the two top-level blobs without using the real index.
        entries = git("ls-tree", "-z", tree).split("\0")[:-1]
        for i, entry in enumerate(entries):
            path = entry.split("\t", 1)[1]
            if path in GENERATED:
                blob = git("hash-object", "-w", "--stdin", data=(root / path).read_bytes())
                entries[i] = f"100644 blob {blob}\t{path}"
        return git("mktree", "-z", data=("\0".join(entries) + "\0").encode())


def merge(main, tip, sha):
    try:
        return git("merge-tree", "--write-tree", "--name-only", "-z", tip, sha).removesuffix("\0")
    except subprocess.CalledProcessError as error:
        if error.returncode != 1:
            raise
        # The conflict list ends at the first empty field, before diagnostic messages.
        tree, *paths = error.stdout.decode().partition("\0\0")[0].split("\0")
        if not paths or not set(paths) <= GENERATED:
            raise ValueError(f"merge conflicts: {paths}") from error
    for head in (tip, sha, tree):
        entries = git("ls-tree", "-z", head, "--", *GENERATED).split("\0")[:-1]
        if len(entries) != len(GENERATED) or any(not e.startswith("100644 blob ") for e in entries):
            raise ValueError("both generated headers must remain regular files")
    return regenerate(main, tree)


def prepare(branch, selected):
    if not branch.startswith("batch/"):
        raise ValueError("use a new batch/<name> branch")
    git("check-ref-format", "--branch", branch)
    main = snapshot(selected)
    git("fetch", "--no-tags", "--no-write-fetch-head", "--no-recurse-submodules",
        URL, "refs/heads/main", *(f"refs/pull/{n}/head" for n in selected))

    tip = main
    seen = set()
    for number, sha in selected.items():
        base = git("merge-base", "--all", main, sha)
        if "\n" in base or base == sha or git("merge-base", "--all", tip, sha) != base:
            raise ValueError(f"#{number}: already merged, stacked or ambiguous history")
        paths = set(git("diff", "--no-renames", "--name-only", "-z", base, sha).split("\0")) - {""}
        if "gen.py" in paths:
            raise ValueError(f"#{number}: integrate gen.py changes separately")
        overlap = (paths & seen) - GENERATED
        if overlap:
            raise ValueError(f"#{number}: overlapping files: {sorted(overlap)}")
        seen.update(paths)

        tree = merge(main, tip, sha)
        if tree == git("rev-parse", tip + "^{tree}"):
            raise ValueError(f"#{number}: no new changes")
        tip = git("commit-tree", tree, "-p", tip, "-p", sha, "-m", f"Integrate #{number} at {sha}")

    if snapshot(selected) != main:
        raise ValueError("main changed, retry with the latest base")
    git("branch", branch, tip)
    return main, tip


def check_batch(branch, selected):
    """Recheck the exact PR heads and main just before merging the batch."""
    if not branch.startswith("batch/"):
        raise ValueError("expected a batch/<name> branch")
    git("check-ref-format", "--branch", branch)
    tip = git("rev-parse", "--verify", f"refs/heads/{branch}^{{commit}}")
    main = snapshot(selected)
    # Every merge has exactly two parents, starting with the main snapshot.
    current = tip
    for number, sha in reversed(selected.items()):
        parents = git("show", "-s", "--format=%P", current).split()
        if len(parents) != 2 or parents[1] != sha:
            raise ValueError(f"#{number}: batch history differs from the reviewed heads")
        current = parents[0]
    if current != main:
        raise ValueError("main changed, rebuild the batch")
    return main, tip


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="recheck a prepared branch without creating commits")
    parser.add_argument("branch", metavar="batch/NAME")
    parser.add_argument("prs", nargs="+", metavar="NUMBER@FULL_SHA")
    args = parser.parse_args()
    try:
        action = check_batch if args.check else prepare
        base, tip = action(args.branch, pins(args.prs))
    except subprocess.CalledProcessError as error:
        parser.error(f"{error}\n{error.stdout or ''}")
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.error(str(error))
    if args.check:
        print(f"Checked {args.branch} at {tip} against main at {base}")
    else:
        print(f"Created {args.branch} locally. Review with: git diff {base} {tip}")


if __name__ == "__main__":
    main()
