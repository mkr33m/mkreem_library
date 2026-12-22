# Check Aho-Corasick matches, automaton DP and dictionary updates
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/aho_corasick.cpp -o "$RUNNER_TEMP/aho-corasick"
"$RUNNER_TEMP/aho-corasick"
g++ -std=c++20 -O2 -DNDEBUG -funsigned-char -DMKREEM_AHO_PORTABLE -Wall -Wextra -Werror \
  tests/aho_corasick.cpp -o "$RUNNER_TEMP/aho-corasick-release"
"$RUNNER_TEMP/aho-corasick-release"
