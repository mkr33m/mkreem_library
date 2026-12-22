# Check LIS reconstruction, counts, rollback and optimized searches
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/lis.cpp -o "$RUNNER_TEMP/lis-test"
"$RUNNER_TEMP/lis-test"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/lis.cpp -o "$RUNNER_TEMP/lis-release"
"$RUNNER_TEMP/lis-release"
g++ -std=c++17 -O2 -DMKREEM_LIS_PORTABLE -Wall -Wextra -Werror tests/lis.cpp -o "$RUNNER_TEMP/lis-portable"
"$RUNNER_TEMP/lis-portable"

# Compile and run the LIS examples
python .github/scripts/check_lis_examples.py
