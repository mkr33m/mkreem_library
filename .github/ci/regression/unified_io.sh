set -euo pipefail
work="$RUNNER_TEMP/unified-io"
mkdir -p "$work"
# 内部ヘッダーを一括 include / default に追加していないことを確認する。
git ls-files -z '*.hpp' gen.py default_libraries.txt | tar --null -T - -cf - | tar -C "$work" -xf -
(cd "$work" && python3 gen.py && python3 gen.py check)
cmp "$work/all_includes.hpp" all_includes.hpp
cmp "$work/default_includes.hpp" default_includes.hpp

python3 - "$work" <<'PY'
from pathlib import Path
import sys

work = Path(sys.argv[1])
numbers = " ".join(map(str, range(-15000, 15000)))
(work / "in").write_text("""3 2
1 2
2 3
0 2 -0.5
1 2 5000000000
2 3 3
3
1 2
.#
1267650600228229401496703205376
1 2 3 4
5 6
a ba
""" + numbers + "\n91 1 2 2")
(work / "expected").write_text("""2
3 2 1
1 5000000003
Yes
No
.#
1267650600228229401496703205376
10 11
3
[2, 4)


1 0
A bc 3 4
1 2 3 4 5
-9223372036854775808 18446744073709551615 1267650600228229401496703205376
1.250 v7 0
""" + "a" * 65537 + "\n-8 " + numbers + "\n91\n")
PY

check_io() {
    "$@" -std=c++17 -Wall -Wextra -Werror -O2 tests/unified_io.cpp -o "$work/io"
    "$work/io" < "$work/in" > "$work/actual"
    cmp "$work/expected" "$work/actual"
    echo "Unified I/O passed ($*)"
}
check_io g++
check_io g++ -include Others/FastIO.hpp -DINPUT_FASTIO
check_io clang++ -include Others/FastIO.hpp -DINPUT_FASTIO -DINPUT_FIRST
check_io clang++ -include Others/FastIO.hpp -DINPUT_FASTIO

# 提出用に Graph.hpp が先に展開されても、INT と辺入力は同じバッファを読む。
python3 tools/submission.py tests/verify/connectivity_geometry/scc.test.cpp > "$work/bundle.cpp"
env -u CPLUS_INCLUDE_PATH g++ -std=c++17 -O2 "$work/bundle.cpp" -o "$work/bundle"
test "$(printf '3 3\n0 1\n1 0\n1 2\n' | "$work/bundle")" = $'2\n2 0 1\n1 2'
