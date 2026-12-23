exe="$RUNNER_TEMP/segtree-1d"
g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/segtree_1d.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror tests/segtree_1d.cpp -o "$exe-release"
"$exe-release"
