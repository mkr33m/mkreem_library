# Reference comparisons and iterative traversal stress tests
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/graph_extensions.cpp -o "$RUNNER_TEMP/graph-extensions"
"$RUNNER_TEMP/graph-extensions"
