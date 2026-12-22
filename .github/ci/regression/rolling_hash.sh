# Check rolling hashes against naive sequences and grids
sources=(tests/rolling_hash.cpp tests/rolling_hash_other_tu.cpp tests/rolling_hash_2d.cpp)
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  "${sources[@]}" -o "$RUNNER_TEMP/rolling-hash-test"
"$RUNNER_TEMP/rolling-hash-test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -DMKREEM_ROLLING_HASH_PORTABLE \
  "${sources[@]}" -o "$RUNNER_TEMP/rolling-hash-portable"
"$RUNNER_TEMP/rolling-hash-portable"

# Compile and run the rolling hash examples
python .github/scripts/check_rolling_hash_examples.py
