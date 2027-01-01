g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/primitive_root.cpp -o "$RUNNER_TEMP/primitive-root-test"
"$RUNNER_TEMP/primitive-root-test"
g++ -std=c++20 -O2 -Wall -Wextra -Werror -DMKREEM_FACTORIZATION_PORTABLE \
    tests/primitive_root.cpp -o "$RUNNER_TEMP/primitive-root-portable"
"$RUNNER_TEMP/primitive-root-portable"

# 掲載した C++ の使用例を実行して assert を検査する。
python3 - <<'PY'
import os
from pathlib import Path
import re
import subprocess

page = Path("docs/primitive_root.md").read_text(encoding="utf-8")
examples = re.findall(r"^```cpp\n(.*?)^```$", page, re.M | re.S)
assert examples
exe = Path(os.environ["RUNNER_TEMP"]) / "primitive-root-example"
for source in examples:
    subprocess.run(["g++", "-std=c++17", "-O2", "-I.", "-x", "c++", "-", "-o", str(exe)],
                   text=True, input=source, check=True)
    subprocess.run([exe], check=True, timeout=5)
print(f"Verified {len(examples)} primitive root examples")
PY
