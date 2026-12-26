# Compression, inversions, monotone scans, RLE, sparse table and Fenwick trees.
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/array_tools.cpp -o "$RUNNER_TEMP/array-tools"
"$RUNNER_TEMP/array-tools"

# __int128 / unsigned __int128 のレイアウトと ABI が -std=c++17 と -std=gnu++17 で一致することを確認する。
g++ -std=c++17 -O2 -Wall -Wextra -Werror -DARRAY_TOOLS_INT128_TU1 -c \
  tests/array_tools_int128_abi.cpp -o "$RUNNER_TEMP/array-tools-int128-tu1.o"
g++ -std=gnu++17 -O2 -Wall -Wextra -Werror -c \
  tests/array_tools_int128_abi.cpp -o "$RUNNER_TEMP/array-tools-int128-tu2.o"
g++ "$RUNNER_TEMP/array-tools-int128-tu1.o" "$RUNNER_TEMP/array-tools-int128-tu2.o" \
  -o "$RUNNER_TEMP/array-tools-int128-abi"
"$RUNNER_TEMP/array-tools-int128-abi"
