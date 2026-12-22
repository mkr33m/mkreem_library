# Check portable rolling hashes
sources=(tests/rolling_hash.cpp tests/rolling_hash_other_tu.cpp tests/rolling_hash_2d.cpp)
g++ -std=c++17 -O2 -Wall -Wextra -Werror -DMKREEM_ROLLING_HASH_PORTABLE \
  "${sources[@]}" -o "$RUNNER_TEMP/rolling-hash-portable"
"$RUNNER_TEMP/rolling-hash-portable"

# Compile and run the rolling hash examples
python .github/scripts/check_rolling_hash_examples.py
