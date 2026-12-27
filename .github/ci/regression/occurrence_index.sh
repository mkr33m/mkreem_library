g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/occurrence_index.cpp -o "$RUNNER_TEMP/occurrence-index"
"$RUNNER_TEMP/occurrence-index"
clang++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/occurrence_index.cpp -o "$RUNNER_TEMP/occurrence-index-release"
"$RUNNER_TEMP/occurrence-index-release"
