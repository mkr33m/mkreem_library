"""Compile Debug examples and compare diagnostics, including the deliberate assertion failure."""
import os
from pathlib import Path
import re
import signal
import subprocess
from tempfile import TemporaryDirectory


def check(source, expected, directory):
    exe = directory / ("sample.exe" if os.name == "nt" else "sample")
    cpp = directory / "main.cpp"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra",
                    "-I.", "-Iac-library", str(cpp), "-o", str(exe)], check=True)
    result = subprocess.run([str(exe)], capture_output=True, cwd=directory, text=True, timeout=10)
    failure = "Assertion failed:" in expected
    codes = ({3} if os.name == "nt" else {-signal.SIGABRT}) if failure else {0}
    actual = "\n".join(line.rstrip() for line in result.stdout.splitlines())
    if result.returncode not in codes or actual != expected.rstrip():
        raise RuntimeError(f"{source}\nExpected {expected!r}, got {result!r}")
    return result.stderr


def main():
    page = Path("docs/Debug.md").read_text(encoding="utf-8")
    samples = re.finditer(r"^```cpp\n(.*?)^```$", page, re.M | re.S)
    count = 0
    with TemporaryDirectory() as tmp:
        for m in samples:
            source = m.group(1)
            if not re.search(r"\bint\s+main\s*\(", source):
                continue
            output = re.match(r"\s*```text\n(.*?)^```", page[m.end():], re.M | re.S)
            if output:
                expected, stderr = output.group(1), ""
            elif "debug::set_output(std::cerr)" in source:
                expected, stderr = "6", "ans = 6\n"
            else:
                raise ValueError(f"Missing output for {source}")
            if check(source, expected, Path(tmp)) != stderr:
                raise RuntimeError(f"Unexpected stderr for {source}")
            count += 1
        if not count:
            raise ValueError("No runnable Debug samples")
        print(f"Checked {count} Debug examples")


if __name__ == "__main__":
    main()
