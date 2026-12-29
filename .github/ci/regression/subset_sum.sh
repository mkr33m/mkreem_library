exe="$RUNNER_TEMP/subset_sum"
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/subset_sum.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror tests/subset_sum.cpp -o "$exe-release"
"$exe-release"

awk -v out="$exe" '
    /^```cpp$/ { ++n; code = 1; next }
    /^```$/ { code = 0 }
    code { print > (out n ".cpp") }
' docs/SubsetSum.md
for i in 1 2; do
    g++ -std=c++17 -I. "$exe$i.cpp" -o "$exe-example"
    "$exe-example" > "$exe$i.out"
done
test "$(xargs < "${exe}2.out")" = "0 1 1 0 12 14"

# Measure on the tuning branch only.
if [[ "${GITHUB_HEAD_REF:-}" == "perf/subset-sum-fused" ]]; then
    bash benchmarks/subset_sum.sh
    CXXFLAGS=-O2 bash benchmarks/subset_sum.sh
fi
