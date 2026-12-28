g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/two_sat.cpp -o "$RUNNER_TEMP/two-sat"
"$RUNNER_TEMP/two-sat"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror \
    tests/two_sat.cpp -o "$RUNNER_TEMP/two-sat-release"
"$RUNNER_TEMP/two-sat-release"
