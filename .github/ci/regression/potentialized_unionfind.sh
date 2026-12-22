# Check ordinary, rollback, historical, bipartite and aggregate queries
for part in unionfind history components; do
  test="potentialized_$part"
  g++ -std=c++17 -I. -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    "tests/$test.cpp" -o "$RUNNER_TEMP/$test"
  "$RUNNER_TEMP/$test"
done
clang++ -std=c++20 -DNDEBUG -O2 -Wall -Wextra -Werror \
  tests/potentialized_unionfind.cpp -o "$RUNNER_TEMP/potentialized-release"
"$RUNNER_TEMP/potentialized-release"
