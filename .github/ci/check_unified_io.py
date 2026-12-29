"""Check the unified I/O API and documentation links in both copies of the site."""

from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import subprocess
import sys

pages = {
    "Others/Input": ["out(ans)", "yesno(ok)", "read_undirected(m)", "Others/FastIO.hpp.html"],
    "Others/FastIO": ["write_int(x)", "input::io"],
    "Others/FastInput": ["yesno", "out(sum)"],
    "Graph/Graph": ["INPUT_FASTIO", "read_undirected(m)"],
    "Graph/Tree": ["INPUT_FASTIO", "read_weighted_undirected"],
    "String/Grid": ["INPUT_FASTIO"],
    "String/AhoCorasick": ["input::io"],
    "DataStructure/PrefixSum2D": ["INPUT_FASTIO"],
    "DataStructure/Segtree2D": ["INPUT_FASTIO"],
    "DataStructure/RangeSet": ["INPUT_FASTIO"],
}


def check(header):
    revision = os.environ["GITHUB_SHA"]
    page = header + ".hpp.html"
    if sys.argv[1] == "public":
        url = os.environ["SITE_URL"].rstrip("/") + "/" + page
        html = subprocess.check_output([
            "curl", "--fail", "--silent", "--show-error", "--retry", "3",
            "--max-time", "20", f"{url}?revision={revision}",
        ]).decode("utf-8")
    else:
        url = "_site/" + page
        html = Path(url).read_text(encoding="utf-8")
    expected = [f"/blob/{revision}/{header}.hpp", *pages[header]]
    if header != "Others/Input":
        expected.append("Others/Input.hpp.html")
    if missing := [item for item in expected if item not in html]:
        raise ValueError(f"{url} is missing {missing}")
    return f"{url}  {' '.join(pages[header])}"


with ThreadPoolExecutor(max_workers=4) as pool:
    for result in pool.map(check, pages):
        print(result)
