# Debug printing, lazy conditions, failure messages and submission builds
for suite in debug debug_random debug_disabled; do
  g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite"
  (cd "$RUNNER_TEMP" && "./$suite")
done
ulimit -c 0
for mode in assert eq; do
  if "$RUNNER_TEMP/debug" "$mode" >"$RUNNER_TEMP/debug-$mode.log" 2>&1; then
    echo "debug assertion failed to stop the program"
    exit 1
  fi
  grep -Fq "failure-$mode" "$RUNNER_TEMP/debug-$mode.log"
done
# Check that all(a) and debug(a) work together in both generated headers.
for header in all_includes.hpp default_includes.hpp; do
  printf '#define LOCAL\n#include "%s"\nint main() { std::vector<int> a; std::sort(all(a)); debug(a); }\n' "$header" |
    g++ -I. -std=gnu++20 -DNDEBUG -fsyntax-only -x c++ -
done
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/debug.cpp -o "$RUNNER_TEMP/debug-release"
(cd "$RUNNER_TEMP" && ./debug-release)
python .github/scripts/check_debug_examples.py
