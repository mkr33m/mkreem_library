# Check Mo orders, rollback, point updates and tree paths
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/mo.cpp -o "$RUNNER_TEMP/mo-test"
"$RUNNER_TEMP/mo-test"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/mo.cpp -o "$RUNNER_TEMP/mo-release"
"$RUNNER_TEMP/mo-release"
