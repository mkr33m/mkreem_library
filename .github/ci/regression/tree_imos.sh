# Offline vertex and edge additions on tree paths
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -Iac-library -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/tree_imos.cpp -o "$RUNNER_TEMP/tree-imos"
"$RUNNER_TEMP/tree-imos"
