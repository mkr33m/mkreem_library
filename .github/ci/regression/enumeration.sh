# Check combinatorial enumeration, ranks and early termination
sources=(tests/combinatorial_enumeration.cpp tests/combinatorial_enumeration_other_tu.cpp)
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  "${sources[@]}" -o "$RUNNER_TEMP/enumeration-test"
"$RUNNER_TEMP/enumeration-test"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror "${sources[@]}" -o "$RUNNER_TEMP/enumeration-release"
"$RUNNER_TEMP/enumeration-release"

# Check subset enumeration order, endpoints and unroll factors
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/subset.cpp -o "$RUNNER_TEMP/subset-test"
"$RUNNER_TEMP/subset-test"
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/subset.cpp -o "$RUNNER_TEMP/subset-release"
"$RUNNER_TEMP/subset-release"
