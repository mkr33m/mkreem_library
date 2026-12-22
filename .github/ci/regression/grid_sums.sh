# Compare rectangle operations against direct enumeration, including integer endpoints.
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/grid_sums.cpp -o "$RUNNER_TEMP/grid-sums"
"$RUNNER_TEMP/grid-sums"
