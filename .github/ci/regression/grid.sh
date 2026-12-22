# Check Grid operations against naive results
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/grid.cpp -o "$RUNNER_TEMP/grid-test"
"$RUNNER_TEMP/grid-test"
