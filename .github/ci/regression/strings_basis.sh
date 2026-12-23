exe="$RUNNER_TEMP/strings_basis"
g++ -std=c++17 -O1 -I. -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/strings_basis.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -I. -Wall -Wextra -Werror -funsigned-char \
    tests/strings_basis.cpp -o "$exe-release"
"$exe-release"
