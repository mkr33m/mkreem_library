# Top-k sums, indexed updates, medians and compressed rank queries
for suite in topk topk_indexed topk_compressed; do
  g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-sanitized"
  "$RUNNER_TEMP/$suite-sanitized"
  g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-release"
  "$RUNNER_TEMP/$suite-release"
done
