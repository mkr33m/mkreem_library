"""Keep reference-only dependencies out of the contest headers and examples."""
from pathlib import Path
import re


root = Path(__file__).resolve().parents[1]
if (root / "ac-library").exists():
    raise SystemExit("Do not vendor the comparison library in the source tree")

forbidden = re.compile(r'^\s*#\s*include\s*[<"](?:[^>"]*/)?(?:ac-library|atcoder)/')
for folder in ("Algorithm", "DataStructure", "Geometry", "Graph", "Math", "Others", "String", "tests/verify", "docs"):
    for path in (root / folder).rglob("*"):
        if path.suffix not in {".hpp", ".cpp", ".h", ".md"}:
            continue
        for i, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            if forbidden.match(line):
                raise SystemExit(f"{path.relative_to(root)}:{i}: {line}")
