# Check branching histories, rollback, graph invariants and component aggregates.
for suite in unionfind_history unionfind_components; do
  g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-sanitized"
  "$RUNNER_TEMP/$suite-sanitized"
  clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-release"
  "$RUNNER_TEMP/$suite-release"
done
