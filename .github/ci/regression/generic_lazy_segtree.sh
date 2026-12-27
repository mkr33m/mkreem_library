for name in generic_lazy_segtree generic_lazy_tree; do
    exe="$RUNNER_TEMP/$name"
    g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
        -fno-sanitize-recover=all "tests/$name.cpp" -o "$exe"
    "$exe"
    clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror "tests/$name.cpp" -o "$exe-release"
    "$exe-release"
done
