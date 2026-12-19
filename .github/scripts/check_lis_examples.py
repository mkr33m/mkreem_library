"""Compile and run each self-contained LIS reference example."""
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory


def main():
    root = Path(__file__).resolve().parents[2]
    compiler = os.environ.get("CXX", "g++")
    with TemporaryDirectory() as directory:
        exe = Path(directory) / ("sample.exe" if os.name == "nt" else "sample")
        for name in ("LIS", "OnlineLIS", "RollbackLIS"):
            page = root / "docs" / f"{name}.md"
            snippets = re.findall(r"^```cpp\n(.*?)^```$", page.read_text(encoding="utf-8"), re.S | re.M)
            snippets = [s for s in snippets if re.search(r"\bint\s+main\s*\(", s)]
            if not snippets:
                raise ValueError(f"Missing example in {page.name}")
            for source in snippets:
                subprocess.run([compiler, "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                                "-I.", "-x", "c++", "-", "-o", str(exe)], cwd=root,
                               input=source.encode(), check=True)
                subprocess.run([str(exe)], check=True)
            print(f"Checked {page.name}")


if __name__ == "__main__":
    main()
