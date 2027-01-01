g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/primitive_root.cpp -o "$RUNNER_TEMP/primitive-root-test"
"$RUNNER_TEMP/primitive-root-test"
g++ -std=c++20 -O2 -Wall -Wextra -Werror -DMKREEM_FACTORIZATION_PORTABLE \
    tests/primitive_root.cpp -o "$RUNNER_TEMP/primitive-root-portable"
"$RUNNER_TEMP/primitive-root-portable"
