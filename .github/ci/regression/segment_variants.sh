# Persistent/sparse trees, lazy presets and Beats against independent models.
exe="$RUNNER_TEMP/segment-variants"
g++ -std=c++17 -Iac-library -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/segment_variants.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -Iac-library -O3 -DNDEBUG -Wall -Wextra -Werror \
    tests/segment_variants.cpp -o "$exe-release"
"$exe-release"
