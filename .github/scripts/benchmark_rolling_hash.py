"""Build the original and current implementations together and emit CSV."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    root = Path(__file__).resolve().parents[2]
    # String/RollingHash.hpp from the tree at 7d8c2d1.
    blob = "f706ef46d6a6a4b2cacf4d79de4f0097ba218b3f"
    source = subprocess.check_output(["git", "cat-file", "blob", blob], cwd=root).decode()
    legacy = source[source.index("class RollingHash"):source.index("#endif")]
    with tempfile.TemporaryDirectory() as directory:
        tmp = Path(directory)
        (tmp / "legacy.hpp").write_text("namespace legacy {\n" + legacy + "\n}\n", encoding="utf-8")
        exe = tmp / ("benchmark.exe" if os.name == "nt" else "benchmark")
        options = sys.argv[1:] or ["-O3", "-march=native"]
        cmd = [os.environ.get("CXX", "g++"), "-std=c++17", "-DNDEBUG", *options,
               "-I" + directory, "-x", "c++", "benchmarks/rolling_hash.cpp.in", "-o", str(exe)]
        print(" ".join(cmd), file=sys.stderr)
        subprocess.run(cmd, cwd=root, check=True)
        if "BENCH_CPU" in os.environ:
            cpu = int(os.environ["BENCH_CPU"])
            if os.name == "nt":
                import ctypes
                api = ctypes.WinDLL("kernel32", use_last_error=True)
                if not api.SetProcessAffinityMask(ctypes.c_void_p(-1), ctypes.c_size_t(1 << cpu)):
                    raise ctypes.WinError(ctypes.get_last_error())
            else:
                os.sched_setaffinity(0, {cpu})
        subprocess.run([str(exe)], cwd=root, check=True)


if __name__ == "__main__":
    main()
