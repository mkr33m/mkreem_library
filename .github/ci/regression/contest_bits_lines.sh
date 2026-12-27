g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/contest_bits_lines.cpp -o "$RUNNER_TEMP/contest-bits-lines"
"$RUNNER_TEMP/contest-bits-lines"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror \
    tests/contest_bits_lines.cpp -o "$RUNNER_TEMP/contest-bits-lines-release"
"$RUNNER_TEMP/contest-bits-lines-release"
