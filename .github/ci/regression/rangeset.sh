# Check interval updates, ordered queries, set operations and integer limits
g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/rangeset.cpp -o "$RUNNER_TEMP/rangeset-sanitized"
"$RUNNER_TEMP/rangeset-sanitized"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/rangeset.cpp -o "$RUNNER_TEMP/rangeset-release"
"$RUNNER_TEMP/rangeset-release"

# Compile the four complete programs in the reference and check their output.
python - <<'PY'
from pathlib import Path
import os
import re
import subprocess

page = Path("docs/RangeSet.md").read_text(encoding="utf-8")
sources = re.findall(r"^```cpp\n(.*?)^```$", page, re.M | re.S)
expected = [
    ["2", "8", "2", "3", "[0, 3)", "[5, 8)", "5 8", "0", "1 0"],
    ["8", "5", "21", "-1", "3", "14", "4", "20", "13"],
    ["[1,4) [7,8)", "[1,9)", "[3,4) [7,8)", "[1,3)", "[1,3) [4,7) [8,9)", "[1,9)", "[0,1) [5,9)"],
    ["0", "9223372036854775807", "9223372036854775802", "out_of_range"],
]
if len(sources) != len(expected):
    raise ValueError("Check the number of RangeSet examples")
for i, (source, answer) in enumerate(zip(sources, expected), 1):
    exe = Path(os.environ["RUNNER_TEMP"]) / f"rangeset-example-{i}"
    subprocess.run(["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-I.", "-x", "c++", "-", "-o", exe], input=source, text=True, check=True)
    output = subprocess.check_output([exe], text=True, timeout=10)
    if [line.rstrip() for line in output.splitlines()] != answer:
        raise ValueError(f"RangeSet example {i}: {output!r} != {answer!r}")
    print(f"Checked RangeSet example {i}")
PY
