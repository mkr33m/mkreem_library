"""Compare the original fixed 60-level implementation to the new one."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    root = Path(__file__).resolve().parents[2]
    source = subprocess.check_output(
        ["git", "show", "fceaa57:Algorithm/Doubling.hpp"], cwd=root
    ).decode()
    legacy = source[source.index("template<class"):source.index("#endif")]
    with tempfile.TemporaryDirectory() as directory:
        tmp = Path(directory)
        (tmp / "legacy_doubling.hpp").write_text(
            "namespace legacy {\n" + legacy + "\n}\n", encoding="utf-8"
        )
        exe = tmp / ("benchmark.exe" if os.name == "nt" else "benchmark")
        options = sys.argv[1:] or ["-O3", "-march=native"]
        subprocess.run(
            [os.environ.get("CXX", "g++"), "-std=c++17", *options,
             "-I" + directory, "-x", "c++", "benchmarks/doubling.cpp.in",
             "-o", str(exe)], cwd=root, check=True
        )
        subprocess.run([str(exe)], cwd=root, check=True)


if __name__ == "__main__":
    main()
