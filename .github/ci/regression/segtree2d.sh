# Check dense, compressed and online sparse queries, dual updates and rectangle sums.
for test in segtree2d dynamic_segtree2d dual_segtree2d rectangle_add_sum2d; do
    exe="$RUNNER_TEMP/$test"
    g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
        -fno-sanitize-recover=all "tests/$test.cpp" -o "$exe"
    "$exe"
    clang++ -std=c++20 -O3 -DNDEBUG -DMKREEM_SEGTREE_PORTABLE -Wall -Wextra -Werror \
        "tests/$test.cpp" -o "$exe"
    "$exe"
done
