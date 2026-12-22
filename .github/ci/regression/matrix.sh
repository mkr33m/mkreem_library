# Check matrix operations and packed GF(2) against naive results
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/matrix.cpp -o "$RUNNER_TEMP/matrix-test"
"$RUNNER_TEMP/matrix-test"
