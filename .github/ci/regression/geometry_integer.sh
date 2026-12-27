# Compare minimum enclosing circles and farthest outside points with exact references.
g++ -std=c++17 -O2 -I. -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    tests/perf_geometry_integer.cpp -o "$RUNNER_TEMP/geometry_integer"
"$RUNNER_TEMP/geometry_integer"
