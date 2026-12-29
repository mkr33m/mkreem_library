exe="$RUNNER_TEMP/slope-trick"
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/slope_trick.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror tests/slope_trick.cpp -o "$exe-release"
"$exe-release"

for src in tests/verify/slope_trick/*.test.cpp; do
    python3 tools/submission.py "$src" > "$exe.cpp"
done
g++ -std=c++17 -O2 "$exe.cpp" -o "$exe-bundled"
test "$(printf '3 3\n1 0 3\n4 2 2\n' | "$exe-bundled")" = "5 3 2 2 5"

# PR 上の初回比較
python3 gen.py
python3 gen.py check
git diff --exit-code -- all_includes.hpp default_includes.hpp
g++ -std=c++17 -O3 -I. -DNDEBUG benchmarks/slope_trick.cpp -o "$exe-bench"
"$exe-bench"
