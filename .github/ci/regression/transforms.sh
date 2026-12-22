# Check transforms, convolutions and set power series
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/zeta_mobius.cpp -o "$RUNNER_TEMP/zeta-test"
"$RUNNER_TEMP/zeta-test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -DMKREEM_ZETA_PORTABLE \
  tests/zeta_mobius.cpp -o "$RUNNER_TEMP/zeta-portable"
"$RUNNER_TEMP/zeta-portable"
