exe="$RUNNER_TEMP/slope-trick"
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/slope_trick.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror tests/slope_trick.cpp -o "$exe-release"
"$exe-release"

for src in tests/verify/slope_trick/*.test.cpp; do
    python3 tools/submission.py "$src" > "$RUNNER_TEMP/${src##*/}"
done
g++ -std=c++17 -O2 "$RUNNER_TEMP/min_plus_convolution_convex_convex.test.cpp" -o "$exe-bundled"
test "$(printf '3 3\n1 0 3\n4 2 2\n' | "$exe-bundled")" = "5 3 2 2 5"
test "$(printf '1 2\n3\n0 1000000000\n' | "$exe-bundled")" = "3 1000000003"

awk '/^```cpp$/ { code=1; next } /^```$/ { code=0 } code' docs/SlopeTrick.md > "$exe-example.cpp"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -I. "$exe-example.cpp" -o "$exe-example"
awk '/^```text$/ { out=1; next } /^```$/ { out=0 } out' docs/SlopeTrick.md > "$exe-expected"
"$exe-example" > "$exe-actual"
diff -u "$exe-expected" "$exe-actual"

# 大規模な操作列でも各段階の最小値を比較する。時間は合否に使わない。
g++ -std=c++17 -O3 -I. -DNDEBUG benchmarks/slope_trick.cpp -o "$exe-bench"
"$exe-bench"
