# Check interval updates, ordered queries, set operations and integer limits
g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/rangeset.cpp -o "$RUNNER_TEMP/rangeset-sanitized"
"$RUNNER_TEMP/rangeset-sanitized"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/rangeset.cpp -o "$RUNNER_TEMP/rangeset-release"
"$RUNNER_TEMP/rangeset-release"
