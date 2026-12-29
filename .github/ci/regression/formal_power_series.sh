g++ -std=c++17 -O2 -Wall -Wextra -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/fps"
"$RUNNER_TEMP/fps"
mkdir "$RUNNER_TEMP/headers"
git ls-files -z -- '*.hpp' gen.py default_libraries.txt | tar -cf - --null -T - | tar -xf - -C "$RUNNER_TEMP/headers"
(
    cd "$RUNNER_TEMP/headers"
    python3 gen.py
    python3 gen.py check
)
cmp "$RUNNER_TEMP/headers/all_includes.hpp" all_includes.hpp
g++ -std=c++17 -O3 -DNDEBUG -I. benchmarks/formal_power_series.cpp -o "$RUNNER_TEMP/timing"
"$RUNNER_TEMP/timing"
for t in tests/verify/fps/*.test.cpp; do
    python3 tools/submission.py "$t" -o "$RUNNER_TEMP/$(basename "$t")"
done
wc -c "$RUNNER_TEMP"/*.test.cpp
clang++ -std=c++17 -O2 -DCONVOLUTION_PORTABLE -DMODINT_PORTABLE -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/portable"
"$RUNNER_TEMP/portable"
