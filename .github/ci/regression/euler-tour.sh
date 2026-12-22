# Check Euler tours, path and subtree queries and rerooting
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -Iac-library -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/regression/euler_tour.cpp -o "$RUNNER_TEMP/euler-tour-test"
"$RUNNER_TEMP/euler-tour-test"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Iac-library \
  tests/regression/euler_tour.cpp -o "$RUNNER_TEMP/euler-tour-release"
"$RUNNER_TEMP/euler-tour-release"
