# Check fixed-universe membership, updates and predecessor/successor queries.
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/fast_set.cpp -o "$RUNNER_TEMP/fast-set"
"$RUNNER_TEMP/fast-set"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/fast_set.cpp -o "$RUNNER_TEMP/fast-set-release"
"$RUNNER_TEMP/fast-set-release"
