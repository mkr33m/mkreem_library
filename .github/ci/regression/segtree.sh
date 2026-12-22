# Check segment tree operations, noncommutative monoids and boundary searches
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/segtree.cpp -o "$RUNNER_TEMP/segtree-test"
"$RUNNER_TEMP/segtree-test"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -DMKREEM_SEGTREE_PORTABLE \
  tests/segtree.cpp -o "$RUNNER_TEMP/segtree-portable"
"$RUNNER_TEMP/segtree-portable"
