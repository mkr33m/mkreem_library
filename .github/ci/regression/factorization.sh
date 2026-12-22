# Check 64-bit factorization and divisor order
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/factorization.cpp -o "$RUNNER_TEMP/factorization-test"
"$RUNNER_TEMP/factorization-test"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -DMKREEM_FACTORIZATION_PORTABLE \
  tests/factorization.cpp -o "$RUNNER_TEMP/factorization-portable"
"$RUNNER_TEMP/factorization-portable"
