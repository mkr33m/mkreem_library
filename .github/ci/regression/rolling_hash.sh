# Check rolling hashes against naive sequences and grids
sources=(tests/rolling_hash.cpp tests/rolling_hash_other_tu.cpp tests/rolling_hash_2d.cpp)
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  "${sources[@]}" -o "$RUNNER_TEMP/rolling-hash-test"
"$RUNNER_TEMP/rolling-hash-test"
