# Test both diagnostic and optimized builds with independent reference implementations.
for name in quotient_ranges quotient_table quotient_sums; do
    exe="$RUNNER_TEMP/$name"
    g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
        -fno-sanitize-recover=all "tests/$name.cpp" -o "$exe"
    "$exe"
    clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror "tests/$name.cpp" -o "$exe-release"
    "$exe-release"
done
