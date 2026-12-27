# Check exact arithmetic, stable sorting, bounded approximation and Stern-Brocot paths.
for suite in fraction stern_brocot; do
    g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -I. -Iac-library \
        -fsanitize=address,undefined -fno-sanitize-recover=all \
        "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite"
    "$RUNNER_TEMP/$suite"
    clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I. -Iac-library \
        "tests/$suite.cpp" -o "$RUNNER_TEMP/$suite-clang"
    "$RUNNER_TEMP/$suite-clang"
done
