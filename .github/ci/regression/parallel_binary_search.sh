g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/parallel_binary_search.cpp -o "$RUNNER_TEMP/parallel-binary-search"
"$RUNNER_TEMP/parallel-binary-search"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror \
    tests/parallel_binary_search.cpp -o "$RUNNER_TEMP/parallel-binary-search-release"
"$RUNNER_TEMP/parallel-binary-search-release"
