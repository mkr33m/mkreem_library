"""Run from a clone containing BASE. Compare identical workloads in alternating order."""
from pathlib import Path
from statistics import median
from time import perf_counter
from io import BytesIO
import os
import random
import subprocess
import sys
import tempfile
import zipfile

BASE = "484c3d931dba41afd2834566afc104034a124b9a"
ROOT = Path(__file__).resolve().parents[2]


def main():
    os.chdir(ROOT)
    compiler = os.environ.get("CXX", "g++")
    flags = sys.argv[1:] or ["-O2"]
    cmd = [compiler, "-std=c++17", "-DNDEBUG", *flags, "-x", "c++"]
    # The historical benchmark and its driver use the external reference type.
    if os.environ.get("ACL_INCLUDE_DIR"):
        cmd.extend(["-isystem", os.environ["ACL_INCLUDE_DIR"]])
    print(" ".join(cmd), flush=True)
    subprocess.run([compiler, "--version"], check=True)
    if Path("/proc/cpuinfo").is_file():
        print(next(s for s in Path("/proc/cpuinfo").read_text().splitlines()
                   if s.startswith(("model name", "Processor"))))
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        old = tmp / "base"
        driver = "tests/verify/matrix/matrix_product.test.cpp"
        archive = subprocess.check_output(["git", "archive", "--format=zip", BASE,
                                           "Math", "Others", "tests/verify/matrix"])
        with zipfile.ZipFile(BytesIO(archive)) as data:
            data.extractall(old)
        bins = []
        for label, root in [("before", old), ("after", ROOT)]:
            exe, io = tmp / (label + ".exe"), tmp / (label + "_io.exe")
            includes = ["-I" + str(root), "-I."]
            extra = ["-DMEASURE_STRASSEN"] if label == "after" else []
            subprocess.run([*cmd, *includes, *extra, "benchmarks/matrix_tuning.cpp.in", "-o", exe], check=True)
            subprocess.run([*cmd, *includes, root / driver, "-o", io], check=True)
            bins.append((exe, io))
        rng = random.Random(20261223)
        data = tmp / "dense.in"
        with data.open("wb") as fp:
            fp.write(b"1024 1024 1024\n")
            for _ in range(2048):
                row = " ".join(str(rng.randrange(998244353)) for _ in range(1024))
                fp.write((row + "\n").encode())
        samples = [{}, {}]
        ref = None
        for trial in range(8):
            for index in (range(2) if trial % 2 == 0 else (1, 0)):
                exe, io = bins[index]
                results = dict(line.split() for line in
                               subprocess.check_output([exe], text=True).splitlines())
                with data.open("rb") as src, (tmp / "out").open("wb") as dst:
                    start = perf_counter()
                    subprocess.run([io], stdin=src, stdout=dst, check=True)
                    results["product1024_with_io"] = (perf_counter() - start) * 1000
                output = (tmp / "out").read_bytes()
                if ref is not None and output != ref:
                    raise RuntimeError("Matrix Product output mismatch")
                ref = output
                if trial:
                    for name, ms in results.items():
                        samples[index].setdefault(name, []).append(float(ms))
        print("operation,before_ms,after_ms,speedup,before_samples,after_samples")
        for name, y in samples[1].items():
            # For recursion depths, use the new AVX2 kernel without splitting as baseline.
            x = samples[1]["depth0_" + name.split("_")[1]] if name.startswith("depth") else samples[0][name]
            print(f"{name},{median(x):.4f},{median(y):.4f},{median(x)/median(y):.3f},"
                  + " ".join(f"{t:.4f}" for t in x) + "," + " ".join(f"{t:.4f}" for t in y))


if __name__ == "__main__":
    main()
