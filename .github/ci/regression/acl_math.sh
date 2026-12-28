g++ -std=c++17 -O2 -I. -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    tests/acl_math.cpp -o "$RUNNER_TEMP/acl_math"
"$RUNNER_TEMP/acl_math"
clang++ -std=c++17 -O2 -I. -Wall -Wextra -Werror \
    tests/acl_math.cpp -o "$RUNNER_TEMP/acl_math_clang"
"$RUNNER_TEMP/acl_math_clang"
