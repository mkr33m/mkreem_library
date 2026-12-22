# Check Zobrist dictionaries, collections, range queries, updates and boards
for suite in zobrist zobrist_collections zobrist_dynamic zobrist_queries; do
  g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-sanitized"
  "$RUNNER_TEMP/$suite-sanitized"
  g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-release"
  "$RUNNER_TEMP/$suite-release"
done
