# Check component order, merge callbacks and point updates against a naive partition
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/unionfind.cpp -o "$RUNNER_TEMP/unionfind-test"
"$RUNNER_TEMP/unionfind-test"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/unionfind.cpp -o "$RUNNER_TEMP/unionfind-release"
"$RUNNER_TEMP/unionfind-release"
