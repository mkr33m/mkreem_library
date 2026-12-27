g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/two_pointers.cpp -o "$RUNNER_TEMP/two-pointers"
"$RUNNER_TEMP/two-pointers"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/two_pointers.cpp -o "$RUNNER_TEMP/two-pointers-release"
"$RUNNER_TEMP/two-pointers-release"
