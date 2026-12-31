# Run geometry regressions
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/geometry.cpp tests/geometry_other_tu.cpp -o "$RUNNER_TEMP/geometry"
"$RUNNER_TEMP/geometry"

# Check polar angle sorting and queries against an independent ordering
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/arg_sort.cpp -o "$RUNNER_TEMP/arg-sort"
"$RUNNER_TEMP/arg-sort"

# 両ページの先頭の使用例を、それぞれ独立したプログラムとして実行する。
for page in geometry geometry_integer; do
    exe="$RUNNER_TEMP/$page-example"
    awk '/^```cpp$/ { code=1; next } code && /^```$/ { exit } code' "docs/$page.md" > "$exe.cpp"
    g++ -std=c++17 -I. "$exe.cpp" -o "$exe"
    "$exe"
    echo "Passed docs/$page.md example"
done
