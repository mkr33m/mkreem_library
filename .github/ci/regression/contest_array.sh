g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/contest_array.cpp -o "$RUNNER_TEMP/contest-array"
"$RUNNER_TEMP/contest-array"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/contest_array.cpp -o "$RUNNER_TEMP/contest-array-release"
"$RUNNER_TEMP/contest-array-release"
