# Top-k sums, indexed updates, medians and compressed rank queries
for suite in topk topk_indexed topk_compressed; do
  g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-sanitized"
  "$RUNNER_TEMP/$suite-sanitized"
  g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-release"
  "$RUNNER_TEMP/$suite-release"
done

# Run the standalone examples and compare their output with the reference.
python3 - <<'PY'
import os
from pathlib import Path
import re
import subprocess

page = Path("docs/TopkSumStructure.md").read_text(encoding="utf-8")
section = page.split("\n## 使用例\n", 1)[1].split("\n## ", 1)[0]
sources = re.findall(r"^```cpp\n(.*?)^```$", section, re.M | re.S)
outputs = re.findall(r"^```text\n(.*?)^```$", section, re.M | re.S)
if not sources or len(sources) != len(outputs):
    raise ValueError("Each example must include its expected output")
exe = Path(os.environ["RUNNER_TEMP"]) / "topk-doc-example"
for i, (source, expected) in enumerate(zip(sources, outputs), 1):
    subprocess.run(["g++", "-std=c++17", "-O2", "-I.", "-Wall", "-Wextra", "-Werror",
                    "-x", "c++", "-", "-o", str(exe)], text=True, input=source, check=True)
    actual = subprocess.check_output([str(exe)], text=True, timeout=5)
    if actual.strip() != expected.strip():
        raise ValueError(f"Example {i}: expected {expected!r}, got {actual!r}")
print(f"Verified {len(sources)} TopkSumStructure examples and outputs")
PY
