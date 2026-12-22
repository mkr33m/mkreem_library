# Check LCA queries against naive results
g++ -std=c++17 -O2 -Wall -Wextra tests/lca.cpp -o "$RUNNER_TEMP/lca-test"
"$RUNNER_TEMP/lca-test"

# Check Tree queries against naive results
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  tests/tree.cpp -o "$RUNNER_TEMP/tree-test"
"$RUNNER_TEMP/tree-test"

# Check Doubling and functional graph operations against naive results
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/doubling.cpp -o "$RUNNER_TEMP/doubling-test"
"$RUNNER_TEMP/doubling-test"
