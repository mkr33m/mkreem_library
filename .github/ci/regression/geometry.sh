# Run geometry regressions
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/geometry.cpp tests/geometry_other_tu.cpp -o "$RUNNER_TEMP/geometry"
"$RUNNER_TEMP/geometry"

# Check polar angle sorting and queries against an independent ordering
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/arg_sort.cpp -o "$RUNNER_TEMP/arg-sort"
"$RUNNER_TEMP/arg-sort"
