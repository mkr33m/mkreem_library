# Check contiguous layout, indexing, overflow and value semantics.
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/ndarray.cpp -o "$RUNNER_TEMP/ndarray"
"$RUNNER_TEMP/ndarray"
