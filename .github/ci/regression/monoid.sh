g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    tests/monoid.cpp -o "$RUNNER_TEMP/monoid-sanitized"
"$RUNNER_TEMP/monoid-sanitized"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/monoid.cpp -o "$RUNNER_TEMP/monoid-release"
"$RUNNER_TEMP/monoid-release"
