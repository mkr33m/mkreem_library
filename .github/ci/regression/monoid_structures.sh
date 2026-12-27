g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/monoid_structures.cpp -o "$RUNNER_TEMP/monoid-structures"
"$RUNNER_TEMP/monoid-structures"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror tests/monoid_structures.cpp -o "$RUNNER_TEMP/monoid-structures-release"
"$RUNNER_TEMP/monoid-structures-release"
