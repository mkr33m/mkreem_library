# The existing graph suite also runs tests/doubling.cpp.
for name in dynamic_doubling doubling_static_fast doubling_static_graph; do
    exe="$RUNNER_TEMP/$name"
    g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
        -fno-sanitize-recover=all "tests/$name.cpp" -o "$exe"
    "$exe"
    clang++ -std=c++20 -O3 -Wall -Wextra -Werror "tests/$name.cpp" -o "$exe-release"
    "$exe-release"
done
