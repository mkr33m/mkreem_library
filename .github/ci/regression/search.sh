# Check binary and unimodal searches against naive results
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/search.cpp -o "$RUNNER_TEMP/search-test"
"$RUNNER_TEMP/search-test"
g++ -std=c++20 -O2 -Wall -Wextra -Werror tests/search.cpp -o "$RUNNER_TEMP/search-test-20"
"$RUNNER_TEMP/search-test-20"
