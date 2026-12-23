# Compression, inversions, monotone scans, RLE, sparse table and Fenwick trees.
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/array_tools.cpp -o "$RUNNER_TEMP/array-tools"
"$RUNNER_TEMP/array-tools"
