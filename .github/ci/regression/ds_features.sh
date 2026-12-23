# Exercise compressed row splits, both arithmetic actions and recycled sparse transitions.
exe="$RUNNER_TEMP/ds_features"
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -Iac-library -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/ds_features.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror -Iac-library \
    tests/ds_features.cpp -o "$exe"
"$exe"
