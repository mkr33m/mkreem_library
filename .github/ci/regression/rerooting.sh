# Compare all roots and both sides of every edge, including noncommutative folds.
g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/rerooting.cpp -o "$RUNNER_TEMP/rerooting-ubsan"
"$RUNNER_TEMP/rerooting-ubsan"
clang++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Werror \
  tests/rerooting.cpp -o "$RUNNER_TEMP/rerooting-release"
"$RUNNER_TEMP/rerooting-release"
