# Check LIS reconstruction, counts, rollback and optimized searches
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/lis.cpp -o "$RUNNER_TEMP/lis-test"
"$RUNNER_TEMP/lis-test"
