exe="$RUNNER_TEMP/z_algorithm"
g++ -std=c++17 -O1 -I. -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/z_algorithm.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -I. -Wall -Wextra -Werror -funsigned-char tests/z_algorithm.cpp -o "$exe-release"
"$exe-release"
