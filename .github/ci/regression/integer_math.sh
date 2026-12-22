# Check prime tables, integer roots, powers and rounding
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/integer_math.cpp -o "$RUNNER_TEMP/integer-math"
"$RUNNER_TEMP/integer-math"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror \
  tests/integer_math.cpp -o "$RUNNER_TEMP/integer-math-release"
"$RUNNER_TEMP/integer-math-release"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror tests/integer_math.cpp -o "$RUNNER_TEMP/integer-math-clang"
"$RUNNER_TEMP/integer-math-clang"
