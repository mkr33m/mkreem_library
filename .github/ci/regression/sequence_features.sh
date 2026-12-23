# Mutable sequences and two-stack aggregations.
exe="$RUNNER_TEMP/sequence-features"
g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/sequence_features.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror \
    tests/sequence_features.cpp -o "$exe-release"
"$exe-release"
