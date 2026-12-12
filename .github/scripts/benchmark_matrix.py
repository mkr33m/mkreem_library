"""Run from a clone that includes the pre-matrix commit. Write CSV to stdout."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile


def main():
    root = Path(__file__).resolve().parents[2]
    base = "1f9e8ac3c00876977b535228cb24d8bed781e9f5"
    legacy = subprocess.check_output(["git", "show", base + ":Math/Matrix.hpp"], cwd=root).decode()
    # All dependencies have already been included outside the namespace.
    legacy = legacy[legacy.index("// 行列の構造体"):legacy.index("#endif // Matrix_HPP")]
    compiler = os.environ.get("CXX", "g++")
    opts = sys.argv[1:] or ["-O3", "-march=native"]
    with tempfile.TemporaryDirectory() as temp:
        tmp = Path(temp)
        (tmp / "legacy.hpp").write_text("namespace legacy {\n" + legacy + "\n}\n", encoding="utf-8")
        exe = tmp / ("bench.exe" if os.name == "nt" else "bench")
        cmd = [compiler, "-std=c++17", "-DNDEBUG", *opts, "-Iac-library", "-I" + temp,
               "-x", "c++", "benchmarks/matrix.cpp.in", "-o", str(exe)]
        print(" ".join(cmd), file=sys.stderr)
        subprocess.run(cmd, cwd=root, check=True)
        # Keep the 5 samples on the same logical CPU on hybrid laptops when requested.
        if "BENCH_CPU" in os.environ:
            cpu = int(os.environ["BENCH_CPU"])
            if os.name == "nt":
                import ctypes
                k = ctypes.WinDLL("kernel32", use_last_error=True)
                if not k.SetProcessAffinityMask(ctypes.c_void_p(-1), ctypes.c_size_t(1 << cpu)):
                    raise ctypes.WinError(ctypes.get_last_error())
            else:
                os.sched_setaffinity(0, {cpu})
            print(f"Logical CPU {cpu}", file=sys.stderr)
        subprocess.run([str(exe)], cwd=root, check=True)


if __name__ == "__main__":
    main()
