set -euo pipefail
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie \
    tests/input_vector.cpp -o "$RUNNER_TEMP/input-vector"
"$RUNNER_TEMP/input-vector"

{
    cat <<'INPUT'
2 -5000000000 #
1 7
2 1
.#
#.
1 2 3 4
1 2 3 4 5 6
1 2 3 4 5 6 7 8
1 2 3 4 5 6 7 8 9 10
1 2 3 4 5 6
1 2 3 4 5 6 7 8
3 x ab 6000000000
-7 ? cd -9
42 abc 1.25 -5e-1 1267650600228229401496703205376
0 1 0 1
1 2 3 4
INPUT
    seq -10000 9999
    printf 91
} > "$RUNNER_TEMP/input-data"

# FastIO の型を使うだけなら、通常版のマクロは std::cin のまま。
g++ -std=c++20 -include Others/FastIO.hpp tests/default_includes.cpp -o "$RUNNER_TEMP/fast-io-cin"
"$RUNNER_TEMP/fast-io-cin" < /dev/null

for mode in cin fast fast-header; do
    flags=()
    if [[ $mode == fast ]]; then
        flags+=(-include Others/FastIO.hpp -DINPUT_FASTIO)
    elif [[ $mode == fast-header ]]; then
        flags+=(-include Others/FastInput.hpp -include Others/FastInput.hpp)
    fi
    g++ -std=c++17 -O2 -Wall -Wextra -Werror "${flags[@]}" tests/input_modes.cpp -o "$RUNNER_TEMP/input-$mode"
    "$RUNNER_TEMP/input-$mode" < "$RUNNER_TEMP/input-data"
done

# Input.hpp が通常入力を選んだ後に切り替えようとすると、明示的なエラーになる。
if g++ -std=c++17 -fsyntax-only -include default_includes.hpp -include Others/FastInput.hpp \
        -x c++ /dev/null 2> "$RUNNER_TEMP/input-order.log"; then
    exit 1
fi
grep -Fq 'Include Others/FastInput.hpp before' "$RUNNER_TEMP/input-order.log"

# コンテスト用の 1 行だけで動作し、他の常用ヘッダーは展開されない。
cat > "$RUNNER_TEMP/fast-input.cpp" <<'CPP'
#include "Others/FastInput.hpp"

int main() {
    INT(n);
    VI(a, n);
    int x;
    input::read(x);
    for (int v : a) x += v;
    input::io.write(x);
}
CPP
oj-bundle -I . "$RUNNER_TEMP/fast-input.cpp" > "$RUNNER_TEMP/fast-input-bundle.cpp"
if grep -Eq 'Others/(Debug|macros)\.hpp' "$RUNNER_TEMP/fast-input-bundle.cpp"; then exit 1; fi
env -u CPLUS_INCLUDE_PATH g++ -std=c++17 -O2 "$RUNNER_TEMP/fast-input-bundle.cpp" -o "$RUNNER_TEMP/fast-input"
test "$(printf '3\n4 5 6\n7' | "$RUNNER_TEMP/fast-input")" = 22

python3 tools/submission.py tests/verify/input/unionfind.test.cpp > "$RUNNER_TEMP/input-bundle.cpp"
env -u CPLUS_INCLUDE_PATH g++ -std=c++17 -O2 "$RUNNER_TEMP/input-bundle.cpp" -o "$RUNNER_TEMP/input-bundle"
test "$(printf '3 3\n0 0 1\n1 0 1\n1 0 2\n' | "$RUNNER_TEMP/input-bundle")" = $'1\n0'

# Input と FastInput の単独実行例を、そのままコンパイルして出力まで確認する。
python3 - "$RUNNER_TEMP" <<'PY'
from pathlib import Path
import re
import subprocess
import sys

doc = "\n".join(Path(path).read_text(encoding="utf-8")
                for path in ("docs/Input.md", "docs/FastInput.md"))
examples = [s for s in re.findall(r"```cpp\n(.*?)\n```", doc, re.S) if "int main()" in s]
cases = [
    ("3 2\n1 2\n2 3\n", "2\n3 2\nNo\n"),
    ("3 2\n7 8 9\n1 2\n2 3\n", "24\n0 1\n1 2\n"),
    ("abc 170141183460469231731687303715884105727\n", "abc 170141183460469231731687303715884105727\n"),
    ("2\n3 ab\n-7 cd\n", "-7 cd\n"),
    ("3\n0 0 1\n1 0 1\n1 0 2\n", "1\n2\n"),
    ("3\n4 5 6\n", "15\n"),
]
assert len(examples) == len(cases)
exe = Path(sys.argv[1]) / "input-example"
for i, (source, (data, expected)) in enumerate(zip(examples, cases), 1):
    subprocess.run(["g++", "-std=c++17", "-I.", "-x", "c++", "-", "-o", exe],
                   input=source, text=True, check=True)
    result = subprocess.check_output([exe], input=data, text=True, timeout=5)
    assert result == expected, (i, result, expected)
    print(f"Input example {i} passed")
PY
