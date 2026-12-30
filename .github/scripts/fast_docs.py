"""Build reference Markdown with verification-helper's normal renderer."""

from concurrent.futures import ThreadPoolExecutor
from functools import partial
import logging
import os
from pathlib import Path
import re
import shutil
from time import monotonic
from unittest.mock import patch

WORKERS = 4
CPP = {".cc", ".cpp", ".h", ".hpp"}


def check_markers(marker, targets):
    if not marker.use_git_timestamp or not targets or marker.old_timestamps.keys() != targets:
        raise ValueError("Expected the collected Git verification report for every test")
    # 5.6 accepts future stamps and does not propagate worker errors when loading
    # markers. Reject both before generating any verification icons.
    for path in sorted(targets):
        if not marker.is_verified(path) or marker.get_current_timestamp(path) != marker.old_timestamps[path]:
            raise ValueError(f"Missing or mismatched Verify result for {path}")


def warm_cpp(paths, timestamp):
    # 5.6 memoizes both the compiler dependency list and the Git log result in
    # this process. Use its own function so flags and cache keys match docs.
    with ThreadPoolExecutor(max_workers=WORKERS) as pool:
        for path, stamp in zip(paths, pool.map(timestamp, paths), strict=True):
            if stamp.timestamp() <= 0:
                raise ValueError(f"Failed to load dependencies or Git timestamp for {path}")


def warm_python_tools(paths):
    from importlab.graph import ImportGraph
    from onlinejudge_verify.languages.list import get

    # The helper only records dependencies inside the repo, but by default
    # importlab walks the entire standard library until the 1 s timeout.
    # Apply its public trim option only while caching non-Verify tool metadata.
    # Repository-local imports are still followed. No worker runs concurrently.
    with patch.object(ImportGraph, "create", partial(ImportGraph.create, trim=True)):
        for path in paths:
            get(path).list_dependencies(path, basedir=Path.cwd())


def add_library_search():
    from onlinejudge_verify.documentation.front_matter import merge_front_matter, split_front_matter

    root = Path(".verify-helper/markdown")
    shutil.copytree(".github/reference", root / "_includes", dirs_exist_ok=True)

    # Insert the sticky page search after the generated title and include directive.
    with (root / "_includes/document_header.html").open("a", encoding="utf-8") as header:
        header.write("\n{% unless page.data.attributes.PROBLEM %}"
                     "{% include page_search.html %}{% endunless %}\n")

    # Keep descriptions in the index, out of the shared document layout and cache key.
    index = root / "index.md"
    header, content = split_front_matter(index.read_bytes())
    descriptions = {}
    for doc in sorted(Path("docs").rglob("*.md")):
        metadata, body = split_front_matter(doc.read_bytes())
        path = metadata["documentation_of"].removeprefix("//")
        intro = body.decode().split("```", 1)[0]
        intro = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", intro)
        intro = re.sub(r"(?m)^#+ .*|\$[^$\n]*\$|[`*|]", " ", intro)
        descriptions[path] = " ".join(intro.split())[:400]

    for category in header["data"]["libraryCategories"]:
        for item in category["pages"]:
            path = item["path"]
            if path in descriptions or (path.endswith((".h", ".hpp")) and
                                        not path.startswith(("tests/", "benchmarks/"))):
                item["description"] = descriptions.get(path, "")
    index.write_bytes(merge_front_matter(header, content))


def main():
    os.environ.pop("GITHUB_TOKEN", None)
    logging.basicConfig(level=logging.INFO)
    from onlinejudge_verify.documentation.main import main as render
    from onlinejudge_verify.marker import get_last_commit_time_to_verify, get_verification_marker
    from onlinejudge_verify.utils import glob_with_predicate, iterate_verification_files

    start = monotonic()
    # Initialize the language registry on the main thread before prefetching.
    targets = set(iterate_verification_files())
    cpp = list(glob_with_predicate(lambda p: p.suffix in CPP and p.is_file()))
    warm_cpp(cpp, get_last_commit_time_to_verify)
    tools = list(glob_with_predicate(lambda p: p.suffix == ".py" and p.is_file() and p not in targets))
    warm_python_tools(tools)
    marker = get_verification_marker(jobs=WORKERS)
    check_markers(marker, targets)
    print(f"Reference metadata: {len(cpp)} C/C++ sources, {len(tools)} Python tools, "
          f"{len(targets)} verified tests in {monotonic() - start:.1f}s", flush=True)
    start = monotonic()
    render(jobs=WORKERS)
    add_library_search()
    print(f"Reference rendering: {monotonic() - start:.1f}s", flush=True)


if __name__ == "__main__":
    main()
