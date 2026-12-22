# Check binomial coefficients, including release builds
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/binom.cpp -o "$RUNNER_TEMP/binom-test"
"$RUNNER_TEMP/binom-test"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/binom.cpp -o "$RUNNER_TEMP/binom-release"
"$RUNNER_TEMP/binom-release"

# Compile and run the binomial coefficient examples
python .github/scripts/check_binom_examples.py
