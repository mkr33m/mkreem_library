# Check all six groups of integer utilities with and without assertions.
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/math_utilities.cpp -o "$RUNNER_TEMP/math-utilities"
"$RUNNER_TEMP/math-utilities"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror \
  tests/math_utilities.cpp -o "$RUNNER_TEMP/math-utilities-release"
"$RUNNER_TEMP/math-utilities-release"
